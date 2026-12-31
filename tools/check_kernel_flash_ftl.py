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
"""Fail when a linked RP2040 kernel's Dhara symbols disagree with its Config.

Usage: check_kernel_flash_ftl.py --self-test
       check_kernel_flash_ftl.py [--nm NM] [--config CONFIG] ELF...

A kernel whose Config has "options FLASH_ROOT_FTL" must define the Dhara map,
and a kernel without the option must have zero symbols that name dhara_. CONFIG
defaults to the Config beside each ELF. The tool exits 0 when every kernel
agrees, 1 when one disagrees and 2 when an input cannot be read or nm reports
an empty symbol table.
"""

import argparse
import re
import shlex
import subprocess
import sys
from pathlib import Path

OPTION = re.compile(r"^options\s+FLASH_ROOT_FTL(?:\s|#|$)", re.MULTILINE)
REQUIRED = "dhara_map_init"


class InputError(Exception):
    """A Config, ELF or symbol listing does not describe a kernel."""


def symbol_names(listing):
    """Return the symbol names of an `nm` listing."""
    names = [line.split()[-1] for line in listing.splitlines() if line.strip()]
    if not names:
        raise InputError("empty symbol table")
    return names


def verdict(config, listing):
    """Return the disagreement between a Config text and a listing, or None."""
    names = symbol_names(listing)
    if OPTION.search(config):
        if REQUIRED not in names:
            return f"FLASH_ROOT_FTL is configured and {REQUIRED} is absent"
        return None
    present = sorted(name for name in names if "dhara_" in name)
    if present:
        return ("FLASH_ROOT_FTL is not configured and the kernel holds "
                + ", ".join(present[:4]))
    return None


def check(elf, config, nm):
    try:
        text = config.read_text(encoding="utf-8")
        result = subprocess.run([*shlex.split(nm), str(elf)], capture_output=True,
                                text=True, check=False)
    except OSError as error:
        raise InputError(str(error)) from error
    if result.returncode:
        raise InputError(f"{elf}: nm exit {result.returncode}: {result.stderr.strip()}")
    return verdict(text, result.stdout)


def self_test():
    flash = "options         FLASH_ROOT_FTL   # Dhara\n"
    card = "# FLASH_ROOT_FTL is left out.\noptions         SYSTRACE\n"
    layered = "10000000 T dhara_map_init\n10000010 T dhara_map_read\n"
    bare = "10000000 T flopen\n"
    cases = (
        (flash, layered, False),
        (card, bare, False),
        (card, layered, True),
        (card, "10000000 t dhara_nand_read\n", True),
        (flash, bare, True),
    )
    for number, (config, listing, rejected) in enumerate(cases):
        if (verdict(config, listing) is not None) != rejected:
            print(f"FAIL kernel-flash-ftl self-test case {number}", file=sys.stderr)
            return 1
    try:
        verdict(card, "")
    except InputError:
        print("PASS kernel-flash-ftl self-test")
        return 0
    print("FAIL kernel-flash-ftl self-test: an empty listing passed", file=sys.stderr)
    return 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--nm", default="arm-none-eabi-nm")
    parser.add_argument("--config", type=Path)
    parser.add_argument("elf", nargs="*", type=Path)
    args = parser.parse_args()
    if args.self_test:
        return self_test()
    if not args.elf:
        parser.error("name at least one kernel ELF")
    status = 0
    for elf in args.elf:
        try:
            problem = check(elf, args.config or elf.parent / "Config", args.nm)
        except InputError as error:
            print(f"ERROR kernel-flash-ftl: {error}", file=sys.stderr)
            return 2
        if problem is None:
            print(f"PASS kernel-flash-ftl {elf}")
        else:
            print(f"FAIL kernel-flash-ftl {elf}: {problem}", file=sys.stderr)
            status = 1
    return status


if __name__ == "__main__":
    sys.exit(main())
