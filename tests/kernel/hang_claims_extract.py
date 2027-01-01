"""Extract the scheduler, sleep, script exec and audio write definitions for one host gate."""

# Copyright (c) 2026 GizmoBSD
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# * Redistributions of source code must retain the above copyright notice, this
#   list of conditions and the following disclaimer.
# * Redistributions in binary form must reproduce the above copyright notice,
#   this list of conditions and the following disclaimer in the documentation
#   and/or other materials provided with the distribution.
# * Neither the name of the copyright holder nor the names of its
#   contributors may be used to endorse or promote products derived from
#   this software without specific prior written permission.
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
from pathlib import Path

from swap_ioctl_extract import extract_function


def definitions(source: str, *signatures: str) -> str:
    return "\n\n".join(extract_function(source, s, s) for s in signatures)


def macro(source: str, name: str) -> str:
    lines = [
        line
        for line in source.splitlines()
        if line.startswith("#define") and line.split()[1] == name
    ]
    if len(lines) != 1:
        raise SystemExit("hang_claims_extract: " + name + " is not unique")
    return lines[0]


def sleep_priority(source: str, channel: str) -> str:
    """Return the priority argument of every sleep() on channel; they must agree."""
    call = "sleep((caddr_t)&" + channel + ", "
    found = {part.split(");")[0] for part in source.split(call)[1:]}
    if len(found) != 1:
        raise SystemExit("hang_claims_extract: sleeps on " + channel + " disagree")
    return found.pop()


def replace_once(text: str, before: str, after: str, label: str) -> str:
    if text.count(before) != 1:
        raise SystemExit(label + ": expected one production pattern")
    return text.replace(before, after, 1)


UNLOCK = "    iunlock(epp->ip);\n    epp->flags |= EXEC_SCRIPT_UNLOCKED;\n"
INTERPRETED = " ||\n        (epp->flags & EXEC_INTERPRETED) != 0)"
# The residency clause of the unlanded priority band (commit c9c562d9e).
STAY = "        if (! (in_core->p_flag & SLOCK) &&\n"
BAND = (
    "        int disk_wait = in_core->p_pri >= PINOD && in_core->p_pri <= PRIBIO + 1 &&\n"
    "            (in_core->p_stat == SRUN ||\n"
    "             (in_core->p_stat == SSLEEP &&\n"
    "              ! (in_core->p_flag & P_SINTR) && in_core->p_slptime < 2));\n"
    "        if (! (in_core->p_flag & SLOCK) && ! disk_wait &&\n"
)
RESTORE_CLEAR = "    u.u_error = 0;\n    ILOCK(p->p_tip);\n"
NICE = "(out_time >= 2 || swapped_out->p_time >= 127) &&"
RANK = "rptime = rp->p_time - rp->p_nice * 8;"
BODY_READ = (
    "            error = rdwri(UIO_READ, p->p_tip, dst, len,\n"
    "                offset, IO_UNIT, &resid);\n"
    "            if (resid != 0)\n"
    "                error = -1;\n"
)
RELEASE_LOCK = "    ilock(ip);\n    exec_text_unhold(ip);\n"

