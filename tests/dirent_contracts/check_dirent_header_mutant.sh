#!/bin/sh
# Copyright (c) 2026 GizmoBSD
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its
#    contributors may be used to endorse or promote products derived from
#    this software without specific prior written permission.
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

# Usage: check_dirent_header_mutant.sh COMPILER [FLAG ...]
# The <dirent.h>-only client must compile against a verbatim copy of the header
# and fail on struct dirent against the copy that lacks that spelling.
set -eu

compile()
{
    directory=$1
    shift
    "$@" -I"$directory" -c -o "$directory/dirent_client.o" dirent_client.c \
        >"$directory/compile.log" 2>&1
}

if ! compile dirent_header_control "$@"; then
    echo "dirent header: the verbatim copy does not compile" >&2
    cat dirent_header_control/compile.log >&2
    exit 1
fi
status=0
compile dirent_header_mutant "$@" || status=$?
if [ "$status" -ne 1 ]; then
    echo "dirent header: the mutant compile returned $status, expected 1" >&2
    cat dirent_header_mutant/compile.log >&2
    exit 1
fi
if ! grep -Fq "struct dirent" dirent_header_mutant/compile.log; then
    echo "dirent header: the mutant fails for another reason" >&2
    cat dirent_header_mutant/compile.log >&2
    exit 1
fi
echo "PASS dirent header mutation dirent_spelling rejected"
