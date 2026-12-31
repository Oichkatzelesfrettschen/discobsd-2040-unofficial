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
#
# On the build host: build the measurement kernels that the tree's targets do
# not name, from copies of the generated kernel directories.
#   trim     PICO with STORAGE_STATS
#   notrim   the same without TRIM_ON_FREE
#   sd-os    PICOCALC_SD with COPTS=-Os, the baseline of sd-o2
#   sd-o2    PICOCALC_SD with COPTS=-O2
# Run "bmake MACHINE=rp2040 picocalc-sd-kernel" first, which builds the host
# tools. Each arm leaves OUT/ARM.uf2 and OUT/ARM.elf; the kernel directories
# are moved to the trash afterward.
# usage: sh arms.sh build OUT
#        sh arms.sh word UNIX.ELF	(panic.sh's INDEX for that kernel)
set -eu

word() {
	address=$(arm-none-eabi-nm "$1" | awk '$3 == "callfree" { print $1 }')
	[ -n "$address" ] || { echo "arms.sh: no callfree in $1" >&2; exit 1; }
	echo $((0x$address / 4))
}

build() {
	arm=$1 from=$2 drop=$3
	shift 3
	dir=$top/sys/arch/rp2040/compile/MEAS_$arm
	[ ! -e "$dir" ] || { echo "arms.sh: $dir exists" >&2; exit 1; }
	mkdir "$dir"
	for f in Makefile Config ioconf.c swapunix.c; do
		cp "$top/sys/arch/rp2040/compile/$from/$f" "$dir/$f"
	done
	if [ -n "$drop" ]; then
		grep -q -e "-D$drop\$" "$dir/Makefile" ||
		    { echo "arms.sh: $from does not define $drop" >&2; exit 1; }
		sed "/-D$drop\$/d" "$dir/Makefile" >"$dir/Makefile.new"
		mv "$dir/Makefile.new" "$dir/Makefile"
	fi
	bmake -C "$dir" MACHINE=rp2040 -j"$jobs" "$@"
	cp "$dir/unix.uf2" "$out/$arm.uf2"
	cp "$dir/unix.elf" "$out/$arm.elf"
	trash-put "$dir"
	arm-none-eabi-size "$out/$arm.elf"
	echo "$arm: panic index $(word "$out/$arm.elf")"
}

case ${1-} in
word)
	word "${2?usage: sh arms.sh word UNIX.ELF}"
	;;
build)
	mkdir -p "${2?usage: sh arms.sh build OUT}"
	out=$(cd "$2" && pwd)
	top=$(cd "$(dirname "$0")/../../.." && pwd)
	jobs=$(sh "$top/tools/online-cpus.sh")
	build trim PICO "" STORAGE_STATS=yes
	build notrim PICO TRIM_ON_FREE STORAGE_STATS=yes
	build sd-os PICOCALC_SD "" COPTS=-Os
	build sd-o2 PICOCALC_SD "" COPTS=-O2
	;;
*)
	echo "usage: sh arms.sh build OUT | word UNIX.ELF" >&2
	exit 2
	;;
esac
