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
function symbols of the kernel's .ramfunc section.  An entry that itself
calls the ROM's connect_internal_flash or flash_exit_xip through flrom
starts with XIP on.  A function reached from another entry is judged with
that caller's XIP state and arguments.  Every entry that does not take XIP
down is judged with XIP off as well: an entry that nothing reaches, and one
that only callers with XIP on reach, is walked again without arguments.

The walk interprets Thumb-1 code by address.  It tracks constants, literal
pool words, addresses built from immediates, the flrom slots, the stack and
the XIP state, and follows both edges of every branch.  While XIP is off it
rejects

  xip-call       a branch or call into the XIP window
  xip-data       a load or store at a known address in the XIP window, or
                 such an address passed to flash_range_program
  indirect-call  a register branch no rule below admits, in either state
  switch-helper  a __gnu_thumb1_case_* call, whose table the walk cannot
                 follow, in either state
  trap           svc, bkpt or udf, whose vectors are in flash
  outside        code outside SRAM and the boot ROM

A call into flash made while XIP is on is admitted and not followed.
The exit status is 0 when every image holds, 1 on a finding and 2 when an
image or a rule's source line cannot be read.
"""

from __future__ import annotations

import argparse
import struct
import sys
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

UNKNOWN = ("u",)
RETURN = ("ret",)


def const(value: int) -> tuple:
    return ("c", value & 0xFFFFFFFF)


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
    def __init__(self, path: Path) -> None:
        super().__init__(path)
        with path.open("rb") as stream:
            elf = ELFFile(stream)
            section = elf.get_section_by_name(".ramfunc")
            if section is None:
                raise ImageError(f"{path}: no .ramfunc section")
            first = section["sh_addr"]
            limit = first + section["sh_size"]
            self.symbols = {
                s.name: s["st_value"]
                for s in elf.get_section_by_name(".symtab").iter_symbols()
                if s.name in ("flrom", "boot2_copy")
            }
        self.entries = sorted(
            (start, name)
            for name, (start, _) in self.functions.items()
            if first <= start < limit
            # A linker veneer is judged at the calls that reach it.
            and not (name.startswith("__") and name.endswith("_veneer"))
        )

    def word(self, address: int) -> int:
        return struct.unpack("<I", self.read(address, 4))[0]


class State:
    def __init__(self, regs: dict, stack: dict, sp: int, xip: frozenset) -> None:
        self.regs, self.stack, self.sp, self.xip = regs, stack, sp, xip

    def copy(self) -> State:
        return State(dict(self.regs), dict(self.stack), self.sp, self.xip)

    def join(self, other: State) -> State:
        def common(a: dict, b: dict) -> dict:
            return {k: v for k, v in a.items() if b.get(k) == v}

        if self.sp != other.sp:
            raise ImageError("stack depth differs between two paths")
        return State(
            common(self.regs, other.regs),
            common(self.stack, other.stack),
            self.sp,
            self.xip | other.xip,
        )

    def same(self, other: State) -> bool:
        return (self.regs, self.stack, self.sp, self.xip) == (
            other.regs,
            other.stack,
            other.sp,
            other.xip,
        )


class Walk:
    def __init__(self, image: Kernel) -> None:
        self.image = image
        self.decoder = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS | CS_MODE_LITTLE_ENDIAN)
        self.decoder.detail = True
        self.findings: dict[tuple, str] = {}
        self.visited: set[int] = set()
        self.reached: set[str] = set()
        self.admitted: dict[tuple[str, int], str] = {}
        self.memo: dict[tuple, frozenset] = {}
        self.took_down = False
        self.walked_off: set[str] = set()

    def finding(self, reason: str, path: tuple, address: int, what: str) -> None:
        chain = " -> ".join(path)
        self.findings.setdefault(
            (reason, address, what),
            f"{reason}: entry {path[0]}, path {chain}, at {address:#x}: {what}",
        )

    def name(self, address: int) -> str:
        return self.image.by_address.get(address, "?")

    def function(
        self, name: str, xip: frozenset, regs: dict, stack: dict, path: tuple
    ) -> frozenset:
        """Walk one function; return the XIP states it can return in."""
        key = (name, xip, tuple(sorted(regs.items())), tuple(sorted(stack.items())))
        if key in self.memo:
            return self.memo[key]
        self.memo[key] = xip  # a recursive call keeps the caller's state
        self.reached.add(name)
        if "off" in xip:
            self.walked_off.add(name)
        path = (*path, name)
        start, size = self.image.functions[name]
        if not in_sram(start):
            self.finding("outside", path, start, f"{name} is not in SRAM")
            return xip
        entry = State({**regs, 13: ("sp", 0), 14: RETURN}, dict(stack), 0, xip)
        states = {start: entry}
        pending = [start]
        returns: set[str] = set()
        while pending:
            address = pending.pop()
            if not start <= address < start + size or not self.image.is_code(address):
                self.finding("outside", path, address, f"execution leaves the code of {name}")
                continue
            state = states[address].copy()
            code = self.image.read(address, min(4, start + size - address))
            decoded = list(self.decoder.disasm(code, address, 1))
            if not decoded:
                self.finding("outside", path, address, "undecodable instruction")
                continue
            self.visited.add(address)
            for target in self.step(decoded[0], state, path, returns):
                old = states.get(target)
                new = state if old is None else old.join(state)
                if old is None or not old.same(new):
                    states[target] = new.copy()
                    pending.append(target)
        result = frozenset(returns)
        self.memo[key] = result
        return result

    def call(self, target: int, state: State, path: tuple, address: int) -> bool:
        """Judge a direct or resolved transfer to target; False if no return."""
        callee = self.name(target)
        if "__gnu_thumb1_case_" in callee:
            self.finding("switch-helper", path, address, f"{target:#x} <{callee}>")
            return False  # the bytes after the call are its table
        if not in_sram(target):
            if state.xip == {"on"} and in_xip(target):
                self.admitted["xip-on", address] = callee
            elif in_xip(target):
                self.finding("xip-call", path, address, f"{target:#x} <{callee}>")
            elif target >= ROM_LIMIT:
                self.finding("outside", path, address, f"{target:#x} <{callee}>")
            return True
        if callee == "?":
            self.finding("outside", path, address, f"{target:#x}, which no function symbol names")
            return True
        regs = {n: v for n, v in state.regs.items() if n < 4 and v[0] in ("c", "flrom")}
        stack = {}
        for offset, value in state.stack.items():
            if 0 <= offset - state.sp < 16 and value[0] in ("c", "flrom"):
                stack[offset - state.sp] = value
        state.xip = self.function(callee, state.xip, regs, stack, path)
        return bool(state.xip)

    def register_call(self, value: tuple, state: State, path: tuple, address: int) -> bool:
        if value[0] == "flrom":
            slot = value[1]
            self.admitted["flrom", address] = slot
            if slot in TAKES_XIP_DOWN:
                self.took_down = True
                state.xip = frozenset({"off"})
            elif slot == "program":
                data = state.regs.get(1, UNKNOWN)
                if data[0] == "c" and in_xip(data[1]):
                    self.finding(
                        "xip-data", path, address, f"flash_range_program reads {data[1]:#x}"
                    )
            return True
        if value[0] == "c":
            target = value[1] & ~1
            boot2 = self.image.symbols.get("boot2_copy")
            if boot2 is not None and target == boot2 and path[-1] == "flash_enter_xip":
                self.admitted["boot2-copy", address] = "boot2_copy"
                state.xip = frozenset({"on"})
                return True
            if in_xip(target):
                return self.call(target, state, path, address)
            rule = CONSTANT_CALLERS.get(path[-1].split(".")[0])
            if rule is not None and self.name(target) != "?":
                self.admitted[rule, address] = self.name(target)
                return self.call(target, state, path, address)
        self.finding("indirect-call", path, address, "register target unproven")
        return True

    def access(self, where: tuple, state: State, path: tuple, address: int) -> None:
        if where[0] != "c" or "off" not in state.xip or not in_xip(where[1]):
            return
        for rule, first, limit in REGISTER_WINDOWS:
            if first <= where[1] < limit:
                self.admitted[rule, address] = f"{where[1]:#x}"
                return
        self.finding("xip-data", path, address, f"data at {where[1]:#x}")

    def load(self, where: tuple, width: int, state: State) -> tuple:
        if where[0] == "sp":
            return state.stack.get(where[1], UNKNOWN) if width == 4 else UNKNOWN
        flrom = self.image.symbols.get("flrom")
        if where[0] == "c" and flrom is not None and width == 4:
            index, rest = divmod(where[1] - flrom, 4)
            if rest == 0 and 0 <= index < len(FLROM_SLOTS):
                return ("flrom", FLROM_SLOTS[index])
        return UNKNOWN

    def step(self, insn, state: State, path: tuple, returns: set) -> list[int]:
        """Apply one instruction to state; return the successor addresses."""
        regs = state.regs
        address = insn.address
        follow = address + insn.size
        name = insn.mnemonic.split(".")[0]
        text = insn.op_str

        def number(operand: str) -> int:
            names = {"sb": 9, "sl": 10, "fp": 11, "ip": 12, "sp": 13, "lr": 14, "pc": 15}
            return names[operand] if operand in names else int(operand[1:])

        def value(operand: str) -> tuple:
            if operand.startswith("#"):
                return const(int(operand[1:], 0))
            return regs.get(number(operand), UNKNOWN)

        def add(a: tuple, b: tuple, sign: int = 1) -> tuple:
            if a[0] == "c" and b[0] == "c":
                return const(a[1] + sign * b[1])
            if a[0] == "sp" and b[0] == "c":
                delta = b[1] - (1 << 32) if b[1] & 0x80000000 else b[1]
                return ("sp", a[1] + sign * delta)
            if sign == 1 and b[0] == "sp":
                return add(b, a)
            return UNKNOWN

        def register_list() -> list[int]:
            return [
                number(r.strip()) for r in text[text.index("{") + 1 : text.index("}")].split(",")
            ]

        parts = [p.strip() for p in text.split(",")]
        if name in ("svc", "bkpt", "udf"):
            if "off" in state.xip:
                self.finding("trap", path, address, name)
            return [] if name == "udf" else [follow]
        if name == "push":
            members = register_list()
            state.sp -= 4 * len(members)
            for index, member in enumerate(members):
                state.stack[state.sp + 4 * index] = regs.get(member, UNKNOWN)
            regs[13] = ("sp", state.sp)
            return [follow]
        if name == "pop":
            members = register_list()
            popped = {}
            for index, member in enumerate(members):
                popped[member] = state.stack.get(state.sp + 4 * index, UNKNOWN)
            state.sp += 4 * len(members)
            regs.update(popped)
            regs[13] = ("sp", state.sp)
            if 15 in popped:
                if popped[15] != RETURN:
                    self.finding("indirect-call", path, address, "pop into pc of an unproven word")
                returns.update(state.xip)
                return []
            return [follow]
        if name == "bl":
            target = int(text[1:], 0) & ~1
            running = self.call(target, state, path, address)
            for clobbered in (0, 1, 2, 3, 12, 14):
                regs.pop(clobbered, None)
            return [follow] if running else []
        if name in ("blx", "bx") or (name == "mov" and parts[0] == "pc"):
            operand = parts[-1]
            target = value(operand)
            if name != "blx" and target == RETURN:
                returns.update(state.xip)
                return []
            running = self.register_call(target, state, path, address)
            if name == "blx":
                for clobbered in (0, 1, 2, 3, 12, 14):
                    regs.pop(clobbered, None)
                return [follow] if running else []
            # A tail jump returns to this function's caller.
            returns.update(state.xip)
            return []
        if name[0] == "b" and text.startswith("#") and name not in ("bic", "bics"):
            target = int(text[1:], 0)
            start, size = self.image.functions[path[-1]]
            inside = start <= target < start + size
            conditional = name != "b"
            following = [follow] if conditional else []
            if inside:
                return [target, *following]
            tail = state.copy()
            if self.call(target & ~1, tail, path, address):
                returns.update(tail.xip)
            return following
        if name.startswith(("ldm", "stm")):
            base = number(parts[0].rstrip("!"))
            members = register_list()
            for index, member in enumerate(members):
                where = add(regs.get(base, UNKNOWN), const(4 * index))
                self.access(where, state, path, address)
                if name.startswith("ldm"):
                    regs[member] = self.load(where, 4, state)
                elif where[0] == "sp":
                    state.stack[where[1]] = regs.get(member, UNKNOWN)
            if "!" in parts[0]:
                regs[base] = add(regs.get(base, UNKNOWN), const(4 * len(members)))
            return [follow]
        if name.startswith(("ldr", "str")):
            register = number(parts[0])
            inner = text[text.index("[") + 1 : text.index("]")].split(",")
            width = {"b": 1, "h": 2}.get(name[-1], 4)
            if inner[0].strip() == "pc":
                offset = int(inner[1].strip()[1:], 0) if len(inner) > 1 else 0
                where = const(((address + 4) & ~3) + offset)
                self.access(where, state, path, address)
                regs[register] = const(self.image.word(where[1]))
                return [follow]
            where = value(inner[0].strip())
            if len(inner) > 1:
                where = add(where, value(inner[1].strip()))
            self.access(where, state, path, address)
            if name.startswith("ldr"):
                regs[register] = self.load(where, width, state)
            elif where[0] == "sp":
                state.stack[where[1]] = regs.get(register, UNKNOWN) if width == 4 else UNKNOWN
            return [follow]
        self.arithmetic(name, parts, state, value, add, number, insn)
        return [follow]

    def arithmetic(self, name, parts, state, value, add, number, insn) -> None:
        regs = state.regs
        result = None
        if name in ("mov", "movs"):
            result = value(parts[1])
        elif name in ("add", "adds", "sub", "subs"):
            sign = -1 if name.startswith("sub") else 1
            first = parts[-2] if len(parts) > 1 else parts[0]
            result = add(value(first), value(parts[-1]), sign)
        elif name in ("lsls", "lsrs", "orrs", "ands", "bics", "eors"):
            a = value(parts[-2])
            b = value(parts[-1])
            if a[0] == "c" and b[0] == "c":
                x, y = a[1], b[1]
                result = const(
                    {
                        "lsls": x << min(y, 32),
                        "lsrs": x >> min(y, 32),
                        "orrs": x | y,
                        "ands": x & y,
                        "bics": x & ~y,
                        "eors": x ^ y,
                    }[name]
                )
        if result is None:
            _, written = insn.regs_access()
            for register in written:
                operand = insn.reg_name(register)
                if operand not in ("apsr", "cpsr", "itstate"):
                    try:
                        regs.pop(number(operand), None)
                    except (KeyError, ValueError):
                        pass
            return
        target = number(parts[0])
        regs[target] = result
        if target == 13:
            if result[0] != "sp":
                raise ImageError(
                    f"{self.image.path}: stack pointer unknown after {insn.address:#x}"
                )
            state.sp = result[1]

    def run(self) -> None:
        entries = {name for _, name in self.image.entries}
        called = self.direct_callees(entries)
        ordered = [n for _, n in self.image.entries if n not in called]
        ordered += [n for _, n in self.image.entries if n in called]
        for name in ordered:
            if name in self.reached:
                continue
            state = "on" if self.takes_down(name) else "off"
            self.function(name, frozenset({state}), {}, {}, ())
        # A function that callers reach only with XIP on, flash_ssi_restore
        # after the second stage, is still held to the .ramfunc contract.
        for _, name in self.image.entries:
            if name not in self.walked_off and not self.takes_down(name):
                self.function(name, frozenset({"off"}), {}, {}, ())

    def takes_down(self, name: str) -> bool:
        probe = Walk(self.image)
        probe.function(name, frozenset({"on"}), {}, {}, ())
        return probe.took_down

    def direct_callees(self, entries: set[str]) -> set[str]:
        """Entries a bl of another entry names, or whose address one holds."""
        found = set()
        for name in entries:
            start, size = self.image.functions[name]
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
                    insn = next(self.decoder.disasm(body[offset : offset + 4], address, 1), None)
                    offset += insn.size if insn else 2
                    if insn and insn.mnemonic == "bl":
                        target = int(insn.op_str[1:], 0)
                callee = self.image.by_address.get(target)
                if callee in entries and callee != name:
                    found.add(callee)
        return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("elf", nargs="+", type=Path)
    parser.add_argument(
        "--sites", action="store_true", help="list each admitted site with its rule"
    )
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
            if walk.findings:
                status = 1
                for finding in walk.findings.values():
                    print(f"FAIL xip-off-image {path}: {finding}")
                continue
            print(
                f"PASS xip-off-image {path}: {len(image.entries)} entries, "
                f"{len(walk.visited)} instructions: "
                f"{' '.join(n for _, n in image.entries)}"
            )
    except (ImageError, OSError, ValueError, KeyError) as error:
        print(f"xip-off-image: {error!r}", file=sys.stderr)
        return 2
    return status


if __name__ == "__main__":
    raise SystemExit(main())