# Each mutant restores a defect the claim names, applies the unlanded change
# the claim is about, or applies the proposed repair of a defect the gate
# records as present.
MUTATIONS = (
    "script-locked",
    "interpreted-ignored",
    "band-guard",
    "band-guard-moved",
    "moved-priorities",
    "restore-keeps-error",
    "nice-weight",
    "floor-unweighted",
    "rank-ignores-nice",
    "nice-unsigned",
    "body-read-ignored",
    "release-unlocked",
)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mutation", choices=MUTATIONS)
    args = parser.parse_args()

    def read(name: str) -> str:
        return (args.root / name).read_text()

    synch = read("sys/kern/kern_synch.c")
    synch = synch[synch.index("#define SQSIZE") :]
    synch = replace_once(synch, "\nswtch(void)\n{", "\nkernel_swtch(void)\n{", "swtch")
    bio = read("sys/kern/ufs_bio.c")
    inode = read("sys/kern/sys_inode.c")
    text = read("sys/kern/exec_aout.c")
    execs = read("sys/kern/kern_exec.c")
    script = read("sys/kern/exec_script.c")
    conf = read("sys/kern/exec_conf.c")
    sched = definitions(read("sys/kern/vm_sched.c"), "void\nsched(void)")
    pcm = read("sys/arch/rp2040/dev/picopcm.c")
    nap = definitions(pcm, "static void\npcm_nap(void)")
    kbd = sleep_priority(read("sys/arch/rp2040/dev/picokbd.c"), "kbdq")
    sysctl = sleep_priority(read("sys/kern/kern_sysctl.c"), "memlock")
    release = definitions(text, "void\nexec_text_release(")
    restore = definitions(text, "int\nexec_text_restore(")
    check = definitions(script, "int\nexec_script_check(struct exec_params *epp)")
    mutation = args.mutation

    if mutation == "script-locked":
        check = replace_once(check, UNLOCK, "", mutation)
    if mutation == "interpreted-ignored":
        check = replace_once(check, INTERPRETED, ")", mutation)
    if mutation in ("band-guard", "band-guard-moved"):
        sched = replace_once(sched, STAY, BAND, mutation)
    if mutation in ("band-guard-moved", "moved-priorities"):
        nap = replace_once(nap, "PRIBIO", "PRIUBA", mutation)
        kbd = sysctl = "PRIUBA"
    if mutation == "restore-keeps-error":
        restore = replace_once(
            restore, RESTORE_CLEAR, "    ILOCK(p->p_tip);\n", mutation
        )
    if mutation == "nice-weight":
        sched = replace_once(sched, NICE, "out_time >= 2 &&", mutation)
    if mutation == "floor-unweighted":
        sched = replace_once(sched, NICE, "swapped_out->p_time >= 2 &&", mutation)
    if mutation == "rank-ignores-nice":
        sched = replace_once(sched, RANK, "rptime = rp->p_time;", mutation)
    if mutation == "body-read-ignored":
        restore = replace_once(
            restore,
            BODY_READ,
            "            (void)rdwri(UIO_READ, p->p_tip, dst, len,\n"
            "                offset, IO_UNIT, &resid);\n",
            mutation,
        )
    if mutation == "nice-unsigned":
        # A header ahead of sys/ on the include path restores the plain char.
        header = args.output.with_suffix(".include") / "sys" / "proc.h"
        header.parent.mkdir(parents=True, exist_ok=True)
        header.write_text(
            replace_once(
                read("sys/sys/proc.h"),
                "signed char P_nice;",
                "char P_nice;",
                mutation,
            )
        )
    if mutation == "release-unlocked":
        release = replace_once(release, RELEASE_LOCK, "    exec_text_unhold(ip);\n", mutation)

    table = conf[conf.index("const struct execsw execsw[]") :]
    table = table[: table.index("int exec_maxhdrsz;")]
    parts = [
        "#define KBD_SLEEP_PRI (" + kbd + ")",
        "#define SYSCTL_SLEEP_PRI (" + sysctl + ")",
        macro(pcm, "PCM_CHUNK"),
        macro(pcm, "PCM_NAP_TICKS"),
        macro(pcm, "PCM_STALL_NAPS"),
        synch,
        definitions(bio, "struct buf *\nbread(", "void\nbiowait(", "int\ngeterror("),
        definitions(inode, "int\nrdwri(", "int\nrwip("),
        release,
        restore,
        sched.replace("void\nsched(void)", "void\nkernel_sched(void)"),
        check,
        table,
        definitions(
            execs,
            "static void\nexec_finish(",
            "int exec_check(",
            "int\nexec_image_access(",
            "static __attribute__((noinline)) struct inode *\nexec_lookup(",
            "void\nexecve(void)",
        ),
        nap,
        definitions(pcm, "int\npcmwrite("),
    ]
    args.output.write_text("\n\n".join(parts) + "\n")


if __name__ == "__main__":
    main()
