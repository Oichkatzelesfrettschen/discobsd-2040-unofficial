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
# On the bare Pico (flash root), after a fresh flash: the November trim
# workload (docs/research/trim-survey/board/arms) -- six compiles, a 24 KB
# file made and removed, two compiles -- followed by sixteen more compiles,
# with the counters read between steps. Output goes to the console: a log
# file would add root writes to the count.
# usage: sh storage.sh DIR	(DIR holds snap.sh)
if test $# -lt 1
then
	echo "usage: sh storage.sh DIR"
	exit 1
fi
here=$1
cd /tmp
echo 'char *ctime(long *); long time(long *); int printf(char *, ...);' >d.c
echo 'int main(void) { long t = time(0); printf("%s", ctime(&t)); return 0; }' >>d.c
sync
sh $here/snap.sh start
n=1
while test $n -le 24
do
	echo "### compile $n"
	time cc -o d d.c
	sync
	sh $here/snap.sh compile-$n
	if test $n -eq 6
	then
		dd if=/dev/zero of=z bs=1k count=24
		sync
		sh $here/snap.sh dd24
		rm z
		sync
		sh $here/snap.sh rm24
	fi
	n=`expr $n + 1`
done
./d
df /
echo "### done"
