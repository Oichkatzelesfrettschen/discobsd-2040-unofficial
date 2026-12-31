#!/usr/bin/env python3
# Copyright (c) 2026 GizmoBSD
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its contributors
#    may be used to endorse or promote products derived from this software
#    without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
"""Hold what core 0 runs while execute-in-place is off to SRAM and the boot ROM.

A flash erase, program or raw command takes execute-in-place (XIP) down, so
every instruction and data access until the second stage restores it has to
reach SRAM, the boot ROM or a peripheral register.  The entries are the
function symbols of the kernel's .ramfunc section, keyed by address; a
linker veneer, known by its instructions, is judged at the calls that reach
it.  An entry that takes XIP down, by a flrom call of its own or of a
function it calls, starts with XIP on and has to return with XIP on along
every path.  A function reached from another entry is judged with that
caller's XIP state, registers and outgoing stack words.  Every entry that
does not take XIP down is judged with XIP off as well.

The walk interprets Thumb-1 code by address.  A register or stack word holds
the set of everything it may be: constants, literal pool words, stack
addresses, the flrom slots, the return address, a value derived from a flash
address, or unknown.  Paths join by union, an operation on a flash address
with an unknown operand stays flash-derived, and a recursive call is taken
to return with XIP either way.  The findings are

  xip-call       a branch or call into the XIP window with XIP off
  xip-data       with XIP off, a load or store that may reach the XIP window,
                 or such an address passed to flash_range_program
  returns-off    an entry that took XIP down may return with it down
  indirect-call  a write to pc that no rule below resolves
  flrom-store    a store into the flrom slots
  switch-helper  a __gnu_thumb1_case_* call, whose table the walk cannot
                 follow
  trap           svc, bkpt or udf with XIP off, whose vectors are in flash
  unmodeled      an operation the walk does not compute, on constants alone
  unnamed-code   code in .ramfunc that no function symbol covers
  no-symbol      a call to an address that starts no function
  outside-call   a direct call that leaves SRAM, the ROM and the XIP window
  outside-code   execution runs past the end of its function

A call into flash made while XIP is on is admitted and not followed.

An access through a pointer whose value the walk cannot compute is admitted
and enumerated: a pointer read from memory, or handed over by a caller in
flash.  --sites lists these accesses beside the sites a rule admits, and the
PASS line counts them.  --pin FILE compares the list, as function and
instruction text per compiler and kernel, with a tracked expectation and
fails on a site that appears (new-site) or disappears (site-gone).  When the
list changes, check by hand that every value the pointer can take is in SRAM
or is a peripheral register, then rewrite the file with --update-pin.

Also unchecked: a value carried through memory other than the stack; the
registers r4 to r11 across a call, and the words push saved; a write through
an unknown pointer into a frame whose address has not been in a register;
interrupts and faults taken while XIP is off; the boot ROM routines; and the
boot2-copy, hook-fire and ring-handler rules, which admit a call by the name
of the function that makes it.

The exit status is 0 when every image holds, 1 on a finding and 2 when an
image cannot be judged or a rule's source line cannot be read.
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
from collections import Counter
from pathlib import Path

from verify_rp2040_core1_image import (
    CS_ARCH_ARM,
    CS_MODE_LITTLE_ENDIAN,
    CS_MODE_MCLASS,
    CS_MODE_THUMB,
    Cs,
    ELFFile,
    Image,
    ImageError,
    in_sram,
    in_xip,
)

TOP = Path(__file__).resolve().parent.parent
ROM_LIMIT = 0x4000
# struct flash_rom, sys/arch/rp2040/dev/flash.c: five pointers in this order.
FLROM_SLOTS = ("connect", "exit_xip", "erase", "program", "flush")
TAKES_XIP_DOWN = ("connect", "exit_xip")
# XIP control and SSI registers lie inside 0x10000000-0x1fffffff, answer with
# XIP off and hold no code.
REGISTER_WINDOWS = (("xip-control", 0x14000000, 0x14004000), ("xip-ssi", 0x18000000, 0x18004000))

# Rules that admit a site: name -> (source file, text on the justifying line).
RULES = {
    "flrom": ("sys/arch/rp2040/dev/flash.c", "flrom.exit_xip = (rom_void_fn)rom_func_lookup"),
    "boot2-copy": ("sys/arch/rp2040/dev/flash.c", "((void (*)(void))((u_int)boot2_copy + 1))();"),
    "hook-fire": ("sys/arch/rp2040/dev/flash_reset_hook.h", "fire(0, offset);"),
    "ring-handler": (
        "sys/arch/rp2040/rp2040/corering.c",
        "fn(ctx, &r->cr_entry[rd & CRING_MASK]);",
    ),
    "xip-on": ("sys/arch/rp2040/dev/flash.c", "flrom.exit_xip();"),
    "xip-control": ("sys/arch/rp2040/dev/flash.c", "#define\tXIP_CTRL_REG"),
    "xip-ssi": ("sys/arch/rp2040/dev/flash.c", "#define\tXIP_SSI_REG(off)"),
}
# Register calls with a constant target: the function that may make them.
CONSTANT_CALLERS = {
    "flash_hook_program": "hook-fire",
    "flash_hook_erase": "hook-fire",
    "cring_service": "ring-handler",
}

# Atoms of a value.  A value is the frozenset of everything a register or a
# stack word may hold; a join is the union, so a path never erases what
# another path put there.
UNKNOWN_ATOM = ("?",)
FLASH = ("flash",)  # derived from a flash address, offset not known
RETURN_ATOM = ("ret",)
UNKNOWN = frozenset({UNKNOWN_ATOM})
RETURN = frozenset({RETURN_ATOM})
# A set of constants or stack addresses past this size is summarized, which
# bounds every loop.
WIDEST = 8
VENEER = bytes.fromhex("01b4024884 4601bc6047".replace(" ", ""))
PADDING = (0x0000, 0x46C0, 0xBF00)
NAMES = {"sb": 9, "sl": 10, "fp": 11, "ip": 12, "sp": 13, "lr": 14, "pc": 15}
BINARY = {
    "add": lambda x, y: x + y,
    "sub": lambda x, y: x - y,
    "mul": lambda x, y: x * y,
    "and": lambda x, y: x & y,
    "orr": lambda x, y: x | y,
    "eor": lambda x, y: x ^ y,
    "bic": lambda x, y: x & ~y,
    "lsl": lambda x, y: x << min(y & 0xFF, 32),
    "lsr": lambda x, y: x >> min(y & 0xFF, 32),
    "asr": lambda x, y: signed(x) >> min(y & 0xFF, 32),
    "ror": lambda x, y: (x >> (y & 31)) | (x << ((32 - y) & 31)),
    "rsb": lambda x, y: y - x,
}
UNARY = {
    "mov": lambda x: x,
    "mvn": lambda x: ~x,
    "neg": lambda x: -x,
    "uxtb": lambda x: x & 0xFF,
    "uxth": lambda x: x & 0xFFFF,
    "sxtb": lambda x: (x & 0xFF) - ((x & 0x80) << 1),
    "sxth": lambda x: (x & 0xFFFF) - ((x & 0x8000) << 1),
    "rev": lambda x: int.from_bytes(x.to_bytes(4, "little"), "big"),
}


def signed(x: int) -> int:
    return x - (1 << 32) if x & 0x80000000 else x


def const(value: int) -> frozenset:
    return frozenset({("c", value & 0xFFFFFFFF)})


def may_be_flash(value: frozenset) -> bool:
    return any(a == FLASH or (a[0] == "c" and in_xip(a[1])) for a in value)


def widen(value: frozenset) -> frozenset:
    for kind in ("c", "sp"):
        many = {a for a in value if a[0] == kind}
        if len(many) > WIDEST:
            flash = {FLASH} if may_be_flash(many) else set()
            value = (value - many) | flash | UNKNOWN
    return value


def lost(*values: frozenset) -> frozenset:
    """A result the walk cannot compute keeps the mark of a flash operand."""
    return UNKNOWN | ({FLASH} if any(map(may_be_flash, values)) else set())


def combine(op, a: frozenset, b: frozenset, sign: int) -> frozenset:
    """Apply a two-operand operation; sign is +1 or -1 for add and sub."""
    result = set()
    for x in a:
        for y in b:
            if x[0] == "c" and y[0] == "c":
                result.add(("c", op(x[1], y[1]) & 0xFFFFFFFF))
            elif sign and x[0] == "sp" and y[0] == "c":
                result.add(("sp", x[1] + sign * signed(y[1])))
            elif sign == 1 and y[0] == "sp" and x[0] == "c":
                result.add(("sp", y[1] + signed(x[1])))
            else:
                result |= lost(frozenset({x}), frozenset({y}))
    return widen(frozenset(result))


def rule_lines() -> dict[str, str]:
    """Each rule's file:line, found by its text so a moved line stays cited."""
    lines = {}
    for rule, (name, text) in RULES.items():
        source = (TOP / name).read_text(encoding="utf-8").splitlines()
        numbers = [n for n, line in enumerate(source, 1) if text in line]
        if not numbers:
            raise ImageError(f"rule {rule}: {name} lacks the line {text!r}")
        lines[rule] = f"{name}:{numbers[0]}"
    return lines


