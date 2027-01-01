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
# On the PicoCalc: drive the deep kernel paths, then read the u area stack
# watermark (kern.capacity stack_peak) and the fixed tables' peaks. The
# watermark is cumulative since boot, so run this after other measurements
# and keep the boot's messages, which carry the LCD render stack's unused
# bytes.
# usage: sh stack.sh DIR	(DIR holds snap.sh)
if test $# -lt 1
then
	echo "usage: sh stack.sh DIR"
	exit 1
fi
here=$1
sh $here/snap.sh before
cd /tmp
echo 'int main(void) { return 0; }' >s.c
cc -o s s.c
# One at a time: three walkers at once exhaust the 18-slot file table.
find /usr -print | wc -l
du -s /usr
(cd / && tar cf /dev/null bin)
ls -lR /etc | sort | head -5
if test -f /usr/tests/rp2040/sigtest
then
	/usr/tests/rp2040/sigtest
fi
n=0
while test $n -lt 20
do
	ps ax | wc -l >/dev/null
	n=`expr $n + 1`
done
sh $here/snap.sh after
echo "### done"
