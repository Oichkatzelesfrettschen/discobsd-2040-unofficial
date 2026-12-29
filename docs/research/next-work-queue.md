# Work queue: robustness, POSIX backports and structure

This document orders the agent-doable work on the RP2040 port, lists the
items that wait on a board or on an owner ruling, and records the donor trees
the queue draws from. It reads main at dacfcd157 plus the integration that
carries this file. Row states live in the handoff ledger; this document owns
the ordering and the basis of each item.

## Evidence classes used here

"Measured" names a figure a build or a gate produced. "Estimate" names an
instruction count or a survey figure that a build has yet to confirm. Every
kernel item is costed in text and in RAM, because both budgets are tight
(decision D21). The tightest measured budgets depend on the compiler. Under
arm-none-eabi-gcc 16.2.0, the build host's compiler, PICOCALC_SD_DIAG has
3,376 bytes of flash headroom and PICO has 31,928 (measured on the
ufs-badaddr-range build). Under arm-none-eabi-gcc 13.2.1, the compiler of the
hosted runs, PICOCALC_SD_DIAG has 1,272 bytes against a margin of 1,024, and
its text ends 12 bytes below the next 256-byte step of the `.board`
alignment in sys/arch/rp2040/conf/kern.ldscript (measured at 432495777 in an
Ubuntu 24.04 container; main before that merge ended 216 bytes below the
step). One more step leaves 1,016 bytes and fails
tools/check_kernel_headroom.py. The byte costs in the tables below are gcc
16.2.0 figures unless a row names the other compiler. PICOCALC_SD_DIAG has
6,432 bytes of kernel RAM free
(docs/research/rp2040-memory-ledger/kernel-memory-ledger.tsv).

## Landed with this document

| Item | Mechanism | Measured cost |
| --- | --- | --- |
| ar extract test | usr.bin/as/tests/archive-extract-all.sh extracts into an empty directory, matching the refusal in open_member(); ar.1 states the refusal | 0 |
| hilite-pty window size | the test child sizes its terminal before exec; a 0.3 s parent delay reproduced the hosted failure text | 0 |
| termios mutants | tests/libc_termios/mutants.tsv uses POSIX sed forms; 94 outputs byte-identical under GNU, --posix and busybox sed | 0 |
| FS_BADADDR | a native block pointer outside [fs_isize, fs_fsize) is refused by bmap(), the link walk of namei and truncation; the read-ahead pointer stays unchecked, since filtering it costs 24 bytes more on PICOCALC_SD_DIAG | PICO text +112, PICOCALC_SD_DIAG +96, RAM 0 |
| O_CLOEXEC, F_DUPFD_CLOEXEC | copen() sets UF_EXCLOSE, also beside O_IDENTITY; fcntl duplicates with it; a failed /dev/fd duplication now returns its error | PICO text +32, PICOCALC_SD_DIAG +84, RAM 0 |
| dirent.h | include/dirent.h over sys/dir.h | programs unchanged (ls, cat, msdosfs byte-identical) |
| chown owner:group; rm and mv "--"; mkdir -m with an octal mode | operand and option forms of POSIX.1; chown refuses an empty owner or group with either separator | box packed size 26,689 to 26,688 bytes before mkdir -m; the mkdir a.out is unmeasured on the target |
| stdio unlocked names, fseeko, ftello | macros plus one libc member each | cat and echo byte-identical; libc.a +9 members |

## Queue

The order is: the nightly, kernel robustness without a board, backports by
value per byte, then structure.

