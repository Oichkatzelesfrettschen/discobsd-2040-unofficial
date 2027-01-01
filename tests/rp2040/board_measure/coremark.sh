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
# On the PicoCalc: run every /usr/bin/cm-* level ROUNDS times, rotating the
# order each round so that no level keeps one position. Run as root, which
# clearing the XIP cache counters requires.
# usage: sh coremark.sh [ROUNDS]
rounds=10
if test $# -ge 1
then
	rounds=$1
fi
levels="Og O1 O2 O3 Os Oz O2lto O3lto O3ltou"
for l in $levels
do
	test -f /usr/bin/cm-$l || { echo "coremark: /usr/bin/cm-$l is missing"; exit 1; }
done
sysctl kern.version
r=1
while test $r -le $rounds
do
	for l in $levels
	do
		sysctl -w machdep.xip_acc=0
		sysctl -w machdep.xip_hit=0
		echo "### run round=$r level=$l"
		/usr/bin/cm-$l | egrep 'Iterations/Sec|Total ticks|Correct operation|ERROR'
		sysctl machdep.xip_acc machdep.xip_hit
	done
	set $levels
	first=$1
	shift
	levels="$* $first"
	sync
	r=`expr $r + 1`
done
echo "### done"
