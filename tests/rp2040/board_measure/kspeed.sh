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
# On the PicoCalc: four kernel-bound workloads, each timed RUNS times --
# process creation, pipe transfer, file write with sync, and three
# concurrent process loops that compete for the one user window. The same
# root runs under each kernel, so the kernel is the only difference.
# usage: sh kspeed.sh DIR [RUNS]	(DIR holds these scripts)
if test $# -lt 1
then
	echo "usage: sh kspeed.sh DIR [RUNS]"
	exit 1
fi
here=$1
runs=5
if test $# -ge 2
then
	runs=$2
fi
sysctl kern.version
r=1
while test $r -le $runs
do
	echo "### proc run=$r"
	time sh $here/forks.sh x x x x x x x x x x
	echo "### pipe run=$r"
	time sh -c 'dd if=/dev/zero bs=1k count=1024 | dd bs=1k of=/dev/null'
	echo "### file run=$r"
	time sh -c 'dd if=/dev/zero of=/tmp/kspeed bs=1k count=512; sync'
	rm /tmp/kspeed
	sync
	echo "### swap run=$r"
	time sh $here/swapload.sh $here x x x
	r=`expr $r + 1`
done
echo "### done"