| Id | Item and site | Cost | Gate | Falsifier |
| --- | --- | --- | --- | --- |
| Q01 | Dispatch the full tiers on main and repair what fails after the cross tier; seven scheduled runs stopped there, so the later steps lack evidence at this revision | 0 | the firmware workflow, manual dispatch | a later step fails for a cause on main |
| Q02 | Callout exhaustion: timeout() panics K09 when callfree is empty; NCALL is 16 + 2*MAXUSERS = 18 while PICOCALC_SD admits 32 processes (sys/kern/kern_clock.c, machparam.h). Reproduce under Renode first | NCALL = 16 + NPROC costs +480 B RAM at 32 processes; a per-process deadline costs about +128 B RAM and 40 to 80 B text (estimates) | check-kernel-headroom, a new Renode case | 17 concurrent timed sleeps run without a panic today |
| Q03 | Root reserve in falloc(): any uid takes the last of 18 file slots (sys/kern/kern_descrip.c); kern_fork.c keeps the last process slot for root | +20 to +40 B text (estimate) | check-renode-capacity | root also receives ENFILE after the change |
| Q04 | Kernel stack depth: execv 2,192, execve 2,184 and smount 2,080 bytes exceed the 2,048-byte stack on PICO (docs/research/kernel-size-flags). Cost each frame cut before choosing | unknown until costed | stack-chain.sh, check-kernel | the bound with interrupt levels stays above the stack |
| Q05 | Panic when the stack watermark saturates: capacity_stack_sample() only latches a flag (sys/kern/subr_capacity.c) | +8 to +12 B text (estimate) | check-kernel, check-panic-codes | a normal workload panics |
| Q06 | Bound the seven clock polls in rp_unreset() and SystemClock_Config() (machdep.c); the failure path needs a design, since the console does not exist yet at that point | +60 to +120 B text (estimate) | check-renode, a host stub | a normal boot reaches the bound |
| Q07 | Refuse a different SD card at reopen by CID (sdspi.c, sd.c) | +100 to +150 B text, +16 B RAM (filesystem-storage-overhaul.md) | check-picocalc-host | the same card is refused after reinsertion |
| Q08 | Audit interruptible sleeps taken with an inode locked (device open and close); issue #925 withdrew its two swapped-out-holder cases as unreachable, and this audit is what remains | 0 until a defect is found | check-kernel | every such sleep releases the lock first |
| Q09 | find: a host build shows that a start of "/" or a path with a trailing slash fails with "bad status" and exit 0, and that an unreadable directory is skipped without a diagnostic. The gate covers only the bigram and code tables, and the K&R source needs a shim to link on the host, so the first step is that host build | user text small, unmeasured | check-find-contracts | the target binary behaves otherwise than the host build |
| Q10 | W* macros of sys/wait.h accept an rvalue | 0 | check-public-header-inclusion | an object size changes |
| Q11 | Monotonic time: sc_msec() returns 0 (rp2040/sysctl.c); add clock_gettime and nanosleep in libc | +30 to +50 B kernel text; 250 to 350 B per program that links them (estimates) | check-libc-sleep, a Renode probe | two reads across sleep 1 differ by other than about 1,000 |
| Q12 | gmtime_r, localtime_r, asctime_r, ctime_r over __discobsd_offtime() | 20 to 60 B per linked function (estimate) | check-libc-ctime, check-libc-calendar64 | static and _r forms disagree |
| Q13 | mkdir: measure the target a.out and box size of the landed octal -m; the symbolic form stays out at +1,328 B (survey) | box about +100 B (survey) | check-packed-margin | the packed margin is exceeded |
| Q14 | poll() over pselect in libc | 356 B per linked program (measured on a sketch) | check-libc-contracts | a program that omits poll grows |
| Q15 | strsignal, mkdtemp, dprintf, vdprintf, asprintf, vasprintf | 136 B for the printf three (measured on a sketch) | check-libc-contracts | an unused member links |
| Q16 | date without the kernel timezone (decision D104) | negative user text (unmeasured) | the date contract gate | output differs for a set TZ |
| Q17 | Prove core 0 flash-off code stays out of flash: an image walker modeled on tools/verify_rp2040_core1_image.py (issue #765) | 0 | a target beside check-core1-image | a link with a division added passes |
| Q18 | i86 paced-tick defects, one failing test each (issue #968; about six remain after #973) | user text small | check-i86-host | a listed defect lacks a failing test |
| Q19 | Cut the i86 mutant stage cost; the Linux host tier limit was raised to 5,400 s as a calibration (#957) | 0 | check-i86-host, check-host-split | a mutant rejection is lost |
| Q20 | A single-line search of 1,114 source files for an assignment of a comparison result found the copen() defect, fixed with this integration, and one dead store in usr.bin/zmodem/sz.c inherited from 2.11BSD; conditions that span lines remain unsearched. sz.c also reports "No ACK on EOT" when the ACK arrives on the last permitted attempt | 0 | a contract test for sz | the multi-line search finds a further defect |
| Q21 | WFI with PRIMASK set in idle(), then open the mask (the Zephyr cortex_m idle pattern) | about 0 B (reorder within a 52 B symbol) | check-renode | a wakeup is lost under Renode |
| Q22 | Pend PendSV when a device interrupt makes a process runnable | +16 to +28 B text (estimate) | check-renode-preempt | latency is unchanged |
| Q23 | Accounting headers with utime32_t (ledger rows P-L083, F07): rewrite on main; the parked branch reverts the 32-bit record decision | 0 kernel | the libc accounting gates | a record changes width |
| Q24 | Board libc members for the new stdio names (distrib/rp2040/boardlibc-members) once the image cost is measured | root image bytes, unmeasured | flash image build | the inode floor of issue #764 is crossed |

## Items that need a board

| Item | What the board decides | Record |
| --- | --- | --- |
| Card image, card write, final PicoCalc run | first silicon evidence for the #967 drivers | ledger R03 to R05 |
| Split the two-sector erase in flash_erase() | masked time against the 50 ms USB status stage | F04, P-L106 |
| Read-only user text through spare MPU regions | a fault on a store into text, registers read back | P-L002 |
| Hang recovery by watchdog on PicoCalc kernels | zero false resets across erase, fsck and dump | unrecorded before this document |
| PSRAM pool bypass | swap latency with and without the pool | P-L003 |
| Diagnostic captures | longest print, message buffer, PSRAM counters, fault record | P-L013 to P-L016 |
| Reset and power matrix; torn checkpoint | forced-reset cells | issue #573, P-L097, P-L100 |
| Silent console after fsck; SD characterization; compressed swap | one capture each | issues #569, #572, #8 |

## Owner rulings the queue waits on

1. Plain "ar x" keeps refusing an existing file (the state after #986), or
   replaces it through the checked path that -u uses.
2. A macOS job that never received a runner counts as a failed nightly, or is
   reported apart; four of eight scheduled runs lost that job this way.
3. The reviewer before a merge: decision D227 asks for adversarial skill
   reviews without Codex, and 11 later pull requests merged with a Codex
   receipt.
4. The callout design of Q02: a larger table or a per-process deadline.
5. A panic on the render stack defers to the u area or switches stacks
   (issue #840).
6. machdep.diag_stats and machdep.diag_msgbuf require root (P-L012).
7. getlogin() reads utmp at zero kernel cost or a u-area field of 16 bytes
   per process.
8. setsid() without sessions; POSIX regex.h at about 13.6 KB per linked
   program; system calls dispatched in SVCall; a console BREAK that prints
   the process table.
9. The swap-wear policy (issue #570) and the flash swap size (P-L093).
10. The slot-table form of the shared libc (R17).
11. The handoff ledger stays a local untracked file or becomes a tracked
    pool with a resolved file, in the form the gororoba workspace uses.
12. The headroom gate and its compiler: the per-push step passed at
   8e6d5e20c while PICOCALC_SD_DIAG stood at 1,016 bytes under gcc 13.2.1,
   and the SD system step of the full run refused it two hours in (run
   52494577420). The choices: recover text in the diagnostic kernel, set its
   margin apart from the shipped kernels, or add PICOCALC_SD_DIAG to the
   per-push headroom step.
13. The release-signatures job (Ed25519 and ML-DSA-65) of the hosted workflow
   stays, or leaves with its policy proofs, given the owner's statement that
   cryptography is an antipattern for this system.

## Donor trees

| Tree | State on the build host | Mechanisms taken or queued |
| --- | --- | --- |
| 2.11BSD at patch 500 | present | chown owner:group, rm and mv getopt, mkdir -m, the clean flag, date without the kernel timezone |
| MINIX 3 | present | block-pointer range check (rd_indir), last-few slot reserve (LAST_FEW), heartbeat recovery, process dump |
| FUZIX | present | per-process timeout in place of a callout table, SD sector retry |
| NuttX | present | F_DUPFD_CLOEXEC, pipe2 and dup3, MPU subregion masking, the stdio and time _r forms |
| Zephyr | present | stack sentinel check, WFI under PRIMASK, PendSV pend on exception exit |
| seL4 | present | preemption points inside long operations |
| L4Re core, OSF Mach | present | read; zero mechanisms adopted |
| L4Ka::Pistachio | absent from the build host | unread |

A microkernel structure does not fit the budget: the port keeps one kernel
image and adopts single mechanisms whose cost is measured in bytes.

## Questions the record leaves unasked

1. The POSIX ledger lags the library: 359 names that
   docs/research/dpucp-2024-requirements.tsv marks unreviewed are already
   symbols of an older lib/libc.a. A fresh nm against the ledger gives the
   true gap.
2. Programs that spill a few bytes into their last packed block free a root
   block cheaply; packed_bytes in dpucp-2024-multicall-sizes.tsv lists them.
3. On PICO, 39 of 108 system call handlers exceed 1,276 bytes, the stack
   less the 772 bytes of clock, NMI and tty levels
   (kernel-size-flags/stack-4eb0f4eb3/syscalls.tsv). The count that falls
   under the bound when flash writes leave the caller's stack decides Q04.
4. PICOCALC_SD_DIAG flash headroom reads 7,992, then 4,144, then 3,376
   bytes across three gcc 16.2.0 records, and 1,272 under gcc 13.2.1. measure_kernel_memory.py at each merge
   between names the merges that spent it.
5. tools/analysis/branch_relaxation_fixed_point.py totals the text that long
   conditional branches waste; the total has yet to be taken on a current
   image.
6. The hilite-pty terminal model raises IndexError on a width mismatch and
   hides its failure list, and the mutant runner counts any exit of 1 as a
   rejection; the mutants that pass only through that crash are uncounted.
