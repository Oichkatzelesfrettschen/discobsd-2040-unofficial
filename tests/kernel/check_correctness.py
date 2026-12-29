"""Link production paths; require behavioral regressions to reject mutations."""

import os
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TESTS = ROOT / "tests/kernel"
CC = shlex.split(os.environ.get("HOST_CC", "cc"))
GC_FLAG = "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"
# Clang links a sanitizer runtime with --export-dynamic, which makes every
# global symbol a root and defeats --gc-sections: sched() and schedcpu() then
# stay linked with their unresolved references. Turning it back off restores
# the section collection GCC applies. Mach-O lacks such an option.
NO_EXPORT_DYNAMIC = [] if sys.platform == "darwin" else ["-Wl,--no-export-dynamic"]
# The wall clock cases need the target's 32-bit long, and a signed overflow
# there wraps silently unless the sanitizer stops the program.
ILP32_FLAGS = ["-m32", "-fsanitize=signed-integer-overflow", "-fno-sanitize-recover=all"]


def run(args):
    subprocess.run(args, check=True)


def build(work, suite, changes):
    base_suite = suite.removesuffix("-ilp32")
    includes = [
        "-I" + str(work),
        "-I" + str(ROOT / "sys"),
        "-I" + str(ROOT / "sys/arch"),
        "-I" + str(TESTS),
    ]
    common = [
        "-std=gnu17",
        "-ffreestanding",
        "-fno-builtin",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-Wno-deprecated-non-prototype",
        "-Wno-asm-operand-widths",
        "-DKERNEL",
        "-Dprintf=hk_kprintf",
    ]
    if base_suite == "openat":
        common += ["-DSINGLE_UFS_ROOT", "-DNMOUNT=1", "-DLINEAR_NAME_CACHE",
                   "-DNNAMECACHE=4"]
    # The descriptor syscalls move aside from the libc names they share.
    renames = {
        "openat": ["-Dopen=kernel_open", "-Dopenat=kernel_openat",
                   "-Dopenat_beneath=kernel_openat_beneath", "-Dmkdir=kernel_mkdir",
                   "-Dmkdirat_beneath=kernel_mkdirat_beneath",
                   "-Dsetjmp=openat_setjmp", "-Diput=iput_openat"],
        "descriptor": ["-D" + name + "=owner_" + name for name in (
            "close", "dup", "dup2", "fcntl", "fstat", "flock", "ioctl", "log",
            "pselect", "select", "read", "readv", "write", "writev")],
    }.get(base_suite, [])
    objects = []
    sources = {
        "io": ["kern_time.c", "sys_inode.c", "ufs_subr.c", "ufs_syscalls2.c"],
        "credentials": ["kern_prot.c", "kern_prot2.c", "kern_proc.c"],
        "bmap": ["ufs_bmap.c"],
        "synch": ["kern_synch.c", "vm_sched.c"],
        "itimer": ["kern_clock.c", "kern_time.c", "kern_fork.c", "sys_generic.c"],
        "resource": ["kern_proc.c", "kern_resource.c"],
        "openat": ["vfs_vnops.c", "ufs_syscalls.c", "ufs_namei.c"],
        "descriptor": ["kern_descrip.c", "sys_generic.c"],
    }[base_suite]
    if suite.endswith("-ilp32"):
        common += ILP32_FLAGS
    if suite == "itimer-ilp32":
        common += ["-DHK_WALL_ILP32"]
    # A header mutation copies every sys/sys header into the private include
    # directory, which -I lists ahead of the tree's sys directory, and mutates
    # the copy. Copying them all matters because sys/vm.h names vmmeter.h in
    # quotes, which resolves beside the including header before any -I.
    headers = {name: change for name, change in changes.items() if name.endswith(".h")}
    if headers:
        (work / "sys").mkdir()
        for header in (ROOT / "sys/sys").glob("*.h"):
            text = header.read_text()
            if header.name in headers:
                old, new = headers[header.name]
                if text.count(old) != 1:
                    raise RuntimeError("mutation anchor is ambiguous: " + header.name)
                text = text.replace(old, new)
            (work / "sys" / header.name).write_text(text)
    if suite == "bmap":
        common += ["-Dfree=ufs_free"]
    for name in sources:
        source = ROOT / "sys/kern" / name
        text = source.read_text()
        if name in changes:
            old, new = changes[name]
            if text.count(old) != 1:
                raise RuntimeError("mutation anchor is ambiguous: " + name)
            text = text.replace(old, new)
            source = work / name
            source.write_text(text)
        extra = ["-ffunction-sections", "-fdata-sections"] + renames
        if name == "ufs_syscalls.c":
            extra += ["-Dmaknode=openat_syscalls_maknode"]
        elif name == "ufs_namei.c":
            # Only the namespace lock is under test; the rest moves aside from
            # the harness's stubs.
            extra += ["-DDIAGNOSTIC"] + [
                "-D" + symbol + "=namespace_" + symbol for symbol in (
                    "checkpath", "namei", "namei_at", "dirempty", "cacheinval",
                    "dirrewrite", "direnter", "dirremove")]
        if name == "kern_time.c":
            extra += ["-Dgettimeofday=gate_gettimeofday", "-Dsettimeofday=gate_settimeofday"]
            if name in changes:
                # Clang diagnoses the historical wrong-sign bound before the
                # runtime oracle can reject it. Only this mutant needs the waiver.
                extra += ["-Wno-tautological-overlap-compare"]
        elif name == "sys_inode.c":
            # Host off_t is wider than the target's unsigned-size expression.
            extra += ["-Wno-sign-compare", "-Dvhangup=gate_vhangup"]
        elif name == "ufs_syscalls2.c":
            extra += [
                "-Wno-pointer-to-int-cast",
                "-Wno-int-to-pointer-cast",
                "-Dumask=gate_umask",
                "-Dlseek=gate_lseek",
                "-Dfsync=gate_fsync",
                "-Dutimes=gate_utimes",
                "-Dstatfs=gate_statfs",
                "-Dfstatfs=gate_fstatfs",
            ]
        elif name == "ufs_subr.c":
            extra += ["-Dsync=gate_sync"]
        elif name == "kern_synch.c":
            # HASH() folds a wait channel through int, narrower than a host
            # pointer; the target's pointers are int-sized.
            extra += ["-Wno-pointer-to-int-cast"]
        elif name == "kern_fork.c":
            # newproc()'s setjmp() resumes only the child; the gate follows
            # the parent. fork() and vfork() move aside from libc's.
            extra += [
                "-include",
                str(TESTS / "itimer_setjmp.h"),
                "-Dfork=gate_fork",
                "-Dvfork=gate_vfork",
            ]
        elif name == "sys_generic.c" and base_suite == "itimer":
            # select1() is the unit under test; rwuio() is linked but never
            # called, so its setjmp() resolves to the same stub as newproc()'s.
            extra += ["-include", str(TESTS / "itimer_setjmp.h")]
        if name in ("kern_prot.c", "kern_prot2.c", "kern_proc.c", "kern_resource.c",
                    "kern_time.c", "vm_sched.c"):
            extra += ["-Wstrict-prototypes", "-Wold-style-definition"]
        obj = work / (name + ".o")
        run(CC + common + includes + extra + ["-c", str(source), "-o", str(obj)])
        objects.append(str(obj))
    harness = work / "harness.o"
    run(
        CC
        + (ILP32_FLAGS if suite.endswith("-ilp32") else [])
        + [
            "-std=gnu17",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-c",
            str(TESTS / "hostkern.c"),
            "-o",
            str(harness),
        ]
    )
    binary = work / "gate"
    test = (
        TESTS
        / {
            "io": "time_io_test.c",
            "credentials": "cred_test.c",
            "bmap": "bmap_write_test.c",
            "synch": "synch_meter_test.c",
            "itimer": "itimer_test.c",
            "resource": "resource_test.c",
            "openat": "openat_test.c",
            "descriptor": "file_owner_test.c",
        }[base_suite]
    )
    run(
        CC
        + common
        # file_owner_test.c calls the renamed handlers by their libc names;
        # openat_test.c names the kernel_ symbols itself.
        + (renames if base_suite == "descriptor" else [])
        + includes
        + [GC_FLAG]
        + (NO_EXPORT_DYNAMIC if suite.endswith("-ilp32") else [])
        + [str(test), str(TESTS / "hostkern_kern.c"), str(harness)]
        + objects
        + ["-o", str(binary)]
    )
    return subprocess.run([str(binary)], capture_output=True, text=True)


