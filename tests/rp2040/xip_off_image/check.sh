#!/bin/sh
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
# Calibration of tools/verify_rp2040_xip_off_image.py on linked fixtures: the
# clean fixture has to pass, and each fixture built with one defect has to
# fail with exit 1, with that defect's reason and target and no other reason.
# PYTHON names the interpreter and GCCPREFIX the cross toolchain prefix.
set -eu

: "${PYTHON:?set PYTHON to the intended interpreter}"
here=$(cd "$(dirname "$0")" && pwd)
verifier=$here/../../../tools/verify_rp2040_xip_off_image.py
cc=${GCCPREFIX:-arm-none-eabi}-gcc
nm=${GCCPREFIX:-arm-none-eabi}-nm
work=$(mktemp -d "${TMPDIR:-/tmp}/xipoffimage.XXXXXX")
trap 'rm -rf "$work"' EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

"$PYTHON" -c 'import capstone, elftools'

# link NAME [DEFINE]: build the fixture, with DEFINE when given.  libgcc
# lands in .text, as it does in a kernel.
link()
{
	"$cc" -std=gnu17 -Os -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft \
	    -ffreestanding -nostdlib -nostartfiles -Wall -Wextra -Werror \
	    -Wl,--fatal-warnings -Wl,-z,noexecstack -Wl,--build-id=none \
	    -Wl,--entry=entry -Wl,--section-start=.text=0x10000100 \
	    -Wl,--section-start=.ramfunc=0x20030100 \
	    -Wl,--section-start=.bss=0x20031000 \
	    ${2:+-D"$2"} -o "$work/$1.elf" "$here/fixture.c" -lgcc
	[ -s "$work/$1.elf" ]
}

link clean
"$PYTHON" "$verifier" "$work/clean.elf" >"$work/clean.out"
grep -q '^PASS xip-off-image .*: 2 entries' "$work/clean.out"

# reject NAME DEFINE SYMBOL PATTERN: the link must hold SYMBOL, so that a
# compiler that lowers the defect another way is an error, and every finding
# must match PATTERN.
reject()
{
	link "$1" "$2"
	if ! "$nm" "$work/$1.elf" | grep -q " $3"; then
		echo "xip-off-image: fixture $1 links no symbol matching $3" >&2
		exit 1
	fi
	_rc=0
	"$PYTHON" "$verifier" "$work/$1.elf" >"$work/$1.out" 2>&1 || _rc=$?
	if [ "$_rc" -ne 1 ]; then
		echo "xip-off-image: fixture $1 gave exit $_rc, expected 1" >&2
		cat "$work/$1.out" >&2
		exit 1
	fi
	if ! grep -q "$4" "$work/$1.out" || grep -v "$4" "$work/$1.out" >&2; then
		echo "xip-off-image: fixture $1 failed for another reason" >&2
		cat "$work/$1.out" >&2
		exit 1
	fi
	sed 's/^FAIL xip-off-image [^ ]* /xip-off-image: rejected: /' "$work/$1.out"
}

reject helper BAD_HELPER flash_note ': xip-call: .*<flash_note>$'
reject switch BAD_SWITCH __gnu_thumb1_case_ \
    ': switch-helper: .*<____gnu_thumb1_case_[a-z]*_veneer>$'
# libgcc gives __aeabi_uidiv and __udivsi3 one address.
reject divide BAD_DIVIDE __aeabi_uidiv \
    ': xip-call: .*<\(__aeabi_uidiv\|__udivsi3\)>$'
reject memcpy BAD_MEMCPY memcpy ': xip-call: .*<memcpy>$'
reject literal BAD_LITERAL flash_erase ': xip-data: .*data at 0x10001234$'
reject rom-data BAD_ROMDATA flash_erase \
    ': xip-data: .*flash_range_program reads 0x10001234$'
reject indirect BAD_INDIRECT flash_erase \
    ': indirect-call: .*register target unproven$'
reject orphan BAD_ORPHAN ram_orphan \
    ': xip-call: entry ram_orphan.*<flash_note>$'

reject late BAD_LATE ram_late \
    ': xip-call: entry ram_late.*<flash_note>$'
reject trap BAD_TRAP flash_erase ': trap: .*: svc$'

# An image the verifier cannot judge is an error, exit 2, never a pass.
# unreadable NAME PATTERN
unreadable()
{
	_rc=0
	"$PYTHON" "$verifier" "$work/$1.elf" >"$work/$1.out" 2>&1 || _rc=$?
	if [ "$_rc" -ne 2 ] || ! grep -q "$2" "$work/$1.out"; then
		echo "xip-off-image: image $1 gave exit $_rc" >&2
		cat "$work/$1.out" >&2
		exit 1
	fi
}

link no-section 'RAM=__attribute__((noinline))'
unreadable no-section 'no \.ramfunc section'
printf '%s\n' 'const int word __attribute__((section(".ramfunc"))) = 1;' \
    'void entry(void) { }' >"$work/empty.c"
"$cc" -mcpu=cortex-m0plus -mthumb -ffreestanding -nostdlib -nostartfiles \
    -Wl,--build-id=none -Wl,--entry=entry \
    -Wl,--section-start=.ramfunc=0x20030100 -o "$work/no-function.elf" \
    "$work/empty.c"
unreadable no-function 'holds no function'

echo "xip-off-image: clean fixture passed, 10 defects rejected," \
    "2 unreadable images refused"
