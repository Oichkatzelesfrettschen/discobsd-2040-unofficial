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
# On the board, last step of a session: force the two halting paths of issue
# 840 by writing kernel memory. callfree (sys/kern/kern_clock.c) heads the
# free callout list: 0 makes a later timeout() call panic "K09"; 1 makes it
# load through an unaligned pointer, a HardFault reported as "R03". The write
# needs securelevel 0 (single user: shutdown now). INDEX is the address of
# callfree divided by 4, from the running kernel's own ELF; arms.sh word
# prints it. The script refuses unless the word it finds there is an SRAM
# pointer.
# usage: GIZMOBSD_BOARD_PANIC=run sh panic.sh k09|fault INDEX
if test "$GIZMOBSD_BOARD_PANIC" != run
then
	echo "panic.sh: set GIZMOBSD_BOARD_PANIC=run to arm; nothing done"
	exit 1
fi
if test $# -lt 2
then
	echo "usage: GIZMOBSD_BOARD_PANIC=run sh panic.sh k09|fault INDEX"
	exit 1
fi
index=$2
sysctl kern.version
level=`sysctl -n kern.securelevel`
if test "$level" != 0 -a "$level" != -1
then
	echo "panic.sh: securelevel $level refuses the write; shutdown now first"
	exit 1
fi
word=`dd if=/dev/kmem bs=4 skip=$index count=1 | od -x`
echo "$word"
case "$word" in
*' 2000'*|*' 2001'*|*' 2002'*|*' 2003'*) ;;
*)	echo "panic.sh: no SRAM pointer at that index; nothing written"
	exit 1 ;;
esac
case $1 in
k09)	dd if=/dev/zero of=/tmp/panic.word bs=4 count=1 ;;
fault)	printf '\001\000\000\000' >/tmp/panic.word ;;
*)	echo "panic.sh: the first argument is k09 or fault"; exit 1 ;;
esac
sync
sync
sleep 2
dd if=/tmp/panic.word of=/dev/kmem bs=4 count=1 seek=$index conv=notrunc
sleep 1
sleep 1
sleep 1
echo "panic.sh: the kernel did not halt"