def ilp32_supported(base):
    """Whether the host compiler links and runs an ILP32_FLAGS program."""
    probe = base / "ilp32-probe.c"
    probe.write_text("int main(void) { return sizeof(long) == 4 ? 0 : 1; }\n")
    binary = base / "ilp32-probe"
    built = subprocess.run(
        CC + ILP32_FLAGS + [str(probe), "-o", str(binary)], capture_output=True
    )
    return built.returncode == 0 and subprocess.run([str(binary)]).returncode == 0


def vmrate_narrowing():
    """Every struct vmrate counter back to the u_short it was."""
    text = (ROOT / "sys/sys/vmmeter.h").read_text()
    block = text[text.index("    u_int       v_swtch;") : text.index("#define v_last")]
    return block, block.replace("    u_int       v_", "    u_short     v_")


def main():
    cases = [
        ("baseline-io", "io", {}, False),
        ("baseline-credentials", "credentials", {}, False),
        ("baseline-bmap", "bmap", {}, False),
        ("baseline-synch", "synch", {}, False),
        ("baseline-synch-ilp32", "synch-ilp32", {}, False),
        ("baseline-itimer", "itimer", {}, False),
        ("baseline-itimer-ilp32", "itimer-ilp32", {}, False),
        ("baseline-resource", "resource", {}, False),
        ("baseline-openat-ilp32", "openat-ilp32", {}, False),
        ("baseline-descriptor", "descriptor", {}, False),
        (
            "resource-drops-counter",
            "resource",
            {"kern_resource.c": ("ru->ru_msgsnd += ru2->ru_msgsnd;", "ru->ru_msgsnd += 0;")},
            True,
        ),
        (
            "resource-leaks-result",
            "resource",
            {
                "kern_resource.c": (
                    "bzero((caddr_t)rup, sizeof(*rup));",
                    "/* result left uncleared */",
                )
            },
            True,
        ),
        (
            "wall-clock-signed-increment",
            "itimer-ilp32",
            {
                "kern_clock.c": (
                    "        time.tv_sec = wall_advance(time.tv_sec, 1);",
                    "        ++time.tv_sec;",
                )
            },
            True,
        ),
        (
            "wall-interval-signed-subtraction",
            "itimer-ilp32",
            {
                "time.h": (
                    "    unsigned long to = (unsigned long)later, from = (unsigned long)earlier;",
                    "    unsigned long to = 0, from = 0;\n    return later - earlier;",
                )
            },
            True,
        ),
        (
            "wall-deadline-signed-compare",
            "itimer-ilp32",
            {
                "time.h": (
                    "    return now > due || (now == due && microseconds >= deadline->tv_usec);",
                    "    (void)now;\n"
                    "    (void)due;\n"
                    "    return seconds > deadline->tv_sec || (seconds == deadline->tv_sec\n"
                    "        && microseconds >= deadline->tv_usec);",
                )
            },
            True,
        ),
        (
            "wall-period-signed-remainder",
            "itimer-ilp32",
            {
                "time.h": (
                    "    return (unsigned long)seconds % period == 0;",
                    "    return seconds % (long)period == 0;",
                )
            },
            True,
        ),
        (
            "wall-interval-wraps-past-a-long",
            "itimer-ilp32",
            {
                "time.h": (
                    "        return to - from > limit ? (long)limit : (long)(to - from);",
                    "        return (long)(to - from);",
                )
            },
            True,
        ),
        (
            "hzto-multiplies-a-distant-past-deadline",
            "itimer-ilp32",
            {"kern_clock.c": ("    if (sec < -1)\n        ticks = 0;\n    else if", "    if")},
            True,
        ),
        (
            "adjtime-signed-clock-range",
            "itimer-ilp32",
            {
                "kern_time.c": (
                    "        if (seconds < 0 || seconds > 0xffffffffLL) {",
                    "        if (seconds < LONG_MIN || seconds > LONG_MAX) {",
                )
            },
            True,
        ),
        (
            "settimeofday-signed-boot-time",
            "itimer-ilp32",
            {
                "kern_time.c": (
                    "    boottime.tv_sec = wall_advance(boottime.tv_sec,\n"
                    "        (long)((unsigned long)tv->tv_sec - (unsigned long)time.tv_sec));",
                    "    boottime.tv_sec += tv->tv_sec - time.tv_sec;",
                )
            },
            True,
        ),
        (
            "timeval-carry-signed",
            "itimer-ilp32",
            {
                "kern_time.c": (
                    "        t1->tv_sec = wall_advance(t1->tv_sec, 1);",
                    "        t1->tv_sec++;",
                )
            },
            True,
        ),
        (
            "itimerfix-keeps-the-old-bound",
            "itimer",
            {
                "kern_time.c": (
                    "(unsigned long)tv->tv_sec > 0x7fffffffUL",
                    "(unsigned long)tv->tv_sec > 100000000UL",
                )
            },
            True,
        ),
        (
            "setitimer-refuses-instead-of-clamping",
            "itimer",
            {
                "kern_time.c": (
                    "            tv->tv_sec = tick_limit;\n            tv->tv_usec = 0;\n",
                    "            goto bad;\n",
                )
            },
            True,
        ),
        (
            "select-ends-at-the-first-timeout",
            "itimer",
            {
                "sys_generic.c": (
                    "    if (error == EWOULDBLOCK && uap->ts)\n        goto retry;\n",
                    "",
                )
            },
            True,
        ),
        (
            "pselect-leaves-the-saved-mask-flag",
            "itimer",
            {
                "sys_generic.c": (
                    "    if (uap->maskp && error != EINTR && error != ERESTART) {\n"
                    "        u.u_procp->p_sigmask = u.u_oldmask;\n"
                    "        u.u_psflags &= ~SAS_OLDMASK;\n"
                    "    }",
                    "    if (uap->maskp)\n        u.u_procp->p_sigmask = u.u_oldmask;",
                )
            },
            True,
        ),
        (
            "pselect-restores-the-mask-before-the-signal",
            "itimer",
            {
                "sys_generic.c": (
                    "    if (uap->maskp && error != EINTR && error != ERESTART) {",
                    "    if (uap->maskp) {",
                )
            },
            True,
        ),
        (
            "select-deadline-wraps-past-the-last-count",
            "itimer-ilp32",
            {
                "sys_generic.c": (
                    "        if ((unsigned long)atv.tv_sec < (unsigned long)time.tv_sec) {",
                    "        if (0) {",
                )
            },
            True,
        ),
        (
            "wakeup-walks-queue-after-panic",
            "synch",
            {"kern_synch.c": ("    if (panicstr)\n        return;\n", "")},
            True,
        ),
        (
            "timeout-callback-omits-expiry",
            "synch",
            {"kern_synch.c": ("        p->p_flag |= P_TIMEOUT;", "        p->p_flag |= 0;")},
            True,
        ),
        (
            "discard-direct-init-error",
            "bmap",
            {
                "ufs_bmap.c": (
                    "error = bwrite(bp);\n                if (error)",
                    "error = bwrite(bp);\n                if (0)",
                )
            },
            True,
        ),
        (
            "discard-root-init-error",
            "bmap",
            {
                "ufs_bmap.c": (
                    "error = bwrite(bp);\n            if (error)",
                    "error = bwrite(bp);\n            if (0)",
                )
            },
            True,
        ),
        (
            "discard-child-init-error",
            "bmap",
            {"ufs_bmap.c": ("error = bwrite(nbp);", "error = bwrite(nbp); error = 0;")},
            True,
        ),
        ("leak-failed-allocation", "bmap", {"ufs_bmap.c": ("free(ip, nb);", "(void)ip;")}, True),
        # ranges() in bmap_write_test.c fails first, at its i-list indirect block.
        (
            "block-pointer-unchecked",
            "bmap",
            {
                "fsgeom.h": (
                    "#define FS_BADADDR(fs, bn)      ((u_long)(bn) < (fs)->fs_isize || \\\n"
                    "        (u_long)(bn) >= (fs)->fs_fsize)",
                    "#define FS_BADADDR(fs, bn)      (0 & (int)(bn))",
                )
            },
            True,
        ),
        (
            "clock-positive-lower-bound",
            "io",
            {"kern_time.c": ("adjust >= -0x8000;", "adjust >= 0x8000;")},
            True,
        ),
        (
            "skip-interval-timer-validation",
            "io",
            {
                "kern_time.c": (
                    "        if (itimerfix(tv))\n            goto bad;",
                    "        if (0)\n            goto bad;",
                )
            },
            True,
        ),
        (
            "continue-after-old-timer-copyout-failure",
            "io",
            {
                "kern_time.c": (
                    "        getitimer();\n        if (u.u_error)\n            return;",
                    "        getitimer();",
                )
            },
            True,
        ),
        (
            "replace-new-timer-pointer-after-old-timer-copyout",
            "io",
            {
                "kern_time.c": (
                    "    u.u_error = copyin((caddr_t)aitvp, (caddr_t)&aitv,",
                    "    u.u_error = copyin((caddr_t)uap->itv, (caddr_t)&aitv,",
                )
            },
            True,
        ),
        (
            "discard-io-sync",
            "io",
            {
                "sys_inode.c": (
                    "    if (type == IFCHR) {",
                    "    if (type == IFREG) ioflag &= ~IO_SYNC;\n    if (type == IFCHR) {",
                )
            },
            True,
        ),
        (
            "discard-write-error",
            "io",
            {"sys_inode.c": ("error = bwrite(bp);", "bwrite(bp);")},
            True,
        ),
        ("omit-metadata-sync", "io", {"sys_inode.c": ("error = syncip(ip);", "error = 0;")}, True),
        (
            "skip-clean-superblock-mount",
            "io",
            {
                "ufs_subr.c": (
                    "if (fs->fs_ilock || fs->fs_flock)",
                    "if (fs->fs_fmod == 0 || fs->fs_ilock || fs->fs_flock)",
                )
            },
            True,
        ),
        (
            "sync-locked-superblock-lists",
            "io",
            {
                "ufs_subr.c": (
                    "if (fs->fs_ilock || fs->fs_flock)",
                    "if (fs->fs_ilock && fs->fs_flock)",
                )
            },
            True,
        ),
        (
            "block-sync-uses-containing-device",
            "io",
            {
                "ufs_subr.c": (
                    "error = bdevsync(ip->i_rdev);",
                    "error = bdevsync(INODE_DEVICE(ip));",
                )
            },
            True,
        ),
        (
            "release-drops-retry-state",
            "io",
            {"inode.h": ("(ip)->i_flag |= IMOD; \\", "(void)0; \\")},
            True,
        ),
        (
            "narrow-process-group",
            "credentials",
            {"kern_prot.c": ("if (!PGRP_VALID(arguments->pgrp))", "if (0)")},
            True,
        ),
        (
            "getpgrp-returns-process-id",
            "credentials",
            {
                "kern_prot.c": (
                    "u.u_rval = u.u_procp->p_pgrp;",
                    "u.u_rval = u.u_procp->p_pid;",
                )
            },
            True,
        ),
        (
            "accept-group-sentinel",
            "credentials",
            {"kern_prot.c": ("if (groups[group_index] == NOGROUP)", "if (0)")},
            True,
        ),
        (
            "privilege-admits-nonroot",
            "credentials",
            {"kern_prot2.c": ("if (u.u_uid == 0)", "if (1)")},
            True,
        ),
        (
            "setuid-bypasses-admission",
            "credentials",
            {
                "kern_prot2.c": (
                    "if (requested_uid != u.u_ruid && !suser())",
                    "if (0)",
                )
            },
            True,
        ),
        (
            "seteuid-bypasses-admission",
            "credentials",
            {
                "kern_prot2.c": (
                    "if (requested_euid != u.u_ruid && "
                    "requested_euid != u.u_svuid &&\n        !suser())",
                    "if (0)",
                )
            },
            True,
        ),
        (
            "setgid-bypasses-admission",
            "credentials",
            {
                "kern_prot2.c": (
                    "if (requested_gid != u.u_rgid && !suser())",
                    "if (0)",
                )
            },
            True,
        ),
        (
            "setegid-bypasses-admission",
            "credentials",
            {
                "kern_prot2.c": (
                    "if (requested_egid != u.u_rgid && "
                    "requested_egid != u.u_svgid &&\n        !suser())",
                    "if (0)",
                )
            },
            True,
        ),
        (
            "setgroups-bypasses-admission",
            "credentials",
            {"kern_prot.c": ("if (!suser())", "if (0)")},
            True,
        ),
        (
            "setuid-retains-saved-id",
            "credentials",
            {
                "kern_prot2.c": (
                    "u.u_svuid = requested_uid;",
                    "(void)requested_uid;",
                )
            },
            True,
        ),
        (
            "seteuid-leaves-process-id-stale",
            "credentials",
            {
                "kern_prot2.c": (
                    "u.u_procp->p_uid = requested_euid;",
                    "(void)requested_euid;",
                )
            },
            True,
        ),
        (
            "setgid-retains-saved-id",
            "credentials",
            {
                "kern_prot2.c": (
                    "u.u_svgid = requested_gid;",
                    "(void)requested_gid;",
                )
            },
            True,
        ),
        (
            "setegid-changes-real-id",
            "credentials",
            {
                "kern_prot2.c": (
                    "u.u_groups[0] = requested_egid;",
                    "u.u_groups[0] = requested_egid;\n    u.u_rgid = requested_egid;",
                )
            },
            True,
        ),
        (
            "setgroups-publishes-before-validation",
            "credentials",
            {
                "kern_prot.c": (
                    "gid_t groups[NGROUPS];",
                    "gid_t *groups = u.u_groups;",
                )
            },
            True,
        ),
        (
            "setgroups-retains-old-tail",
            "credentials",
            {
                "kern_prot.c": (
                    "*group_pointer = NOGROUP;",
                    "(void)group_pointer;",
                )
            },
            True,
        ),
        (
            "adjtime-carry-boundary",
            "io",
            {"kern_time.c": ("} else if (ticks >= hz) {", "} else if (ticks > hz) {")},
            True,
        ),
        (
            "adjtime-slew-bound-narrow",
            "io",
            {"kern_time.c": ("seconds <= 0x8001;", "seconds <= 0x100;")},
            True,
        ),
        (
            "adjtime-microsecond-carry-dropped",
            "io",
            {
                "kern_time.c": (
                    "seconds = (int64_t)atv.tv_sec + whole;",
                    "seconds = (int64_t)atv.tv_sec + (whole & 0);",
                )
            },
            True,
        ),
        (
            "unbounded-sleep-timeout",
            "synch",
            {"kern_synch.c": ("if (timo > INT_MAX)", "if (0)")},
            True,
        ),
        (
            "real-due-test-non-strict",
            "itimer",
            {
                "kern_clock.c": (
                    "itimer_clock.ticks > itimer_clock.deadline_ticks))",
                    "itimer_clock.ticks >= itimer_clock.deadline_ticks))",
                )
            },
            True,
        ),
        (
            "real-timer-due-non-strict",
            "itimer",
            {
                "kern_clock.c": (
                    "(p)->p_realtick < itimer_clock.ticks))",
                    "(p)->p_realtick <= itimer_clock.ticks))",
                )
            },
            True,
        ),
        (
            "real-timer-adds-extra-tick",
            "itimer",
            {
                "kern_time.c": (
                    "            vticks += itimer_clock.ticks;",
                    "            vticks += itimer_clock.ticks + 1;",
                )
            },
            True,
        ),
        (
            "real-timer-rounds-up-to-second",
            "itimer",
            {
                "kern_time.c": (
                    "    int t = (tv->tv_usec + usechz - 1) / usechz;",
                    "    int t = tv->tv_usec ? hz : 0;",
                )
            },
            True,
        ),
        (
            "real-timer-skips-earliest-lowering",
            "itimer",
            {
                "kern_time.c": (
                    "            if (vsec < itimer_deadline_seconds ||\n"
                    "                (vsec == itimer_deadline_seconds && "
                    "vticks < itimer_clock.deadline_ticks)) {",
                    "            if (0) {",
                )
            },
            True,
        ),
        (
            "virtual-timer-rounds-up-to-second",
            "itimer",
            {
                "kern_time.c": (
                    "        t->it_value = vsec * hz + vticks;",
                    "        t->it_value = vsec * hz + (vticks ? hz : 0);",
                )
            },
            True,
        ),
        (
            "real-readback-drops-ticks",
            "itimer",
            {
                "kern_time.c": (
                    "        aitv.it_value.tv_usec = ticks * usechz;",
                    "        aitv.it_value.tv_usec = 0;",
                )
            },
            True,
        ),
        (
            "real-readback-due-reads-zero",
            "itimer",
            {"kern_time.c": ("                ticks = 1;\n", "                ticks = 0;\n")},
            True,
        ),
        (
            "periodic-rearms-from-now",
            "itimer",
            {
                "kern_clock.c": (
                    "            p->p_realtimer.it_value += p->p_realtimer.it_interval;\n"
                    "            p->p_realtick += p->p_realitick;",
                    "            p->p_realtimer.it_value = itimer_clock.seconds +\n"
                    "                p->p_realtimer.it_interval;\n"
                    "            p->p_realtick = itimer_clock.ticks + p->p_realitick;",
                )
            },
            True,
        ),
        (
            "hardclock-never-wakes-expiry-scan",
            "itimer",
            {"kern_clock.c": ("    if (REALDUE())\n        needsoft = 1;\n", "")},
            True,
        ),
        (
            "expiry-scan-forgets-later-timers",
            "itimer",
            {
                "kern_clock.c": (
                    "    itimer_deadline_seconds = minsec;\n",
                    "    itimer_deadline_seconds = LONG_MAX;\n",
                )
            },
            True,
        ),
        (
            "monotonic-tick-does-not-carry",
            "itimer",
            {
                "kern_clock.c": (
                    "        itimer_clock.ticks = 0;\n        ++itimer_clock.seconds;\n",
                    "        itimer_clock.ticks = 0;\n",
                )
            },
            True,
        ),
        (
            "advance-does-not-carry-seconds",
            "itimer",
            {"kern_clock.c": ("    itimer_clock.seconds += n / hz;\n", "")},
            True,
        ),
        (
            "fork-keeps-timer-interval",
            "itimer",
            {"kern_fork.c": ("    child->p_realtimer.it_interval = 0;\n", "")},
            True,
        ),
        (
            "fork-keeps-deadline-tick",
            "itimer",
            {"kern_fork.c": ("    child->p_realtick = 0;\n", "")},
            True,
        ),
        (
            "fork-keeps-interval-tick",
            "itimer",
            {"kern_fork.c": ("    child->p_realitick = 0;\n", "")},
            True,
        ),
        (
            "fork-keeps-timer-deadline",
            "itimer",
            {"kern_fork.c": ("    child->p_realtimer.it_value = 0;\n", "")},
            True,
        ),
        (
            "narrow-vm-counters",
            "synch",
            {
                "vmmeter.h": vmrate_narrowing(),
                "vm_sched.c": ("typedef u_int vm_event_count_t;",
                               "typedef u_short vm_event_count_t;"),
            },
            True,
        ),
        (
            "skip-vm-meter-field",
            "synch",
            {
                "vm_sched.c": ("        meter_event(events, average, total_events);",
                               "        if (slot != 7)\n"
                               "            meter_event(events, average, total_events);"),
            },
            True,
        ),
        (
            "open-drops-close-on-exec",
            "openat-ilp32",
            {"ufs_syscalls.c": ("        u.u_pofile[indx] |= UF_EXCLOSE;\n",
                                "        u.u_pofile[indx] |= 0;\n")},
            True,
        ),
        (
            "open-always-closes-on-exec",
            "openat-ilp32",
            {"ufs_syscalls.c": ("    if (error == 0 && (mode & O_CLOEXEC))\n",
                                "    if (error == 0)\n")},
            True,
        ),
        (
            "open-keeps-close-on-exec-in-f-flag",
            "openat-ilp32",
            {"ufs_syscalls.c": ("    fp->f_flag = flags & FMASK;\n",
                                "    fp->f_flag = flags & (FMASK | O_CLOEXEC);\n")},
            True,
        ),
        (
            "open-identity-refuses-close-on-exec",
            "openat-ilp32",
            {"ufs_syscalls.c": ("~(O_IDENTITY | O_NOFOLLOW | O_CLOEXEC)",
                                "~(O_IDENTITY | O_NOFOLLOW)")},
            True,
        ),
        (
            "open-reports-failed-duplication-as-success",
            "openat-ilp32",
            {"ufs_syscalls.c": ("flags,error)) == 0) {", "flags,error) == 0)) {\n"
                                "            error = 0;")},
            True,
        ),
        (
            "dupfd-cloexec-drops-flag",
            "descriptor",
            {"kern_descrip.c": ("== F_DUPFD_CLOEXEC ? UF_EXCLOSE : 0",
                                "== F_DUPFD_CLOEXEC ? 0 : 0")},
            True,
        ),
        (
            "dupfd-cloexec-marks-the-original",
            "descriptor",
            {"kern_descrip.c": ("        dupit(i, fp, (*pop &~ UF_EXCLOSE) |\n",
                                "        if (uap->cmd == F_DUPFD_CLOEXEC)\n"
                                "            *pop |= UF_EXCLOSE;\n"
                                "        dupit(i, fp, (*pop &~ UF_EXCLOSE) |\n")},
            True,
        ),
    ]
    with tempfile.TemporaryDirectory(prefix="gizmobsd-correctness-") as tmp:
        base = Path(tmp)
        ilp32 = ilp32_supported(base)
        for label, suite, changes, negative in cases:
            if suite.endswith("-ilp32") and not ilp32:
                print(label + ": skipped, the host compiler has no 32-bit sanitizer runtime")
                continue
            work = base / label
            (work / "machine").mkdir(parents=True)
            for header in (ROOT / "sys/arch/rp2040/include").glob("*.h"):
                text = "#include <rp2040/include/" + header.name + ">\n"
                if header.name == "intr.h":
                    text += '#include "' + str(TESTS / "hostintr.h") + '"\n'
                (work / "machine" / header.name).write_text(text)
            result = build(work, suite, changes)
            expected = 1 if negative else 0
            if result.returncode != expected:
                raise RuntimeError(label + ": unexpected result\n" + result.stdout + result.stderr)
            assertion = {"narrow-vm-counters": "sum.v_swtch ==",
                         "skip-vm-meter-field": "sum.v_kbout ==",
                         "block-pointer-unchecked": "result == -1 && u.u_error == EIO"}.get(label)
            output = result.stdout + result.stderr
            if label == "block-pointer-unchecked":
                # The first failed check is the one refused() makes in ranges().
                output = output.partition("\n")[0]
            if assertion and assertion not in output:
                raise RuntimeError(label + ": missing expected assertion\n"
                                   + result.stdout + result.stderr)
            # These mutants name the check that fails before any other.
            first = {
                "open-drops-close-on-exec": "u.u_pofile[3] == UF_EXCLOSE",
                "open-always-closes-on-exec": "u.u_pofile[3] == 0",
                "open-keeps-close-on-exec-in-f-flag":
                    "allocated_file.f_flag == FREAD",
                "open-identity-refuses-close-on-exec": "u.u_error != EINVAL",
                "open-reports-failed-duplication-as-success":
                    "u.u_error == refusals[index]",
                "dupfd-cloexec-drops-flag": "u.u_pofile[copy] == UF_EXCLOSE",
                "dupfd-cloexec-marks-the-original": "u.u_pofile[FD] == 0",
            }.get(label)
            failures = [line for line in result.stderr.splitlines()
                        if line.startswith("FAIL ")]
            if first and (not failures or first not in failures[0]):
                raise RuntimeError(label + ": unexpected first failure\n"
                                   + result.stdout + result.stderr)
            print(
                label
                + ": "
                + ("calibrated rejection" if negative else (result.stdout + result.stderr).strip())
            )


if __name__ == "__main__":
    main()
