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
# On the PicoCalc: time the three sleeps that a priority change would move --
# the keyboard request queue, the audio drain nap and the sysctl copy lock --
# idle and with one CPU-bound process. time(1) gives the total of each block;
# the figure is a mean per operation, not a distribution. Run as root.
# usage: sh latency.sh [RUNS]
runs=5
if test $# -ge 1
then
	runs=$1
fi
k=machdep.picocalc.battery
a="$k $k $k $k $k $k $k $k $k $k"
a="$a $a $a $a $a $a $a $a $a $a"
m="kern.version hw.machine hw.model hw.pagesize kern.ostype kern.osrelease"
m="$m $m $m $m $m $m $m $m"
sysctl kern.version $k
for load in idle loaded
do
	r=1
	while test $r -le $runs
	do
		pid=
		if test $load = loaded
		then
			sh -c 'while :; do :; done' &
			pid=$!
			sleep 2
		fi
		echo "### kbd $load run=$r ops=100"
		time sysctl $a >/dev/null
		echo "### audio $load run=$r bytes=32768"
		time dd if=/dev/zero of=/dev/audio bs=1k count=32
		echo "### sysctl2 $load run=$r ops=96"
		sysctl $m >/dev/null &
		other=$!
		time sysctl $m >/dev/null
		# The load stops before the wait. The shell's wait for the
		# timed command can reap the background sysctl, and /bin/sh
		# then keeps a later wait for that pid until every child has
		# exited (await in bin/sh/service.c).
		if test -n "$pid"
		then
			kill $pid
		fi
		wait
		r=`expr $r + 1`
	done
done
echo "### done"
