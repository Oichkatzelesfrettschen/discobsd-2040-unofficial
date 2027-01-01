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
# On the PicoCalc under PICOCALC_SD_DIAG, first after login: record what the
# diagnostic kernel reports, then swap under load. A DIAGNOSTIC kernel panics
# K68 if sched() selects a lock or buffer holder for swap-out.
# usage: sh diagboot.sh DIR	(DIR holds these scripts, absolute)
if test $# -lt 1
then
	echo "usage: sh diagboot.sh DIR"
	exit 1
fi
here=$1
sysctl kern.version
sysctl kern.securelevel
sysctl machdep.diag_stats
sysctl machdep.watchdog_reason machdep.watchdog_site
sh $here/snap.sh diag-start
n=1
while test $n -le 5
do
	echo "### swap load $n"
	time sh $here/swapload.sh $here x x x x x
	n=`expr $n + 1`
done
sync
sh $here/snap.sh diag-end
sysctl machdep.diag_msgbuf
echo "### done"