class Kernel(Image):
    """Functions keyed by address: two static functions may share a name."""

    def __init__(self, path: Path) -> None:
        super().__init__(path)
        with path.open("rb") as stream:
            elf = ELFFile(stream)
            section = elf.get_section_by_name(".ramfunc")
            if section is None:
                raise ImageError(f"{path}: no .ramfunc section")
            self.first = section["sh_addr"]
            self.limit = self.first + section["sh_size"]
            self.symbols: dict[str, int] = {}
            self.code: dict[int, tuple[str, int]] = {}
            for s in elf.get_section_by_name(".symtab").iter_symbols():
                if s.name in ("flrom", "boot2_copy"):
                    self.symbols[s.name] = s["st_value"]
                if s["st_info"]["type"] != "STT_FUNC":
                    continue
                start = s["st_value"] & ~1
                name, size = self.code.get(start, (s.name, 0))
                self.code[start] = (name, max(size, s["st_size"]))
        self.entries = [
            start
            for start in sorted(self.code)
            if self.first <= start < self.limit and not self.is_veneer(start)
        ]

    def is_veneer(self, start: int) -> bool:
        """A linker veneer by its instructions; its name admits nothing."""
        name, size = self.code[start]
        return size >= len(VENEER) and self.read(start, len(VENEER)) == VENEER

    def name(self, start: int) -> str:
        return self.code[start][0] if start in self.code else "?"

    def unnamed(self) -> list[int]:
        """Code in .ramfunc that lies in no function symbol's extent."""
        covered = set()
        for start, (_, size) in self.code.items():
            covered.update(range(start, start + size, 2))
        bare = [
            address
            for address in range(self.first, self.limit, 2)
            if self.is_code(address)
            and address not in covered
            and struct.unpack("<H", self.read(address, 2))[0] not in PADDING
        ]
        # One report for each run of uncovered halfwords.
        return [address for address in bare if address - 2 not in bare]

    def word(self, address: int) -> int:
        return struct.unpack("<I", self.read(address, 4))[0]


