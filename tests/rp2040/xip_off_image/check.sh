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
	    -Wl,--section-start=.far=0x20100000 \
	    ${2:+-D"$2"} -o "$work/$1.elf" "$here/fixture.c" \
	    ${3:+"$3"} -lgcc
	[ -s "$work/$1.elf" ]
}

link clean
"$PYTHON" "$verifier" "$work/clean.elf" >"$work/clean.out"
grep -q '^PASS xip-off-image .*: 2 entries' "$work/clean.out"

# reject NAME DEFINE SYMBOL PATTERN: the link must hold SYMBOL, so that a
# compiler that lowers the defect another way is an error, and the one finding
# must match PATTERN.
rejected=0
reject()
{
	rejected=$((rejected + 1))
	link "$1" "$2" "${5:-}"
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
	if [ "$(wc -l <"$work/$1.out")" -ne 1 ] ||
	    ! grep -q "$4" "$work/$1.out"; then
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
reject connect-only BAD_CONNECT_ONLY flash_other \
    ': xip-call: .*<flash_other>$'
reject exit-only BAD_EXIT_ONLY flash_other ': xip-call: .*<flash_other>$'
reject returns-off BAD_RETURNS_OFF flash_erase \
    ': returns-off: entry flash_erase.*with XIP off$'
reject veneer-name BAD_VENEER_NAME __x_veneer \
    ': xip-call: entry __x_veneer.*<flash_note>$'
reject notype BAD_NOTYPE ram_untyped ': unnamed-code: .*covers it$'
reject add-pc BAD_ADD_PC ram_case ': indirect-call: .*ram_case, .*unproven$'
reject pop-pc BAD_POP_PC ram_case ': xip-call: .*ram_case, .*<flash_note>$'
reject join BAD_JOIN ram_case ': xip-data: .*ram_case, .*0x10000040$'
reject join-other BAD_JOIN_OTHER ram_case \
    ': xip-data: .*ram_case, .*0x10000040$'
reject table BAD_TABLE ram_case ': xip-data: .*flash-derived address$'
reject argument BAD_ARGUMENT ram_read \
    ': xip-data: .*ram_read, .*0x10000040$'
reject result BAD_RESULT ram_where ': xip-data: .*ram_case, .*0x10000040$'
reject ldm BAD_LDM ram_case ': xip-data: .*ram_case, .*0x1000004[04]$'
reject recursion BAD_RECURSION ram_again \
    ': xip-call: entry ram_again.*<flash_note>$'
reject store-slot BAD_STORE_SLOT ram_case ': flrom-store: .* in flrom$'
reject stale-stack BAD_STALE_STACK ram_evil \
    ': indirect-call: .*ram_case, .*register target unproven$'
reject frame BAD_FRAME ram_frame \
    ': indirect-call: .*ram_case, .*register target unproven$'
reject built BAD_BUILT_ADDRESS ram_case ': xip-data: .*0x10ffffff$'
reject unmodeled BAD_UNMODELED ram_case ': unmodeled: .*adcs on constants$'
reject tail BAD_TAIL ram_away \
    ': xip-data: .*ram_case -> ram_away, .*0x10000040$'
reject fall BAD_FALL ram_case ': outside-code: .*ram_case, '
reject far BAD_FAR far_code ': outside-call: .*ram_case, .*0x20100000 '
reject middle BAD_MIDDLE ram_case ': no-symbol: .*ram_case, '
reject caller BAD_CALLER ram_leaf ': indirect-call: .*ram_case, '
reject boot2 BAD_BOOT2 ram_case ': indirect-call: .*ram_case, '
# Two units, each with a static helper(); the one that calls flash is bad.
"$cc" -std=gnu17 -Os -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft \
    -ffreestanding -Wall -Wextra -Werror -DDUP_UNIT \
    -c -o "$work/dup-unit.o" "$here/fixture.c"
reject dup BAD_DUP helper ': xip-call: .*helper.*<flash_note>$' \
    "$work/dup-unit.o"

# The admitted sites are pinned: an access through a pointer the walk cannot
# compute passes alone and fails against the list the clean fixture gives.
# differ NAME PIN PATTERN
differ()
{
	_rc=0
	"$PYTHON" "$verifier" --pin "$work/$2" "$work/$1.elf" \
	    >"$work/$1.pin.out" 2>&1 || _rc=$?
	if [ "$_rc" -ne 1 ] || [ "$(wc -l <"$work/$1.pin.out")" -ne 1 ] ||
	    ! grep -q "$3" "$work/$1.pin.out"; then
		echo "xip-off-image: pin of $1 against $2 gave exit $_rc" >&2
		cat "$work/$1.pin.out" >&2
		exit 1
	fi
	sed 's/^FAIL xip-off-image [^ ]* /xip-off-image: rejected: /' \
	    "$work/$1.pin.out"
}

link new-access BAD_NEW_ACCESS
"$PYTHON" "$verifier" "$work/new-access.elf" >"$work/new-access.out"
"$PYTHON" "$verifier" --update-pin "$work/clean.pin" "$work/clean.elf" \
    >/dev/null
"$PYTHON" "$verifier" --update-pin "$work/new.pin" "$work/new-access.elf" \
    >/dev/null
"$PYTHON" "$verifier" --pin "$work/clean.pin" "$work/clean.elf" >/dev/null
: >"$work/empty.pin"
differ new-access clean.pin \
    ': new-site: unjudged | ram_case | ldr r0, \[r0\] '
differ clean new.pin ': site-gone: unjudged | ram_case | .*--update-pin$'
differ clean empty.pin ': no-expectation: '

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

link stack-depth BAD_STACK_DEPTH
unreadable stack-depth 'stack depth differs'
link stack-pointer BAD_STACK_POINTER
unreadable stack-pointer 'stack pointer unknown'
link no-section 'RAM=__attribute__((noinline))'
unreadable no-section 'no \.ramfunc section'
printf '%s\n' 'const int word __attribute__((section(".ramfunc"))) = 1;' \
    'void entry(void) { }' >"$work/empty.c"
"$cc" -mcpu=cortex-m0plus -mthumb -ffreestanding -nostdlib -nostartfiles \
    -Wl,--build-id=none -Wl,--entry=entry \
    -Wl,--section-start=.ramfunc=0x20030100 -o "$work/no-function.elf" \
    "$work/empty.c"
unreadable no-function 'holds no function'

echo "xip-off-image: clean fixture passed, $rejected defects rejected," \
    "4 unreadable images refused, 3 site-list differences reported"