"""Extract exec_script_check(), exec_finish() and exec_image_access() for an ILP32 host gate."""

# Copyright (c) 2026 GizmoBSD
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# Redistributions of source code must retain the above copyright notice, this
# list of conditions and the following disclaimer.
# Redistributions in binary form must reproduce the above copyright notice,
# this list of conditions and the following disclaimer in the documentation
# and/or other materials provided with the distribution.
# Neither the name of the copyright holder nor the names of its contributors
# may be used to endorse or promote products derived from this software
# without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
# DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

import argparse
import hashlib
from pathlib import Path

from swap_ioctl_extract import extract_function

CHECK_SIGNATURE = "int\nexec_script_check(struct exec_params *epp)"
FINISH_SIGNATURE = "static void\nexec_finish(struct exec_params *epp, struct inode *ip)"
ACCESS_SIGNATURE = "int\nexec_image_access(struct exec_params *epp, struct inode *ip)"
UNLOCK = "    iunlock(epp->ip);\n"
RECORD = "    epp->flags |= EXEC_SCRIPT_UNLOCKED;\n"
RELEASE = (
    "        if (epp->flags & EXEC_SCRIPT_UNLOCKED)\n"
    "            irele(ip);\n"
    "        else\n"
    "            iput(ip);\n"
)

RESTORE = "            iput(ip);\n        u.u_error = error;\n"

CALLER = "    epp->uid = u.u_uid;\n    epp->gid = u.u_groups[0];\n"
NOEXEC = (
    "    if (INODE_FILESYSTEM(ip)->fs_flags & MNT_NOEXEC)\n"
    "        return EACCES;\n"
)
NOSUID = "    if ((INODE_FILESYSTEM(ip)->fs_flags & MNT_NOSUID) == 0) {\n"
INTERPRETER = (
    "    if ((error = exec_image_access(epp, ip)) != 0)\n"
    "        goto done;\n"
)

# Each mutant names the extracted function it changes. The first four break
# one part of the rule that the script's inode lock is released before the
# interpreter lookup and stays released; the last four break the choice of
# the image's credentials.
MUTATIONS = {
    # The lookup runs with the script still locked.
    "lookup-locked": (CHECK_SIGNATURE, UNLOCK + RECORD, ""),
    # The lock is released and exec_finish() is not told.
    "release-unrecorded": (CHECK_SIGNATURE, RECORD, ""),
    # exec_finish() unlocks an inode this process no longer holds locked.
    "finish-unlocks": (FINISH_SIGNATURE, RELEASE, "        iput(ip);\n"),
    # An error of the release replaces the exec's result.
    "release-error-kept": (
        FINISH_SIGNATURE,
        RESTORE,
        "            iput(ip);\n        (void)error;\n",
    ),
    # The credentials start from whatever the parameters held.
    "caller-reset-dropped": (ACCESS_SIGNATURE, CALLER, ""),
    # An image on a noexec mount is accepted.
    "noexec-ignored": (ACCESS_SIGNATURE, NOEXEC, ""),
    # A nosuid mount still grants set-ID credentials.
    "nosuid-ignored": (ACCESS_SIGNATURE, NOSUID, "    {\n"),
    # The set-ID bits of the script survive the interpreter lookup.
    "script-bits-kept": (CHECK_SIGNATURE, INTERPRETER, ""),
}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mutation", choices=sorted(MUTATIONS))
    arguments = parser.parse_args()

    parts = []
    for name, signature in (
        ("sys/kern/kern_exec.c", FINISH_SIGNATURE),
        ("sys/kern/kern_exec.c", ACCESS_SIGNATURE),
        ("sys/kern/exec_script.c", CHECK_SIGNATURE),
    ):
        source_bytes = (arguments.root / name).read_bytes()
        function = extract_function(source_bytes.decode(), signature, signature)
        if arguments.mutation and MUTATIONS[arguments.mutation][0] == signature:
            _, before, after = MUTATIONS[arguments.mutation]
            if function.count(before) != 1:
                raise SystemExit(arguments.mutation + ": expected one production pattern")
            function = function.replace(before, after, 1)
        parts.append(
            "/* Extracted from "
            + name
            + " SHA-256 "
            + hashlib.sha256(source_bytes).hexdigest()
            + ". */\n"
            + function
        )
    arguments.output.write_text("\n\n".join(parts) + "\n")


if __name__ == "__main__":
    main()
