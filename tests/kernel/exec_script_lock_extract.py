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

EXECVE_SIGNATURE = "void\nexecve(void)"
LOOKUP_SIGNATURE = (
    "static __attribute__((noinline)) struct inode *\nexec_lookup(struct execa *uap)"
)
EXECVE_CALL = "    if ((error = exec_image_access(&eparam, ip)) != 0) {\n"
EXECVE_CHECK = "    if ((error = exec_check(&eparam)))\n"

# Each mutant names the extracted function it changes. The first four break
# one part of the rule that the script's inode lock is released before the
# interpreter lookup and stays released; the next seven break the choice of
# the image's credentials. The last removes execve()'s own call, which
# require_execve_call() refuses before a fixture is written, since execve()
# itself is not compiled here.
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
    # The script's credential survives where the interpreter sets the other.
    "script-bit-beside-interpreter-bit": (
        CHECK_SIGNATURE,
        INTERPRETER,
        "    int script_uid = epp->uid, script_gid = epp->gid;\n"
        + INTERPRETER
        + "    if ((ip->i_mode & (ISUID | ISGID)) == ISGID)\n"
        "        epp->uid = script_uid;\n"
        "    if ((ip->i_mode & (ISUID | ISGID)) == ISUID)\n"
        "        epp->gid = script_gid;\n",
    ),
    # The interpreter's bits are dropped when the script carried its own.
    "interpreter-bits-dropped-after-script-bits": (
        CHECK_SIGNATURE,
        INTERPRETER,
        "    int chosen = epp->uid != u.u_uid || epp->gid != u.u_groups[0];\n"
        + INTERPRETER
        + "    if (chosen) {\n        epp->uid = u.u_uid;\n"
        "        epp->gid = u.u_groups[0];\n    }\n",
    ),
    # A nosuid mount under the script suppresses the interpreter's bits.
    "script-mount-binds-interpreter": (
        ACCESS_SIGNATURE,
        NOSUID,
        "    if (((INODE_FILESYSTEM(ip)->fs_flags | (epp->ip != NULL ?\n"
        "        INODE_FILESYSTEM(epp->ip)->fs_flags : 0)) & MNT_NOSUID) == 0) {\n",
    ),
    # execve()'s lookup leaves a final symbolic link unfollowed.
    "lookup-nofollow": (
        LOOKUP_SIGNATURE,
        "LOOKUP, FOLLOW, uap->fname",
        "LOOKUP, 0, uap->fname",
    ),
    # execve() no longer chooses credentials for the named file.
    "execve-call-dropped": (EXECVE_SIGNATURE, EXECVE_CALL, "    if (0) {\n"),
}


def require_execve_call(function: str) -> None:
    """Refuse an execve() that reaches the handlers without choosing credentials."""
    call = function.find(EXECVE_CALL)
    check = function.find(EXECVE_CHECK)
    if function.count(EXECVE_CALL) != 1 or check < 0 or call > check:
        raise SystemExit(
            "FAIL execve chooses the named file's credentials before the handlers run"
        )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mutation", choices=sorted(MUTATIONS))
    arguments = parser.parse_args()

    execve = extract_function(
        (arguments.root / "sys/kern/kern_exec.c").read_text(),
        EXECVE_SIGNATURE,
        EXECVE_SIGNATURE,
    )
    if arguments.mutation == "execve-call-dropped":
        _, before, after = MUTATIONS[arguments.mutation]
        execve = execve.replace(before, after, 1)
    require_execve_call(execve)

    parts = []
    for name, signature in (
        ("sys/kern/kern_exec.c", FINISH_SIGNATURE),
        ("sys/kern/kern_exec.c", ACCESS_SIGNATURE),
        ("sys/kern/kern_exec.c", LOOKUP_SIGNATURE),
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