def outward(value: frozenset) -> frozenset:
    """A value leaving its frame: stack and return addresses become unknown."""
    private = {a for a in value if a[0] in ("sp", "ret")}
    return (value - private) | (UNKNOWN if private else set())


class State:
    """Registers, stack words, depth, XIP states and frame-address escape."""

    def __init__(self, regs, stack, saved, sp, xip, escaped) -> None:
        self.regs, self.stack, self.saved = regs, stack, saved
        self.sp, self.xip, self.escaped = sp, xip, escaped

    def reg(self, number: int) -> frozenset:
        return self.regs.get(number, UNKNOWN)

    def slot(self, offset: int) -> frozenset:
        return self.stack.get(offset, UNKNOWN)

    def parts(self) -> tuple:
        return (self.regs, self.stack, self.saved, self.sp, self.xip, self.escaped)

    def copy(self) -> State:
        return State(dict(self.regs), dict(self.stack), self.saved, self.sp, self.xip, self.escaped)

    def join(self, other: State) -> State:
        def union(a: dict, b: dict) -> dict:
            return {k: widen(a.get(k, UNKNOWN) | b.get(k, UNKNOWN)) for k in a.keys() | b.keys()}

        if self.sp != other.sp:
            raise ImageError("stack depth differs between two paths")
        return State(
            union(self.regs, other.regs),
            union(self.stack, other.stack),
            self.saved & other.saved,
            self.sp,
            self.xip | other.xip,
            self.escaped or other.escaped,
        )

    def clobber(self) -> None:
        """A write the walk cannot place may hit any word of an exposed frame.

        The words push saved are kept: an overwrite of a saved register or a
        return address is a memory fault outside what this walk judges.
        """
        if self.escaped:
            self.stack = {k: v for k, v in self.stack.items() if k in self.saved}


class Summary:
    def __init__(self, xip=frozenset(), r0=frozenset(), r1=frozenset()) -> None:
        self.xip, self.r0, self.r1 = xip, r0, r1

    def add(self, state: State) -> None:
        self.xip |= state.xip
        self.r0 |= outward(state.reg(0))
        self.r1 |= outward(state.reg(1))


class Walk:
    def __init__(self, image: Kernel) -> None:
        self.image = image
        self.decoder = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS | CS_MODE_LITTLE_ENDIAN)
        self.decoder.detail = True
        self.findings: dict[tuple, str] = {}
        self.visited: set[int] = set()
        self.reached: set[int] = set()
        self.walked_off: set[int] = set()
        self.active: list[int] = []
        self.admitted: dict[tuple[str, int], str] = {}
        self.memo: dict[tuple, Summary] = {}
        # Accesses with XIP off through an address the walk never held.
        self.unjudged: dict[int, str] = {}
        # Function and instruction text of each address walked.
        self.seen: dict[int, tuple[str, str]] = {}
        self.took_down = False

    def finding(self, reason: str, path: tuple, address: int, what: str) -> None:
        chain = " -> ".join(path)
        self.findings.setdefault(
            (reason, address, what),
            f"{reason}: entry {path[0]}, path {chain}, at {address:#x}: {what}",
        )

    def function(self, start: int, xip: frozenset, regs: dict, stack: dict, path: tuple) -> Summary:
        """Walk one function; return what it may return."""
        key = (start, xip, tuple(sorted(regs.items())), tuple(sorted(stack.items())))
        if key in self.memo:
            return self.memo[key]
        # A recursive call may come back with XIP either way and with any
        # value, a flash address among them.
        unsafe = UNKNOWN | {FLASH}
        self.memo[key] = Summary(frozenset({"on", "off"}), unsafe, unsafe)
        self.reached.add(start)
        if "off" in xip:
            self.walked_off.add(start)
        name, size = self.image.code[start]
        path = (*path, name)
        result = Summary()
        if not in_sram(start):
            self.finding("outside-code", path, start, f"{name} is not in SRAM")
            return result
        entry = State(
            {**regs, 13: frozenset({("sp", 0)}), 14: RETURN},
            dict(stack),
            frozenset(),
            0,
            xip,
            False,
        )
        states = {start: entry}
        pending = [start]
        self.active.append(start)
        while pending:
            address = pending.pop()
            if not (start <= address < start + size and self.image.is_code(address)):
                self.finding("outside-code", path, address, f"execution leaves the code of {name}")
                continue
            state = states[address].copy()
            code = self.image.read(address, min(4, start + size - address))
            insn = next(self.decoder.disasm(code, address, 1), None)
            if insn is None:
                self.finding("outside-code", path, address, "undecodable instruction")
                continue
            self.visited.add(address)
            self.seen[address] = (name, f"{insn.mnemonic} {insn.op_str}".strip())
            for target in self.step(insn, state, start, path, result):
                old = states.get(target)
                new = state if old is None else old.join(state)
                if old is None or old.parts() != new.parts():
                    states[target] = new.copy()
                    pending.append(target)
        self.active.pop()
        self.memo[key] = result
        return result

    def call(self, target: int, state: State, path: tuple, address: int) -> Summary:
        """Judge a direct or resolved transfer to target."""
        callee = self.image.name(target)
        anything = Summary(state.xip, UNKNOWN, UNKNOWN)
        if "__gnu_thumb1_case_" in callee:
            self.finding("switch-helper", path, address, f"{target:#x} <{callee}>")
            return Summary()  # the bytes after the call are its table
        if not in_sram(target):
            if in_xip(target):
                if state.xip == {"on"}:
                    self.admitted["xip-on", address] = callee
                else:
                    self.finding("xip-call", path, address, f"{target:#x} <{callee}>")
            elif target >= ROM_LIMIT:
                self.finding("outside-call", path, address, f"{target:#x} <{callee}>")
            return anything
        if callee == "?":
            self.finding("no-symbol", path, address, f"{target:#x}, which no function symbol names")
            return anything
        regs, stack = {}, {}
        # Constants would give a recursion without end a new key each round.
        if target not in self.active:
            regs = {n: outward(v) for n, v in state.regs.items() if n < 13}
            stack = {
                offset - state.sp: outward(value)
                for offset, value in state.stack.items()
                if 0 <= offset - state.sp < 16
            }
        return self.function(target, state.xip, regs, stack, path)

    def branch(
        self, value: frozenset, state: State, start: int, path: tuple, address: int, result: Summary
    ) -> Summary:
        """Judge a register branch; an atom no rule resolves is a finding."""
        out = Summary()
        for atom in sorted(value):
            if atom[0] == "flrom":
                out.add(self.rom_call(atom[1], state, path, address))
                continue
            if atom[0] == "c":
                target = atom[1] & ~1
                boot2 = self.image.symbols.get("boot2_copy")
                name = path[-1]
                if target == boot2 and name == "flash_enter_xip":
                    self.admitted["boot2-copy", address] = "boot2_copy"
                    out.add(State({}, {}, frozenset(), 0, frozenset({"on"}), False))
                    continue
                rule = CONSTANT_CALLERS.get(name.split(".")[0])
                if in_xip(target) or (rule and target in self.image.code):
                    if not in_xip(target):
                        self.admitted[rule, address] = self.image.name(target)
                    got = self.call(target, state, path, address)
                    out.xip |= got.xip
                    out.r0 |= got.r0
                    out.r1 |= got.r1
                    continue
            self.finding("indirect-call", path, address, "register target unproven")
            out.add(state)
        return out

    def rom_call(self, slot: str, state: State, path: tuple, address: int) -> State:
        self.admitted["flrom", address] = slot
        after = State({}, {}, frozenset(), 0, state.xip, False)
        if slot in TAKES_XIP_DOWN:
            self.took_down = True
            after.xip = frozenset({"off"})
        elif slot == "program" and may_be_flash(state.reg(1)):
            where = (
                ", ".join(sorted(f"{a[1]:#x}" for a in state.reg(1) if a[0] == "c"))
                or "a flash-derived address"
            )
            self.finding("xip-data", path, address, f"flash_range_program reads {where}")
        return after

    def access(self, where: frozenset, state: State, path: tuple, address: int) -> None:
        if "off" not in state.xip:
            return
        if UNKNOWN_ATOM in where:
            self.unjudged[address] = path[-1]
        if FLASH in where:
            self.finding("xip-data", path, address, "data at a flash-derived address")
        for atom in sorted(where):
            if atom[0] != "c" or not in_xip(atom[1]):
                continue
            for rule, first, limit in REGISTER_WINDOWS:
                if first <= atom[1] < limit:
                    self.admitted[rule, address] = f"{atom[1]:#x}"
                    break
            else:
                self.finding("xip-data", path, address, f"data at {atom[1]:#x}")

    def load(self, where: frozenset, width: int, state: State) -> frozenset:
        result = set()
        flrom = self.image.symbols.get("flrom")
        for atom in where:
            if atom[0] == "sp":
                word = state.slot(atom[1] & ~3)
                result |= word if width == 4 else lost(word)
                continue
            if atom[0] == "c" and flrom is not None and width == 4:
                index, rest = divmod(atom[1] - flrom, 4)
                if rest == 0 and 0 <= index < len(FLROM_SLOTS):
                    result.add(("flrom", FLROM_SLOTS[index]))
                    continue
            result |= UNKNOWN
        return widen(frozenset(result))

    def store(
        self,
        where: frozenset,
        value: frozenset,
        width: int,
        state: State,
        path: tuple,
        address: int,
    ) -> None:
        flrom = self.image.symbols.get("flrom")
        for atom in sorted(where):
            if atom[0] == "c" and flrom is not None:
                if flrom - width < atom[1] < flrom + 4 * len(FLROM_SLOTS):
                    self.finding("flrom-store", path, address, f"store to {atom[1]:#x} in flrom")
            elif atom[0] == "sp":
                offset = atom[1] & ~3
                word = value if width == 4 else lost(value, state.slot(offset))
                if len(where) > 1:
                    word = word | state.slot(offset)
                state.stack[offset] = widen(word)
                state.saved -= {offset}
        if any(a[0] in ("?", "flash", "flrom") for a in where):
            state.clobber()

    def step(self, insn, state: State, start: int, path: tuple, result: Summary) -> list[int]:
        """Apply one instruction to state; return the successor addresses."""
        address = insn.address
        follow = address + insn.size
        name = insn.mnemonic.split(".")[0]
        text = insn.op_str
        parts = [p.strip() for p in text.split(",")]

        def number(operand: str) -> int:
            return NAMES[operand] if operand in NAMES else int(operand[1:])

        def value(operand: str) -> frozenset:
            if operand.startswith("#"):
                return const(int(operand[1:], 0))
            if operand == "pc":
                return const((address + 4) & ~3)
            return state.reg(number(operand))

        def register_list() -> list[int]:
            inner = text[text.index("{") + 1 : text.index("}")]
            return [number(r.strip()) for r in inner.split(",")]

        def resume(got: Summary, link: bool) -> list[int]:
            state.xip = got.xip
            for clobbered in (2, 3, 12, 14):
                state.regs.pop(clobbered, None)
            state.regs[0] = got.r0 or UNKNOWN
            state.regs[1] = got.r1 or UNKNOWN
            state.clobber()
            return [follow] if link and got.xip else []

        def leave(got: Summary) -> None:
            result.xip |= got.xip
            result.r0 |= got.r0
            result.r1 |= got.r1

        def jump(target: frozenset) -> None:
            """A branch through a register that does not link."""
            if RETURN_ATOM in target:
                result.add(state)
            if target - RETURN:
                leave(self.branch(target - RETURN, state, start, path, address, result))

        if name in ("svc", "bkpt", "udf"):
            if "off" in state.xip:
                self.finding("trap", path, address, name)
            return [] if name == "udf" else [follow]
        if name == "push":
            members = register_list()
            state.sp -= 4 * len(members)
            for index, member in enumerate(members):
                offset = state.sp + 4 * index
                state.stack[offset] = state.reg(member)
                state.saved |= {offset}
            state.regs[13] = frozenset({("sp", state.sp)})
            return [follow]
        if name == "pop":
            members = register_list()
            for index, member in enumerate(members):
                if member != 15:
                    state.regs[member] = state.slot(state.sp + 4 * index)
            target = state.slot(state.sp + 4 * (len(members) - 1))
            state.sp += 4 * len(members)
            state.regs[13] = frozenset({("sp", state.sp)})
            if 15 in members:
                jump(target)
                return []
            return [follow]
        if name == "bl":
            target = int(text[1:], 0) & ~1
            return resume(self.call(target, state, path, address), True)
        if name == "blx":
            got = self.branch(value(text), state, start, path, address, result)
            return resume(got, True)
        if name == "bx":
            jump(value(text))
            return []
        if name[0] == "b" and text.startswith("#") and name not in ("bic", "bics"):
            target = int(text[1:], 0)
            following = [follow] if name != "b" else []
            size = self.image.code[start][1]
            if start <= target < start + size:
                return [target, *following]
            leave(self.call(target & ~1, state.copy(), path, address))
            return following
        if name.startswith(("ldm", "stm")):
            base = number(parts[0].rstrip("!"))
            members = register_list()
            origin = state.reg(base)
            for index, member in enumerate(members):
                where = combine(BINARY["add"], origin, const(4 * index), 1)
                self.access(where, state, path, address)
                if name.startswith("ldm"):
                    state.regs[member] = self.load(where, 4, state)
                else:
                    self.store(where, state.reg(member), 4, state, path, address)
            if "!" in parts[0] or (name.startswith("ldm") and base not in members):
                state.regs[base] = combine(BINARY["add"], origin, const(4 * len(members)), 1)
            return [follow]
        if name.startswith(("ldr", "str")):
            register = number(parts[0])
            inner = text[text.index("[") + 1 : text.index("]")].split(",")
            width = {"b": 1, "h": 2}.get(name[-1], 4)
            if inner[0].strip() == "pc":
                offset = int(inner[1].strip()[1:], 0) if len(inner) > 1 else 0
                where = ((address + 4) & ~3) + offset
                self.access(const(where), state, path, address)
                state.regs[register] = const(self.image.word(where))
                return [follow]
            where = value(inner[0].strip())
            if len(inner) > 1:
                where = combine(BINARY["add"], where, value(inner[1].strip()), 1)
            self.access(where, state, path, address)
            if name.startswith("ldr"):
                state.regs[register] = self.load(where, width, state)
            else:
                self.store(where, state.reg(register), width, state, path, address)
            return [follow]
        return self.arithmetic(insn, name, parts, state, value, number, path, jump, follow)

    def arithmetic(self, insn, name, parts, state, value, number, path, jump, follow) -> list[int]:
        """Data processing; an operation on pc is a branch."""
        base = name[:-1] if name.endswith("s") else name
        written = []
        for register in insn.regs_access()[1]:
            operand = insn.reg_name(register)
            if operand not in ("apsr", "cpsr", "itstate"):
                written.append(operand)
        if base in ("cmp", "cmn", "tst"):
            return [follow]
        result = None
        if base in UNARY and len(parts) == 2:
            source = value(parts[1])
            result = frozenset().union(
                *(
                    const(UNARY[base](a[1]))
                    if a[0] == "c"
                    else frozenset({a})
                    if base == "mov"
                    else lost(frozenset({a}))
                    for a in source
                )
            )
        elif base in BINARY:
            a, b = (parts[-2], parts[-1])
            sign = {"add": 1, "sub": -1}.get(base, 0)
            result = combine(BINARY[base], value(a), value(b), sign)
        if parts[0] == "pc" and base in ("mov", "add"):
            jump(result)
            return []
        if "pc" in written:
            self.finding("indirect-call", path, insn.address, f"{name} writes pc")
            return []
        if result is None:
            read = [insn.reg_name(r) for r in insn.regs_access()[0]]
            inputs = [state.reg(number(r)) for r in read if r not in ("apsr", "cpsr", "itstate")]
            if inputs and written and all(a[0] == "c" for v in inputs for a in v):
                self.finding("unmodeled", path, insn.address, f"{name} on constants")
            for operand in written:
                if operand in NAMES or operand[0] == "r" and operand[1:].isdigit():
                    state.regs[number(operand)] = lost(*inputs)
            return [follow]
        target = number(parts[0])
        state.regs[target] = result
        if target == 13:
            depths = {a[1] for a in result if a[0] == "sp"}
            if len(result) != 1 or len(depths) != 1:
                raise ImageError(
                    f"{self.image.path}: stack pointer unknown after {insn.address:#x}"
                )
            state.sp = depths.pop()
        elif any(a[0] == "sp" for a in result):
            state.escaped = True
        return [follow]

    def run(self) -> None:
        for address in self.image.unnamed():
            self.finding("unnamed-code", (".ramfunc",), address, "no function symbol covers it")
        called = self.direct_callees()
        ordered = [e for e in self.image.entries if e not in called]
        ordered += [e for e in self.image.entries if e in called]
        for start in ordered:
            if start in self.reached:
                continue
            state = "on" if self.takes_down(start) else "off"
            got = self.function(start, frozenset({state}), {}, {}, ())
            # A caller in flash resumes on whatever XIP state the entry left.
            if state == "on" and "off" in got.xip:
                self.finding(
                    "returns-off", (self.image.name(start),), start, "a path returns with XIP off"
                )
        # A function that callers reach only with XIP on, flash_ssi_restore
        # after the second stage, is still held to the .ramfunc contract.
        for start in self.image.entries:
            if start not in self.walked_off and not self.takes_down(start):
                self.function(start, frozenset({"off"}), {}, {}, ())

    def takes_down(self, start: int) -> bool:
        """True when the entry, or a function it calls, takes XIP down."""
        probe = Walk(self.image)
        probe.function(start, frozenset({"on"}), {}, {}, ())
        return probe.took_down

    def direct_callees(self) -> set[int]:
        """Entries a bl of another entry names, or whose address one holds."""
        entries = set(self.image.entries)
        found = set()
        for start in entries:
            size = self.image.code[start][1]
            body = self.image.read(start, size)
            offset = 0
            while offset < size:
                address = start + offset
                target = None
                if not self.image.is_code(address):
                    if address % 4 == 0 and offset + 4 <= size:
                        (word,) = struct.unpack_from("<I", body, offset)
                        target = word - 1 if word & 1 else None
                        offset += 4
                    else:
                        offset += 2
                else:
                    insn = next(
                        self.decoder.disasm(body[offset : offset + 4], address, 1),
                        None,
                    )
                    offset += insn.size if insn else 2
                    if insn and insn.mnemonic == "bl":
                        target = int(insn.op_str[1:], 0)
                if target in entries and target != start:
                    found.add(target)
        return found


def sites(walk: Walk) -> list[str]:
    """The admitted sites without addresses, so a relink leaves them alone."""
    admitted = [(rule, address) for rule, address in walk.admitted]
    admitted += [("unjudged", address) for address in walk.unjudged]
    return sorted("\t".join((rule, *walk.seen[address])) for rule, address in admitted)


def compiler(path: Path) -> str:
    """The GCC major versions in .comment: instruction choice follows them."""
    with path.open("rb") as stream:
        section = ELFFile(stream).get_section_by_name(".comment")
        text = section.data().decode("ascii", "replace") if section else ""
    majors = sorted(set(re.findall(r"GCC: \([^)]*\) (\d+)\.", text)))
    if not majors:
        raise ImageError(f"{path}: .comment names no GCC version")
    return "gcc" + "+".join(majors)


def read_pin(pin: Path) -> list[list[str]]:
    text = pin.read_text(encoding="utf-8")
    return [line.split("\t", 2) for line in text.splitlines()]


def compare_pin(pin: Path, path: Path, found: list[str]) -> list[str]:
    """Findings for sites the expectation lacks or names and the image lacks."""
    key = [compiler(path), path.resolve().parent.name]
    want = Counter(row[2] for row in read_pin(pin) if row[:2] == key)
    where = " ".join(key)
    refresh = f"refresh {pin.name} with --update-pin"
    if not want:
        return [f"no-expectation: {pin.name} has no sites for {where}; {refresh}"]
    have = Counter(found)
    new = [
        f"new-site: {line.replace(chr(9), ' | ')} ({where}); check the pointer, then {refresh}"
        for line in sorted((have - want).elements())
    ]
    gone = [
        f"site-gone: {line.replace(chr(9), ' | ')} ({where}); {refresh}"
        for line in sorted((want - have).elements())
    ]
    return new + gone


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("elf", nargs="+", type=Path)
    parser.add_argument(
        "--sites", action="store_true", help="list each admitted site with its rule"
    )
    pinning = parser.add_mutually_exclusive_group()
    pinning.add_argument(
        "--pin", type=Path, help="fail when the admitted sites differ from this file"
    )
    pinning.add_argument("--update-pin", type=Path, help="rewrite these images' rows in this file")
    arguments = parser.parse_args()
    status = 0
    try:
        rules = rule_lines()
        for path in arguments.elf:
            image = Kernel(path)
            if not image.entries:
                raise ImageError(f"{path}: .ramfunc holds no function")
            walk = Walk(image)
            walk.run()
            if arguments.sites:
                for (rule, address), target in sorted(walk.admitted.items()):
                    print(f"site {path}: {address:#x} {rule} {target} ({rules[rule]})")
                for address, name in sorted(walk.unjudged.items()):
                    print(f"site {path}: {address:#x} unjudged data address in {name}")
            findings = list(walk.findings.values())
            if arguments.pin:
                findings += compare_pin(arguments.pin, path, sites(walk))
            elif arguments.update_pin and not findings:
                pin = arguments.update_pin
                key = [compiler(path), path.resolve().parent.name]
                rows = read_pin(pin) if pin.exists() else []
                rows = [row for row in rows if row[:2] != key]
                rows += [[*key, line] for line in sites(walk)]
                pin.write_text(
                    "".join("\t".join(row) + "\n" for row in sorted(rows)),
                    encoding="utf-8",
                )
            if findings:
                status = 1
                for finding in findings:
                    print(f"FAIL xip-off-image {path}: {finding}")
                continue
            print(
                f"PASS xip-off-image {path}: {len(image.entries)} entries, "
                f"{len(walk.visited)} instructions, "
                f"{len(walk.unjudged)} unjudged data accesses: "
                f"{' '.join(image.name(e) for e in image.entries)}"
            )
    except (ImageError, OSError, ValueError, KeyError, RecursionError) as error:
        print(f"xip-off-image: {error!r}", file=sys.stderr)
        return 2
    return status


if __name__ == "__main__":
    raise SystemExit(main())
