# Tests and gates

`check-public-time-types` belongs to `check-cross`. It checks 816 valid
standalone/repeated/order compiler cases across four feature selectors, both
cross time views, and GNU17, GNU strict C17, and Clang strict C17. Twenty-four
compiled objects retain the expected select/time linker names, six kernel
cases preserve narrow records under either requested time selector, and 33
negative compiler cases reject missing type owners, public-header namespace
expansion, changed field widths/signedness, a removed structure guard, and
invalid syntax. All 24 orders of time.h, sys/time.h, sys/select.h, and signal.h
receive witnesses; sys/types.h also receives standalone/repeated witnesses.
272 cross-preprocessed Smaller C inputs compile and assemble with the actual
32-bit native time policy under both requested selectors. Invalid syntax and
an incorrect width must reject. Four compiler-diagnostic controls, four native
syntax controls, and six native-width diagnostic controls reject unrelated
failures, signal exits, false success, and missing or extra diagnostics.
The driver requires explicit `PYTHON`, ARM GCC/binutils, Clang, and a host C
compiler. It writes source, tool, case, and object identities to
`.build-logs/public-time-types.json`. Replay through the named Make target or
its driver's `--root`, `--host-cc`, and `--output` options. Firmware CI owns
the gate through check-cross. Compiler/object acceptance remains separate from
the time64 wrapper execution gate, native runtime, kernel time semantics,
Renode, and physical hardware. Narrow timeval seconds retain signed long;
that legacy layout stays outside the POSIX time_t member claim.

`check-fd-set-cross` belongs to `check-cross`. It checks `FD_ZERO` use through
standalone, repeated, and reordered `<sys/select.h>` inclusion with types,
time, signal, and string headers. GNU17, GNU strict C17, and Clang strict C17
cover four feature selectors and both time widths, with exact target set size,
alignment, and default capacity. Invalid syntax and incorrect layout controls
must reject. Eighty cross-preprocessed Smaller C inputs compile and assemble;
an invalid native input must reject. `check-fd-set-host` belongs to `check-host`,
and `check-fd-set-qemu` belongs to `check-qemu`. Each executes the real macro
header and extracted getty autobaud function with typed I/O replacements.
Set guards and idempotent operations cover descriptors admitted by `OPEN_MAX`;
2,304 caller cases cover readiness/read results and every input byte. Compiler
pattern initialization exposes omitted caller initialization. Removing the
clear, changing a baud mapping, omitting a flush, and replacing `FD_ZERO` with
a no-op each produce their required failure exit. The driver requires explicit
`PYTHON`, ARM GCC, a host C compiler, Clang for cross checks, and `qemu-arm`
for ARM execution. Receipts under `.build-logs/fd-set-{cross,host,qemu}.json`
record source/tool identities. Replay through the three named Make targets;
firmware CI owns them through their tiers. Native preprocessing, native runtime,
kernel readiness semantics, Renode, and physical hardware remain separate.

The root Makefile groups default tests into tiers by what the host needs.
`bmake MACHINE=rp2040 check` invokes the maintained tiers; a host without one tool runs
the tiers it has and names the one it skips. The cross, qemu, and board-build
tiers run after `bmake MACHINE=rp2040 build`, which leaves
the kernels and distribution tree the gates read. `check-cross` builds the
reduced board libc when its source closure is newer than the archive.

`check-signal-sets` belongs to `check-host`. It runs 31,981 scalar-provider
checks under strict C17 and UBSan, including a finite mask/signal domain,
singleton/full sets, errno preservation, invalid-number admission, and unchanged
sets on failure. Seven warning-clean mutations must reach named rejection
cases. Every invocation retains generated controls and their build/run logs.
`check-signal-sets-cross` belongs to `check-cross`: it compiles the real public
header and provider under strict C17 for Cortex-M0+, rejects an incompatible
membership prototype, and compiles/assembles the expanded header fixture with
Smaller C. A malformed native input must fail with its syntax diagnostic.
`check-signal-sets-qemu` belongs to `check-qemu` and executes the real-header
fixture under Cortex-M0 with newlib/Linux syscall support. It checks function
addresses, const membership, single evaluation, invalid errors, and adjacent
storage preservation. The same QEMU gate executes the Smaller C-generated
caller and observes six instrumented abort/system scenarios: abort fallback,
parent completion, fork failure, child exec failure, wait failure, and null
command. Wrong abort/child masks and omitted mask restoration must each return
the named failure status. These caller fixtures replace process and signal
services with observers; they establish masks and call ordering, not kernel
signal delivery. Missing required tools fail the selected gate. These
gates establish their named host/compiler/emulator evidence; native on-device
preprocessing, GizmoBSD kernel execution, runtime peaks, and physical-board
behavior remain separate.

`check-native-nm` belongs to `check-host`, owned by the Linux
host-tier job in `.github/workflows/firmware.yml`. It exercises the host build
of the native reader with 172 archive/object cases and eleven option cases, including exact member
prefixes, numeric-field grammar, section boundaries, short headers, and
zero-filled symbol tails. Nonzero text, data, and relocation extents check
all three accepted object magics against their symbol offsets. A GNU17 UBSan build repeats those cases and adds
four allocation ownership controls and 32 stream controls. The stream controls
inject failure at each of 31 executed seek, position, read, close, and flush
operations after a successful control; each failure requires a diagnostic,
nonzero reader status, and zero outstanding allocations.
Seven warning-clean compiled mutations
must fail their named fixtures. The gate requires a host C compiler with
UBSan and the caller-selected `PYTHON`. Retained control sources, compiler
logs, execution logs, and source hashes live under `.build-logs` in uniquely
named invocation directories. The gate establishes host reader behavior;
ARM execution and resource qualification remain separate checks.

`check-native-nm-qemu` belongs to `check-qemu` and executes all 183 reader
cases as Thumb-1 code using the Cortex-M0 model. The fixture links newlib
and the shared Linux syscall support with an actual seek syscall for regular
inputs. It requires `arm-none-eabi-gcc`, newlib, and `qemu-arm`; missing QEMU
fails the requested gate. This establishes ARM reader execution with newlib,
separately from GizmoBSD stdio, kernel execution, or physical-board behavior.

A tier that compiles creates `include/machine` first. `share/mk/sys.mk`
compiles with `-nostdinc -I${TOPSRC}/include`, and `sys/sys/param.h` and
`sys/sys/types.h` reach `<machine/machparam.h>` and `<machine/types.h>`
through that symlink, which is generated rather than tracked: a fresh checkout lacks it and `clean` removes it. `check-host`, `check-cross`,
`check-qemu` and `check-board-build` depend on `symlinks`, so each runs on a
bare checkout. A gate named on its own, such as `check-libc-ansi`, still
wants `bmake MACHINE=rp2040 symlinks` ahead of it. `check-lint` and
`check-host-package` compile no C and `bin/sh/tests/posix-sh.sh` builds the
shell against the host's headers, so those two stay outside `include`.

Long builds and aggregates run through `tools/run_logged_gate.py` when a
caller needs durable progress evidence. The runner streams the child's
combined stdout and stderr to the terminal and a log, writes an atomic JSON
status receipt, emits timestamped heartbeats, and places the child in a
separate process group. An output-idle deadline or hard deadline sends
SIGTERM to that group, waits for the configured grace interval and then sends
SIGKILL to remaining processes. The runner continues draining child output
during termination so shutdown diagnostics reach the log and receipt. A
timeout returns status 124, an internal runner failure returns status 125, and
an ordinary child exit retains the child's status. Local logs belong under the
ignored `.build-logs` directory.

The caller-facing `logged-build`, `logged-distribution`, `logged-flash`,
`logged-kernel`, `logged-ilp32` and `logged-check` targets are the required
local routes. `logged-ilp32` runs `check-ilp32-execution`, the inventory the
hosted "Required ILP32 execution" job runs; `logged-check` does not include
it, so a change that touches a kernel source or a mutation script runs both
before a push.
Each invocation owns an immutable directory under `.build-logs`, containing
its log and status receipt, while `<label>.latest.json` names the most recently
updated invocation. A worktree-wide execution lock rejects a second logged
target before it mutates shared build products. Each target uses a 600-second
output-idle deadline and a 3600-second hard deadline. `logged-check` runs build
and check as correlated stages under one 5400-second total deadline: the
check stage alone runs 50 to 58 minutes serially on a loaded host. A failed
build publishes a `blocked` check receipt in the same invocation directory.
The sequence summary publishes each stage as `running` with its status path
before the stage starts. Each launched stage receipt records the hard-deadline
budget assigned by the coordinator. The coordinator owns SIGINT and SIGTERM
between stage runners, publishes a terminal `interrupted` summary and blocks an
unstarted check before releasing the product lock. The coordinator never starts
the next stage after the shared absolute deadline; the check receipt records
`deadline_exhausted` instead. An unexpected stage-runner exception publishes
an `error` stage receipt and a terminal sequence receipt; a build-stage
exception also publishes the correlated `blocked` check receipt.
The internal `build`, `distribution`, `flash`, `kernel` and `check` targets
remain direct recursive-make surfaces.
The runner forwards live bmake or GNU make jobserver pipe descriptors named by
the inherited make flags. A logged target therefore preserves the caller's
parallelism limit without handing a recursive make closed jobserver descriptors.

The durable log is the complete output record. Terminal mirroring uses a
bounded asynchronous queue so a terminal or pipe whose reader stops consuming
cannot suspend the idle and hard deadlines. The status receipt records bytes
rejected by the full terminal queue; the durable log retains those bytes.
SIGINT and SIGTERM wake the supervisor independently of the heartbeat interval.
Signal handling covers launch, ownership registration and execution; a signal
during registration stops the launched process group before the supervisor
returns.
The supervisor caps each idle selector wait at 100 milliseconds independently
of output and heartbeat deadlines. After observing leader exit, the supervisor
drains ready output and waits for signal wakeups against a 200-millisecond
deadline before entering the existing bounded process-group cleanup when a
descendant still holds the combined-output pipe open.
Every termination path makes a bounded attempt to terminate and reap its owned
process group, and every wait after SIGKILL carries a finite cleanup deadline.
If the process leader cannot be reaped or any member of the process group
remains visible after that deadline, the runner returns status 125 and records
`cleanup_incomplete`; the runner does not report an ordinary timeout or
completed cleanup.
Immediately before timeout or signal termination, the log records a bounded
process-tree snapshot with process, parent, group, state, elapsed, CPU-time and
command fields. The snapshot establishes the observed host process state at
termination; the child log remains the authority for its own output.
Before child launch, a product owner writes
`<execution-lock>.ownership.json` with active state. A nested supervisor adds a
durable pending-launch token before it creates a detached process group, then
atomically replaces the token with the new process-group identifier. Failure to
reserve ownership prevents launch. Failure to complete registration retains the
pending token as an unknown group set, so finalization remains fail-closed.
An unresolved launch reservation makes the current stage return status 125;
`logged-check` records the successor stage as blocked instead of starting it.
Direct and nested supervisors register every independently created process group
in that receipt.
The supervisor exports absolute ownership and quarantine paths so recursive
builds retain one receipt when a child changes its working directory.
Each supervisor removes its group after the group has conclusively disappeared,
so a long sequence retains active or unresolved ownership rather than completed
process history. Verified cleanup changes the receipt to released state and
retains only groups still visible at finalization. Incomplete cleanup changes
the receipt to cleanup-incomplete state before later evidence writes; an active
receipt remains fail-closed when finalization itself fails. Registration and
release failures name the ownership operation and its exact error in the durable
build log. A registration failure runs bounded cleanup; the completed
registration already names the group, while an incomplete registration retains
its pending-launch token until cleanup conclusively stops the group and cancels
the reservation.
A cleanup-incomplete invocation also writes
`<execution-lock>.quarantine.json` before releasing the lock. The retained
quarantine receipt names the process groups, invocation, status path and
creation time. A later logged target acquires the lock and then rejects product
mutation with `execution_quarantined` while the ownership state is active,
while an unknown group set remains, or while a recorded group remains visible.
Once every recorded group has disappeared, a later invocation may proceed; the
quarantine receipt remains as evidence. PID reuse ambiguity therefore closes
mutation rather than risking concurrent writers.
An unresolved pending-launch token names a process group whose identity was not
durably registered, so ordinary liveness checks cannot clear it. After the
operator inspects the host and the terminal sequence receipt, the operator may
run `tools/recover_logged_execution.py` with the exact execution lock,
invocation ID, status path, reason and
`--confirm-unrecorded-groups-absent`. The recovery tool acquires the product
lock, rejects live recorded groups, mismatched evidence and nonterminal status,
writes absolute status paths for new owners, resolves a legacy relative status
path against the execution directory recorded by its terminal receipt,
writes an immutable recovery receipt containing the former ownership state and
status-record hash, and only then releases the ownership receipt. Recovery is
an explicit operator assertion, not an inference from an old receipt.
The runner opens the log without following a final symlink and accepts only a
regular file. A FIFO, socket, device, directory or symlink produces runner
status 125 before child launch. The log and receipt directory must reside on a
responsive filesystem. Evidence-root setup failure returns status 125 without
launching the child or printing a Python traceback; an unusable evidence root
cannot contain a failure receipt. A blocked regular-filesystem write can
suspend the Python process itself. CI job and step deadlines and any enclosing
local supervisor remain independent outer bounds for that failure class.

Select and export the interpreter, then use the caller-facing target:

```sh
: "${PYTHON:?set PYTHON to the intended interpreter}"
export PYTHON
bmake MACHINE=rp2040 logged-build
```

The default heartbeat interval is 30 seconds. The default idle and hard
deadlines are 600 and 3600 seconds. Pass zero for either deadline only when an
independent enclosing deadline exists and the unbounded dimension is
intentional. Firmware CI assigns both runner deadlines and independent step
and job deadlines, then uploads `.build-logs` with `if: always()` so failed and
timed-out gates retain their last status. The upload action explicitly includes
hidden files because `.build-logs` is a hidden directory. `check-run-logging`
calibrates runner success, failure, exceptional cleanup, idle termination, hard
termination, signal wakeup, terminal backpressure, shutdown-output retention
and invalid arguments. A silent-leader fixture keeps the output pipe open in a
same-group descendant and requires completion before the heartbeat or idle
deadline while retaining output from descendant cleanup. A separate fixture
delivers SIGTERM after leader exit and requires the signal verdict to precede
ordinary completion. The gate calibrates bounded post-SIGKILL reaping and
cleanup-incomplete quarantine for direct runners and build/check sequences. It
also calibrates active-log exclusion, immutable sequential evidence, worktree
product locking, pre-termination process capture, correlated build/check
receipts and the shared total deadline. Its test helper carries a separate
five-second deadline. The sequence fixtures calibrate live build state,
deadline exhaustion without a successor launch, unresolved launch reservations
blocking the successor and both interstage signal windows. A FIFO fixture
calibrates pre-launch rejection. `run_logged_gate_test.py` removes the
inherited ownership environment before its fixtures run, because the runner
registers every nested launch with each enclosing owner and an injected
registration failure leaves that reservation pending. A fixture runs three
failure-injection tests under a disposable outer owner and requires its
record to end released with no group, pending launch or quarantine receipt.
The gate rejects
firmware workflow changes that remove bounded active commands or retained logs.
`recover_logged_execution_test.py` calibrates missing operator confirmation,
recovery evidence retained before ownership release, live-group refusal and
nonterminal-status refusal. Its cross-directory fixture calibrates recovery of
legacy relative status paths against the recorded execution directory.

`check-compiler-matrix-harness` runs `tests/compiler_matrix/check.py` in the
host tier. The test uses disposable Git trees and simulated toolchains to
check source and generated-input identity, host-tool admission, warnings,
compiler errors and GNU linker diagnostics,
keep-going rows, stale-product refusal and product-lock exclusion. Linked rows
also require the ELF load-span check and its 1,024-byte margin; fixtures cover
the exact margin, one byte below it, and malformed ELF input. Failed links leave
the headroom verdict unset. The full
compiler matrix remains a separately invoked build and does not run in the
aggregate host tier. Firmware CI runs the host tier on Linux.
The matrix records `SOURCE_DATE_EPOCH`, defaulting to the candidate HEAD's
commit timestamp, and rejects a change in generated `vers.c` across rows.
Version generation uses that epoch in UTC and rejects malformed values; the
fixture checks a fixed epoch and rejects a changed version payload.
The matrix's optional `--stack-usage` mode compiles C units with
`-fstack-usage`, retains and hashes reports, and rejects stale reports and
missing reports for objects with code symbols. The capture records `nm` output for data-only objects, which the compiler's report omits. Its fixtures cover both
failures and the separately generated `vers.c` object. Compiler frame estimates
do not bound call paths, interrupt nesting, assembly frames, or measured stack
peaks. Each row records SHA-256 values for every retained artifact, including
objects, reports, dependency files and logs. The fixture rejects changed,
missing, extra and symlinked artifacts.

`check-compiler-object-attribution` compiles a small ARM fixture at `-O0` and
`-Os`, then checks object-section and function-symbol comparisons and retained
disassembly. Mutants alter an input object, rehash a malformed object, add an
undeclared object, or select an objdump with the wrong identity. The analysis
is object-level attribution; it does not measure linked flash savings or
whole-path stack use. The Linux
firmware cross tier owns the gate.

`check-callgraph-capture` runs `tests/callgraph/check.py` in the host tier.
The fixture exercises bmake source enumeration, a direct cflow edge and its
removal, a cscope caller query, and rejection of missing or changed inputs.
The Linux firmware job installs cflow and cscope and runs the host tier.
The capture is lexical: it does not validate indirect pointer values or prove
configured or runtime reachability. Those audits remain required before any
section-collection decision.

`check-rp2040-execsw` inspects the linked ELF for every configured RP2040
kernel in the cross-kernel tier. It compares each executable-format table
pointer with the named linked Thumb function, checks the initialized format
count and names, and rejects non-file-backed or non-executable targets. The
PICO control is mutated in every slot to substitute another valid handler,
clear the Thumb bit, remove a handler, or change its name; count and truncated
image mutations also fail. The
check establishes linked table values under the recorded ELF and symbol table;
it does not establish runtime dispatch or preservation of other indirect roots.
The Linux firmware cross job owns the gate.

`check-exec-dispatch-qemu` compiles the extracted `exec_check` body and the
production executable-format table for ARMv6-M under GCC and Clang at eight
optimization levels. Recording stubs cover execute and traced-read access,
inode mode, header read and residual, empty input, table order, null slots,
shared parameters, successful handlers, `ENOEXEC` continuation and other
errors. Mutants change permission and read failures, residual accounting,
error continuation and a table pointer. Both packed-enabled and
packed-disabled table configurations execute. The qemu-user gate exercises
the dispatcher with stubbed filesystem and loaders; it does not measure the
board or establish actual decoder or filesystem behavior. The Linux firmware
qemu tier owns the gate.

`check-kernel-abi-contracts` compiles controller, device and service callback
types with the selected host compiler and rejects incompatible assignments.
Host fixtures exercise RP2040 and STM32 driver dispatch, startup service order, privileged `ucall`
authorization, its refusal with `EPERM` at securelevel above 0 (the routine and the priority
untouched), argument order, result and priority restoration, and the ARM
EABI copy entry argument order. `tests/kernel/bcopy_overlap.py` extracts the
production `bcopy` of the rp2040 and stm32 `machdep.c`, builds it with cc
and clang, and requires namei's symbolic-link shift ("l/file" through a link
to "ab", a long remainder through "target") and every overlapping copy of
0 to 40 bytes at eight source alignments and destination offsets -8 to 8 to
match `memmove`; the forward-only copy without the backward branch must
fail. Mutations calibrate the exercised failure
paths. The host tier does not execute ARM instructions, a kernel boot, or the
physical board. Firmware CI owns the gate through `check-host`.

`check-rp2040-load-span` links synthetic ARM images with the production
`.ramfunc` load-end assertion. Fitting and exact-boundary payloads pass; a
one-byte `.ramfunc` overflow passes the unguarded control and fails with the
assertion. Firmware CI runs the fixture through `check-cross`; the existing
`check-kernel-headroom` separately measures complete linked kernel images,
rejects overlapping flash load segments including segments crossing the boot
boundary, and rejects load segments with file size larger than memory size.
For a failed GNU ld link,
`tools/check_kernel_headroom.py --failed-map MAP --snapshot LABEL` reports the
declared `.ramfunc` load end and its distance from the FLASH boundary. Map
analysis does not admit an ELF or prove the absence of other load sections.

`check-rp2040-target-flags` compiles an ARMv6-M probe with GCC and Clang
using both Cortex-M0+ and architecture-plus-tuning spellings. The probe checks
Thumb-1, soft-float and small-enum declarations and ELF attributes; Cortex-M3
and wide-enum negative controls must fail. Firmware CI runs the gate through
`check-cross`. The probe does not execute target instructions or measure tuning.

`check-aeabi-copy-qemu` compiles the production RP2040 `bcopy` body and its
generic and four-byte-aligned ARM EABI copy entries with GCC and Clang at all
eight optimization levels. The Cortex-M0 qemu-user model executes lengths zero
through 64 and all four source and destination alignments. Reversed-argument
mutants for both entries must exit with the fixture's mismatch status. Firmware
CI runs the gate through `check-qemu`; the fixture does not boot the kernel or
measure physical-board timing.

`check-panic-qemu` executes the panic path's own source text as Thumb-1 code
under qemu-user: the stack switch and guard release of `rp2040/panic.c`, the
kernel-fault branches of `rp2040/fault.c`, `panic_body()`, `boot()`,
`fl_panic_checkpoint()` and `fl_checkpoint()`, with stubs for the console, the
guards, `flioctl()`, the dump and the Dhara map. `boot()` is built with
`SD_ENABLED`, where one dump must run between the message and `halted`, and
without it, where no dump symbol exists. The path is built with
`FLASH_ROOT_FTL` and, for an SD kernel, without it, where no panic may call the
checkpoint. Each panic is raised with 256 bytes of a painted render stack left.
The fixture requires the message and `halted`, no sync, a checkpoint only for
a first panic with a flash root, a ready map and a free scratch page, after the
message, a report of a failed checkpoint, the three guards released before the
first print, an aligned stack, interrupts masked by the first instruction of
`panic()`, the raising SP and LR saved, unwritten words below the stack, an
intact copy of an overlapping fault frame and the restart point of a kernel
without the panel. Mutants that restore the sync, drop or delay the dump,
checkpoint with the scratch page held, the map not ready or the wrong
`flioctl()` flag, hide a failed checkpoint, drop or delay the guard release on
either route, checkpoint on a second panic or before the message, drop the
stack switch, the masking or the SP and LR save, and misalign the stack must
each be rejected for their named reason. Firmware CI owns the gate through
`check-qemu`. qemu-user does not show PRIMASK, exception entry, the depth of
the real console print or the panel.

`check-ucall-qemu` executes the extracted RP2040 and STM32 `ucall` bodies as
Thumb-1 code compiled by GCC and Clang at all eight optimization levels. Stub
privilege and priority functions expose authorization, the securelevel refusal,
asymmetric arguments, return values and saved-priority restoration.
Authorization, argument-order, restoration and securelevel mutants must return
their specific fixture failure status.
Firmware CI owns the gate through `check-qemu`; the stubs do not establish a
real privilege transition or interrupt-controller behavior.

`check-packed-exec-control-qemu` executes the extracted packed-loader control
path as Thumb-1 code at all eight optimization levels with GCC and Clang. Stub
stream calls inject failures in both preflight and both committed passes; the
fixture checks old-image preservation, buffer and text-hold cleanup, process
text ownership and committed-failure marking. Mutants that skip preflight,
omit the committed-failure flag or leak a text hold must return their specific
failure status. Firmware CI owns the gate through `check-qemu`. The stream and
header stubs do not exercise decoding, filesystem I/O or a physical board;
`check-hsaout` and `check-hsx-decoder` separately exercise decoder inputs.

`check-hsaout` also calibrates `tools/inspect_packed_exec_work.py` with a real
packer, a validated container and controls for truncated headers, corrupted
metadata, invalid raw layout, mismatched raw content and a zero staging size. The tool reports
source-predicted successful preflight and commit stream work using a declared
target staging size. It does not establish stack admission or measure
filesystem splitting, physical I/O, cache behavior or latency.

`check-packed-exec-pair-summary` calibrates the paired timing summary with a
known six-pair calculation and rejects malformed identities, duplicate pairs,
failed workloads, invalid order and invalid durations. The summary consumes
declared artifact hashes, boot identity, workload, timer resolution, loop
count and ordered pair records. It reports a paired Student t sampling interval
and a separate two-duration quantization bound. The interval assumes independent
paired differences and excludes other systematic errors. The quantization bound
assumes each duration has at most one timer resolution of quantization error;
clock and scheduling errors remain separate.
The hashes and workload success are capture declarations that require separate
verification. Firmware CI runs the fixture through `check-host`; it does not
execute a board workload.

`check-rp2040-storage-delta` calibrates the version-1 storage snapshot
parser and delta calculation against the kernel metric enumeration and
`sysctl` output names. It rejects missing, duplicate, saturated, decreasing,
out-of-range and mismatched-boot inputs, as well as unchanged known-work
counters. The snapshots are global and boot identity and workload isolation
remain capture declarations. Flash program and erase counters describe issued
traffic; dirty peak is a boot-lifetime high-water mark. The host fixture does
not access hardware or establish the complete resource measurement contract.

`check-rp2040-vectors` compares all 48 linked vector words with the named
symbols and reserved zero slots, checks the boot2 vector address, initial
stack alignment, handler Thumb bits and executable load mappings for each
RP2040 kernel. Entries 12 and 13 are the image identity words, and the word
after the table at 0x100001C0 is the board descriptor address
(`BOOT-MAP.md`, "Image identity"); entries 4 to 10 stay zero because the
PicoCalc UF2 loader stamps bytes 0x110-0x12B. The gate rebuilds the flash
image from the PT_LOAD segments, requires the length word to equal its size
and the CRC word to equal its sum, requires the address word to equal
`__board_start`, and requires its own comparison to reject the image with its
last byte, its first vector byte, a byte beside the loader's stamp, the first
text byte, the length word, the CRC word or the address word changed and to
accept the image with its first byte, the last byte of the second stage, the
first or last byte of the stamp span or the board descriptor rewritten. The
PICO fixture checks the source slot list and rejects a
source-handler substitution, every changed vector word and every cleared
handler Thumb bit. It also builds the kernel as the loader leaves flash, with
the second stage replaced (every byte of 0-255 inverted) and the stamp
`0xe98cc638`, `0x101fc000`, `/pico1-apps/DiscoBSD` over 0x110-0x12B, which
overlays vector entries 4 to 10 and reads 0x2f737070, 0x63736944 and
0x4453426f at 0x120-0x12B. The checker and `kernsum -c` verify that image and report the build's
identity; each fails the image with any one covered byte changed (the
boundaries of both spans, the descriptor address word, the padding after it,
the first function byte and the last byte); and a checker, or a `kernsum`
compiled from the source with one `memset` removed, that forgets the
second-stage or the stamp exclusion fails it, which calibrates the case.
The build gate keeps rejecting the stamped ELF, since a linked kernel holds
zero in entries 4 to 10. The fixture also pins the excluded set: it inverts
each byte of 0x000-0x1FF, one byte on each side of every span and the last
byte, and requires the sum of the checker and of the Renode oracle
(`identity_sum()` in tools/renode/check-boot.py), and `kernsum -c` where the
ELF holds the byte, to ignore the byte exactly when it lies in one of the
four spans; a checker, an oracle or a `kernsum` that also excludes 0x1C5
fails that pin. A descriptor address of zero, below the word after the
address word, past the end of the image or unaligned fails the checker,
the oracle and `kernsum`; an unaligned address inside the image with a
restamped CRC word is refused only by the alignment check, so a checker or
a `kernsum` without it accepts that image and fails the case. The runtime
sum of `image_identify()` runs only on a target; `check-renode-identity`
is its gate. The cross gate checks linked values, rather than exception
delivery or physical privilege behavior. Weak aliases may legitimately share
the default-handler address.

`check-rp2040-syscalls` compares every linked syscall handler pointer and
argument count with `sys/kern/syscalls.master`, including the disabled-network
and disabled-glob fallbacks used by the configured RP2040 kernels. The gate
checks table sizes, the initialized count, Thumb bits and executable load
mappings. Its PICO fixture changes every pointer, argument count and Thumb bit
and rejects a truncated ELF. The generated kernel definitions select whether
the image carries the trace decoder and both trace tables. Each packed span
must name the corresponding master row inside the linked string pool. PICO
and PICO_DIAG calibrate reversed trace selections, empty and out-of-pool
spans, and a corrupted name byte. The cross gate inspects linked metadata; it does
not execute syscall dispatch or establish application behavior. The checker
also accepts explicit network and glob selections for other configurations.

The cross assembler tier overrides bmake's inherited `COMPILE.S` with a
traditional preprocessor command. The project suffix rule still builds a
ROM float cell as a.out and the fixture compares its text and relocations
with GNU assembly of the ISO-preprocessed source. The direct traditional
control retains the token-paste operators and fails to assemble.
The native archive replay builds beside the ELF objects and covers
the local object-output rule.

`check-rp2040-devsw` compares the linked block and character switch fields,
sentinels and initialized counts with the matching configured `conf.o`
relocations and constants. Function pointers must resolve to the named linked
function with a Thumb bit and executable mapping; terminal pointers resolve to
the named linked object. Each table and count must sit in a section without
`SHF_WRITE`, in both the object and the linked image, inside a load segment
without `PF_W` in the flash window, so a table that moves to `.data` or RAM
fails. PICO and PICOCALC controls mutate every field, both counts, a
same-signature handler, a source-object relocation, the write flag of each
table and count section in the image and the object, and the `PF_W` flag of
its load segment, and reject truncated ELF input. The cross gate compares each linked image with
its supplied object; a separate build identity must bind that object to the
configuration and source. The gate does not execute device operations.

`check-rp2040-fileops` compares the linked `Fops`, `inodeops`, `socketops`
and `pipeops` fields with their named object or function symbols, and checks
function Thumb bits and executable mappings. The PICO fixture compares the
source initializers and rejects source substitutions, different linked
same-field targets, cleared Thumb bits and truncated ELF input. The cross
gate checks linked values for every RP2040 kernel; it does not execute file
operations or prove runtime file-type selection.

`check-rp2040-ioconf` compares generated device initialization words and
driver-pointer relocations with the matching linked image, checks each named
driver descriptor's name and probe pointer, and checks the empty controller
array against the startup BSS range. The device table, the service table and
every named driver descriptor are const and must lie in a read-only section
of a read-only load segment. The service table holds one Thumb function
pointer per Config `service` line, in the Config's order, each relocated in
the object to a function the checker's `SERVICES` list names
(`sdrootattach`, `sdswapattach`), and a zero terminator, which is all it
holds on a kernel whose Config lacks `service` lines. PICO and PICOCALC fixtures
require the Config's service lines, the generated source and the linked
table to name the same services in the same order (a Config with a service
line commented out or its lines reversed must differ), compare generated
driver order and source descriptor initializers, then mutate each source
probe, every device word, descriptor probes and names, a driver relocation,
BSS boundaries, the write flag of each section the tables and descriptors
occupy, every service word and the object terminator, and truncated ELF
input; the PICOCALC fixture also mutates each service pointer's Thumb bit,
the first object entry and the service relocation's target. The cross gate checks every RP2040 kernel configuration;
a nonempty controller array needs a separate contract. Object/source identity
and runtime startup remain separate evidence.

`check-rp2040-tty-roots` checks each configured UART, USB and PicoCalc open
routine's object relocation and linked literal against the named terminal
output callback. The PICOCALC fixture checks the source assignments and
rejects changed literals, cleared Thumb bits, different same-signature
callbacks and a truncated ELF. The cross gate inspects every configured
kernel. The source, object and linked-literal checks do not execute an open
or prove that a runtime terminal invokes its callback.

`check-rp2040-callout-roots` checks configured scheduler, UART transmit-drain and
PicoCalc callout callback relocations and linked literals against named
functions. The PICOCALC fixture checks source timeout references and
rejects changed literals, cleared Thumb bits, alternate same-signature
callbacks and truncated ELF input. The cross gate checks four configured
kernels; it does not execute scheduling or prove callback delivery.

`check-rp2040-nlist` compares configured object name relocations and exported
symbol addresses with each linked kernel. The PICO fixture substitutes linked
names and addresses, a configured object target and a terminator, and checks a
truncated image. The gate binds the table to the supplied object and linked
symbol table; source-to-object provenance and runtime lookup remain separate.

The six jobs in `.github/workflows/host.yml` each carry a job deadline, every
active command step carries a step deadline, and each job writes one deciding
log under `.build-logs`. The pytest matrix streams combined output to
`host-test.log` while producing its JUnit report. POSIX build pipelines select
GitHub's explicit Bash shell so `pipefail` preserves the producer's failure;
PowerShell pipelines test and return the native command's `LASTEXITCODE`. An
`if: always()` artifact step retains the hidden directory after success,
failure or cancellation. The host-workflow verifier calibrates missing job and
step deadlines, decision logs, pipeline failure propagation, unconditional
upload and hidden-file inclusion.

macOS is outside CI since 2026-12-30: the retained macOS results are those of
the dated runs this document cites.

| tier | target | needs | Linux CI |
| --- | --- | --- | --- |
| lint | `check-lint` | shellcheck, ruff | yes |
| host | `check-host` (`check-host-shared` and `check-i86-host`) | host cc, `${PYTHON}` | yes: `check-host-shared` as `bmake -k -j` in `firmware/rp2040`, `check-i86-host` in `firmware/i86-host` |
| ILP32 host | `check-ilp32-execution` | a host cc and runtime that execute 32-bit binaries, native and ILP32 sanitizers, `${PYTHON}` | required in `firmware/posix-sh` |
| shell conformance | `check-posix-sh` | Linux x86-64 with 32-bit libraries | yes |
| cross | `check-cross` | arm-none-eabi toolchain, capstone and pyelftools under `${PYTHON}`, a built tree | yes |
| qemu | `check-qemu` | qemu-arm (qemu-user) | yes |
| renode | `check-renode` | Renode, the fetched RP2040 models, a built tree | yes: the `firmware/renode` job, on a push to `main` too, installs the pinned Renode release, then fetches and builds the models |
| shared XIP libc processes | `check-renode-xip-process` | Native assembler, linker, packer, Renode models, compact slot ELF (`XIP_SLOT_ELF`), matched provider (`XIP_PROVIDER`) and partitioned 960 KiB root (`XIP_FILESYSTEM`) | The full cross tier builds the diagnostic kernel and verifies its flash layout. `xip-gate-inputs` builds the three inputs from the checkout after `logged-build` (`tools/xip_gate_inputs.sh`: a recorded clean libc build, its r9 PIC replay, the slot link and provider package, whose digests must equal `docs/research/xip-shared-libc/compact-provider.json`, and the shipped manifest in one 960 KiB partition), and the gate reads the newest set unless the three variables name other files. It cross-links the shipped `bin/echo/echo.c` and `tests/native_linker/xip_startup_test.c` against the provider through `lib/startup-arm/crt0-xip.S` and the shared-libc build of `crt0.c`, runs each in raw and packed form on the diagnostic kernel, and requires echo to print its argument and the startup test to exit 37 (argc, argv, environ, `__progname`, `getenv` and `sbrk`). A run without the argument must exit 1 and one with a wrong argument 2, which shows the test reads the argument vector the startup delivers; the gate does not build a mutant of the startup itself. Execution class: Renode, model time. The diagnostic kernel only is covered; selection of a production ABI is open. |
| renode table exhaustion | `check-renode-capacity` | Renode, the fetched RP2040 models, a built PICO_DIAG kernel, the selected board's disk image (`${FSIMG}`), `fsutil` and `flashimg`, `${PYTHON}` | yes: the `firmware/renode` job, after the UART0 Renode step |
| renode asynchronous system trap | `check-renode-preempt` | Renode, the fetched RP2040 models, a built PICO_UART kernel, the selected board's disk image (`${FSIMG}`), `fsutil` and `flashimg`, `${PYTHON}` | yes: the `firmware/renode` job, after the table exhaustion step |
| renode image identity | `check-renode-identity` | Renode, the fetched RP2040 models, a built PICO_UART kernel and the selected board's flash image (`${FLASHBIN}`), `${PYTHON}` | yes: the `firmware/renode` job, after the table exhaustion step |
| core 1 emulation | `check-core1-emulation` | Unicorn and pyelftools under `${PYTHON}`, the arm-none-eabi toolchain, a built PICO_UART kernel | yes: the `firmware/rp2040` job installs `python3-unicorn` |
| MPU startup under Unicorn | `check-mpu-startup` runs the linked kernel configurations using Unicorn, Capstone and pyelftools. It models the register bank, checks grant and spare-slot words, observes the five sysctl leaves through copyout, and exercises read-only ROM spans with protection enabled and disabled. | see target | yes, Linux firmware job after linking |
| PicoCalc panel programs under Unicorn | `check-panel-programs` links PICOCALC_SD and runs its ELF, the kernel that carries `LCD_PANELTEST`, against the boot and numbered register-write and delay traces in `tools/unicorn/panel-programs.tsv`. It checks both out-of-range indices and rejects a machine-code control that returns success without programming the panel. The PICOCALC ELF (`--console-elf`), whose console lacks `LCD_VT`'s minor 2, routes minor 0 writes to the console tty, minor 1 writes to graphics, and rejects opens of all 254 unassigned minors. A silent write supplies the missing-dispatch control. The model makes the transmit FIFO immediately ready. The trace measures register traffic and requested delays. | see target | yes, Linux firmware job |
| PicoCalc SD panel primitives under Unicorn | `check-panel-gfx-ext` links PICOCALC_SD through `picocalc-sd-kernel`, then `tools/unicorn/check_panel_gfx_ext.py` runs that ELF's LCD_GFX_EXT primitives against a model of the ST7365P on SPI1 that decodes each byte as a command (DC low) or parameter (DC high) under chip select and answers every clocked byte through the receive FIFO: `lcd_gfx_power` for all 16 mode pairs with the pending flag clear and set (the leaving and entering commands, the 120 ms waits around SLPIN and SLPOUT, the recorded mode and pending flag), `st7365p_abort` after each mode (the SLPOUT, IDMOFF and DISPON wake only after a mode other than on) and inside a change (the wake with the pending flag set while the mode still reads on, nothing with the flag clear while it reads sleep), `lcd_gfx_read` at three windows (CASET, RASET, RAMRD and the reply bytes stored in order with the bytes past the length untouched), `lcd_gfx_scanline` for eight lines sent as a dummy clock and 16 bits, and `lcd_gfx_dither` off and on (COLMOD 77h, the Command Table 2 unlock with MODESEL 02h only when on, the window on the last memory line and 24 bytes of 82h). Eight mutants of the machine code or its tables must each fail their case: a silent power change, the idle and off commands swapped, sleep left with DISPON, an abort that reads its flag from a zero word, a silent read, a scanline of zero, the unlock's first command dropped and MODESEL written as 00h. The model makes the transmit FIFO immediately ready and stubs `mdelay`, so the gate measures command and parameter traffic and requested delays, not panel timing or the pixels the panel keeps. | see target | yes, nightly Linux firmware job |
| kernel functions under Unicorn | `check-unicorn-kernel` | Hypothesis, Unicorn, capstone and pyelftools under `${PYTHON}`, a built kernel (`KERNEL_CONFIGURATION`, PICO by default) | no: on demand, outside `check` and every aggregate, because `firmware.yml` installs no Hypothesis |
| PicoCalc cycle model | `check-picocalc-cycle-model` | Unicorn and Capstone under `${PYTHON}`, the arm-none-eabi toolchain, `bmake` and a built tree (`bin/sh/sh`, `usr.bin/awk/awk`). `oracle.sh` compares the committed `run-output.tsv` (the fixed oracle of the note's cycle counts, pinned to one compiler version) with a fresh model run: compiler options and the four synthetic rows must match, and the sh and awk rows only when the input a.outs match; another compiler version is reported as a skip with its reason. `selftest.sh` calibrates the comparison and the harness on known-bad input | yes: the `firmware/rp2040` job, after the core 1 emulation step; skips on a compiler other than the oracle's |
| renode PicoCalc | `check-renode-picocalc` | Renode, the fetched RP2040 models built from the current patch series (`check-renode-models-series`), a built PICOCALC kernel and the selected board's flash image (`${FLASHBIN}`), `${PYTHON}` | yes: the `firmware/renode` job, after the UART0 Renode step |
| renode PicoCalc crash dump | `check-renode-picocalc-dump` | the `check-renode-picocalc` requirements, `FSUTIL`, the PICOCALC kernel's `unix.elf`, and `distrib/rp2040/flash-PICOCALC.bin` (`BOARD=PICOCALC flash`) | yes: the `firmware/renode` job, after the PicoCalc step and a `BOARD=PICOCALC flash` step |
| renode PicoCalc SD root | `check-renode-picocalc-sdroot` | the `check-renode-picocalc` requirements, `BOARD=PICOCALC` (with `UNION_KERNEL` PICOCALC, PICOCALC_LEAN or PICOCALC_LEAN_DIAG) with its kernel UF2 and SD root (`sdroot`, the install tree under `${FSIMG}`'s manifest, `distrib/rp2040/mksdmanifest.py` and `tools/picocalc/mksdroot.sh`) | no: the `firmware/rp2040` job does not run it |
| renode union | `check-renode-union` | Renode, the fetched RP2040 models, a built PICOCALC kernel and the selected board's flash image (`${FLASHBIN}`), `${PYTHON}` | yes: the `firmware/renode` job, after the PicoCalc Renode step |
| renode union lean | `check-renode-union-lean` | Renode, the fetched RP2040 models, a built PICOCALC_LEAN kernel and the selected board's flash image (`${FLASHBIN}`), `${PYTHON}` | yes: the `firmware/renode` job, after the union step |
| renode union diagnostics | `check-renode-union-diag` | Renode, the fetched RP2040 models, a built PICOCALC_LEAN_DIAG kernel and the selected board's flash image (`${FLASHBIN}`), `${PYTHON}` | yes: the `firmware/renode` job, after the lean union step |
| flash-id | `check-flash-id` | cmake and a Pico SDK | yes: firmware.yml fetches the SDK at a pinned commit |
| host package | `check-host-package` | ruff, pytest; pyelftools and a built kernel ELF for the `gizmobsd-sramdump` decode cases, which skip without one | host.yml on Ubuntu and Windows |
| board build | `check-board-build` | arm-none-eabi toolchain, a built tree | yes |
| UF2 image pair (block magic, RP2040 family, 256-byte payloads, numbering, kernel bounds, exact root coverage) | `check-uf2-images` | `${PYTHON}`, built `unix.uf2` and the selected board's flash UF2 (`flash.uf2` for `BOARD=PICO`, `flash-${BOARD}.uf2` otherwise) | yes, after the flash build |
| board descriptor reader and UF2 patch | `check-board-descriptor` | host cc, `${PYTHON}`, built `PICOCALC/unix.uf2` | yes, through `check-cross` after the build |
| kernel flash headroom (FLASH region of each kernel's linker script less the loaded image) | `check-kernel-headroom` | `${PYTHON}`, built `unix.elf` and the linker script named by `LDSCRIPT` for each of `MACHINE_KERNEL_CONFIGS` | yes, after the build |
| kernel hot-path layout (the span `kern.ldscript` lists between `__hot_start` and `__hot_end`: one XIP cache way at most, every listed symbol inside it, one hot line per cache set) | `check-hot-layout` | `${PYTHON}`, built `unix.elf` for each of `MACHINE_KERNEL_CONFIGS` | through `check-cross` (nightly) |
| crash-dump writer linkage (PICOCALC kernels define `sddump`, `dump_write` and `dumpsys`, PICO and PICO_UART none) | `check-dump-writer-link` | `${PYTHON}` with pyelftools, built `unix.elf` for each of `MACHINE_KERNEL_CONFIGS` | yes, after the build |
| clean residue (`cleanall`, then every untracked file, ignored files included, against `tools/clean-residue-allow.txt`, whose entries each carry a reason; `tools/check-clean-residue.sh --selftest` first accepts a tree holding only allowed files, rejects an ignored leftover and refuses an entry without a reason) | `check-clean-residue` | git, a built and checked tree | yes: the last step of the `firmware/rp2040` job, after the images are retained, since it destroys them |
| account image (root lock, operator empty password, exact named shadow offsets, type, mode, owner and group of passwd, su, ps and the kernel memory devices) | `check-account-image` | `${PYTHON}`, RP2040 `fsutil`, generated filesystem image | distribution and flash builds |
| STM32 build (ten Cortex-M4 kernels linked, userland and tools compiled) | `bmake MACHINE=stm32 build` | arm-none-eabi toolchain, host build tools | yes: the `firmware/stm32` job |

The STM32 build is the only gate that compiles `sys/arch/stm32`. The
`firmware/stm32` job runs `bmake MACHINE=stm32 build` from a clean checkout
through `tools/run_logged_gate.py`, then fails on any `warning:` line and on a
missing `unix.bin` in any of the ten kernel directories. The userland
compiles with `-Wall -Wextra -Werror` (`WARNERR`, share/mk/warnings.mk) and
the STM32 kernel Makefiles carry `-Wall -Werror`; `-Wextra` stays off the
kernel because the STM32 driver sources and HAL carry unused-parameter and
sign-compare diagnostics that no gate has yet cleared. The kernel links the
libgcc of its CPU variant (`LDADD` in sys/arch/stm32/conf/Makefile.stm32),
because kern_time.c divides 64-bit values and the compiler lowers those to
`__aeabi_ldivmod`; the link rule no longer ignores a failed link. The job
establishes compilation and linking. It builds STM32 binaries without running them, so division behavior, the aeabi helper selection in lib/libc/arm/gen and every board claim
remain unmeasured.

The account-image gate checks root and operator passwd records for LF
termination and a maximum of 255 bytes, including LF. The gate rejects NUL
and CR bytes across the passwd stream because libc's record reader retains
or misinterprets those bytes. Positive boundary and reordered-record controls,
plus malformed-record and password-policy controls, calibrate the gate.
These packaging checks leave successful physical login as a board claim.

The build and parallel-safe gate groups run with `bmake
-j"$(sh tools/online-cpus.sh)"`. The resolver reads the online count from
`getconf`, BSD `sysctl` or GNU `nproc`, in that order, and returns one when a
host exposes none; on Linux it then bounds the count by the process's
affinity mask and by the CPU quota of its cgroup or any ancestor, rounded
up (`check-mutant-pool`). On a 12-thread host the kernel goes from 8.07 s to 1.55 s
and the whole world from 136.94 s to 31.10 s.

The aggregate `check` target serializes its seven tiers through `.WAIT` while
each tier retains its internal parallelism. Cross composition cleans program
directories that host and QEMU suites use, so those tiers require disjoint
execution lifetimes. `check-build-failure` executes the aggregate dependency
rule with seven recording fixtures under `bmake -j8`, rejects a control with
the barriers removed, and checks that each failed tier blocks its successors.
Hosted firmware CI also invokes the tiers sequentially.

The tree is safe to build that way. Every kernel object is byte-identical
across a serial build and three parallel ones. Two parallel builds of the
world differ in 9 of 3736 artifacts and every one is a timestamp: seven
`.a` archives, whose per-member mtimes the tree's `ar` records with no
deterministic mode to suppress them, and `pdc`, whose y.tab.c prints
`__DATE__` and `__TIME__`. The 1286 library objects those archives wrap
are identical. A linked kernel is never byte-reproducible either way,
because conf/newvers.sh regenerates vers.c on every link.

The host tier gives every suite a target and an output directory. The libc
contracts run under one sub-make, so bmake sees shared formatter objects and
creates each object once. Keen gives the fixtures one target, each unchecked
size one target, and each checked size four ten-seed targets. Nineteen
uniqueness shards use private temporary files; Python orchestrates bounded C
processes while bmake owns the cross-shard concurrency. The board-build tier
gives each on-device program a target. These graphs accept the jobserver count
directly.

`check-libc-array-memory-line` executes the tree's `reallocarray()`, `memmem()`,
`getdelim()` and `getline()` implementations unconditionally at native width.
Native and ILP32 address and
undefined-behavior sanitizer variants remain separate execution-inventory
rows. `check-libc-array-memory-line-cross` compiles all four sources with the
strict Cortex-M0+ C17 profile, rejects a GNU-extension fixture, verifies one
archive member per interface, and compares consumer link maps against controls
that omit a member or link a helper object directly. The cross gate establishes
target compilation and archive selection; host execution establishes only the
exercised behavior on the recorded host widths. Neither gate supplies Renode or
physical-board evidence.
The root `check-cross` graph runs the array-memory composition gate after the
parallel cross-contract group because its consumer-map proof cleans and relinks
shared utility directories.

The complete 12-job maintained host tier takes 5.80 seconds on the measured
host. Tail's 2,016 subprocess cases remain serial inside their target because
the protocol shares ordered state; independent suites and Keen shards run
concurrently around it. The separately selected PDP-11/V6 test is outside the
maintained host tier.

The cross tier separates isolated contract directories from shared kernel and
assembler outputs. `.WAIT` orders the PICO, PICO_UART, SwapRAM, exec-spool and
flash-swap readers, then runs the assembler last because its link proof
rebuilds the full a.out libc. The a.out archive contract reads the production
archives and rejects absent or stale inputs; it no longer deletes and rebuilds
the global tools directory inside a gate. The workflow gives lint, host, cross,
qemu and board-build separate steps and deadlines, so a stalled contract names
its tier instead of occupying one opaque combined step. A 12-job warm cross
tier completes in 33.52 seconds and the nine-program board-build tier completes
in 0.23 seconds on the measured 12-thread x86-64 host.

The `-j` failures were descriptor-lifetime defects rather than data races.
bmake advertises its jobserver as `-j N -J fd,fd` in `MAKEFLAGS`. GNU make
does not implement `-J`, and Python or shell process boundaries may close the
advertised descriptors before a nested bmake starts. `check-swapram-evac`,
the warning-policy subprocesses, the assembler's detached libc builds, the
UFS prototype verifier and the elf2aout layout verifier therefore clear
`MAKEFLAGS` and `MFLAGS` only at those boundaries. Ordinary recursive bmake
recipes retain the live jobserver.

`.github/workflows/firmware.yml` runs the tiers after the warning-free
build; `host.yml` owns the gizmobsd-host package and packages it on
three platforms. The caller supplies `PYTHON`; CI resolves one interpreter,
writes its path to the job environment, and every sub-make inherits that
identity.

### Required execution and optional local variants

`firmware/posix-sh` owns `check-ilp32-execution`. The job provisions
gcc-multilib, runs the existing libc host aggregate, kernel ILP32 aggregate,
shell conformance, dd, umount, backgammon, libc sysctl, and textbox suites.
The textbox suite includes the separately compiled `getline_test32`.
The libc ANSI ILP32 variant links the tree's own stream table. The detached
recipe aggregate creates a fresh receipt directory, runs `check-kernel` before
`check-kernel-ilp32` with a `.WAIT` boundary, and records the native credential
and rwuio sanitizers, the native file-owner sanitizer, and target-width kernel
callers in that one execution set. The ordering prevents the two kernel
targets from sharing mutable test products.

`tools/test-execution-inventory.json` enumerates executable variants, their
compiler width, capability condition, build prerequisites, recipe, recursive
make target, aliases, and owning job. `.PHONY` entries are declarations,
excluded from execution edges. The inventory covers conditional ILP32 tests
and their libc native, sanitizer, and negative-control companions. Other
host gates retain their documented owners. Smaller C's differential `fuzz`
target is an explicitly optional investigation requiring cross artifacts,
qemu-arm and a 32-bit reference compiler; its prerequisite `test` does not
execute the fuzz recipe. The inventory regression requires each variant's root
target or one recorded alias to be reachable from the detached aggregate and
therefore rejects a required recipe that the aggregate cannot invoke.

The outcomes describe execution, separately from root-target reachability:

| outcome | meaning |
| --- | --- |
| PASS | The executable ran and returned the contract's expected status. Negative controls must return exactly their recorded rejection status. |
| FAIL | The executable ran and rejected the expected result. |
| SKIP | An explicitly optional local variant could not execute. |
| ERROR | Required execution could not be established, including a missing runtime, executable, or receipt. |

`tools/compiler-probe.sh` compiles width assertions and executes the output;
successful linking alone cannot admit a variant. The same probe runs with
the sanitizer flags for each conditional sanitizer. Local suite targets may
skip unavailable variants. `REQUIRE_ILP32=yes` makes their ILP32 skips fail;
the designated aggregate also sets `TEST_EXECUTION_REQUIRED=yes`, requiring
the native sanitizer companions. Capability failure never supplies a PASS.
Undefined-behavior sanitizer diagnostics terminate the required sanitized
executables through `-fno-sanitize-recover=all`.

The recorder surrounds each executable recipe with its actual command,
working directory, executable SHA-256, compiler-width class, expected and
observed exit statuses, and owner. Shell harness records name the script and
the built subject. The aggregate creates a fresh private receipt directory,
then compares observed receipts with the full inventory even when make
fails. A target that returns zero while omitting a required invocation
produces ERROR. These records establish execution of the reviewed harness;
the harness assertions and calibration establish the behavior exercised.
The detached make clears inherited jobserver flags and receives the caller's
command-line variable assignments explicitly, preserving compiler overrides
with arguments. Required execution flags and the private receipt directory
override caller values at that boundary.

Each executable variant runs in a separate process group with a 600-second
deadline. The detached recursive make runs in its own process group with a
3600-second deadline. Expiration sends SIGTERM to the complete group, waits one
second, sends SIGKILL to remaining processes, and records status 124,
`hard_timeout` and the configured deadline. Command-line
`--timeout-seconds` overrides support bounded calibration and exceptional
host sizing; every production invocation retains a positive deadline. A
SIGINT or SIGTERM received by an execution supervisor first terminates its
owned group and records the signal result. That propagation lets an enclosing
aggregate terminate variant groups that deliberately use separate sessions.
A top-level executable supervisor creates a private ownership receipt for its
process tree. Nested supervisors reserve each launch in that receipt before
creating a detached group and replace the reservation with the group identifier
after launch. Expiration sends SIGTERM to every registered group together,
discovers groups registered during cleanup, then sends SIGKILL to every survivor
within the same bounded cleanup interval. A live group or unresolved launch
reservation produces `cleanup_incomplete`; scheduler latency between nested
signal handlers cannot turn an orphaned group into an ordinary timeout verdict.
Nested supervisors retain smaller direct-child cleanup allowances, but the
top-level tree cleanup does not depend on each child finishing before its parent
escalates. A calibrated resistant-leaf fixture delays the innermost supervisor
past the former response reserve and requires every owned process group to be
absent before the outer supervisor returns.
A successful direct child that leaves an owned descendant also triggers group
cleanup before the supervisor publishes PASS.
A mutation or case harness that needs a child in its own session (the dc and bc
cases, the heatshrink decoder mutants and the printf `%g` and `HUGE_VAL`
mutants) launches it through `run_owned` of `tools/test_execution.py`, which
passes redirections to `run_bounded`, turns a received SIGINT or SIGTERM into
`SystemExit` after the group stops, and fails on `cleanup_incomplete`.
`HarnessLaunchOwnershipTest` in `tools/test_execution_test.py` terminates a
driver of each harness with SIGTERM and requires the child group to be absent,
and shows that a bare detached `Popen` leaves the group running.

Run the same required aggregate locally with a caller-selected interpreter:

```sh
: "${PYTHON:?set PYTHON to the intended interpreter}"
export PYTHON
bmake MACHINE=rp2040 check-test-execution
bmake MACHINE=rp2040 check-ilp32-execution \
    TEST_EXECUTION_REPORT=/tmp/ilp32-execution.json
```

CI retains `ilp32-execution.json` as the `ilp32-execution` artifact, including
failed invocations. The report identifies the source revision, inventory
hash, tracked-diff hash and modification flag. Each executable record also
identifies the tested binary by hash. Compile failures leave an ERROR row
for each unexecuted required variant; the build log carries the diagnostic.
Receipt and probe directories are private to each invocation. Compiled
suite products belong to the checkout, so independent aggregates use
separate worktrees; one aggregate may schedule its prerequisite graph in
parallel, as the existing host tier does.

The retained-report sanitizer accepts the exact historical receipt schema as
transformation version 1 and the current deadline fields as transformation
version 2. Version 2 retains `termination` and `timeout_seconds`; both the
aggregate and every successful receipt must use the same schema and carry a
positive finite deadline with a completed termination state.

`check-test-execution` calibrates successful and rejecting processes, exact
negative-control status, optional and required capability branches, missing
executables, width mismatch, duplicate receipts, missing receipts, a successful aggregate with an empty execution set, compiler output that cannot
run, per-variant and detached-aggregate timeout receipts with descendant
cleanup, nested supervisor interruption, successful-parent descendant cleanup,
command-line override forwarding, the stdio header probe's compiler
argument boundary, and the real backgammon Makefile's optional/required split. Host
execution proves the exercised host conditions. Cross, emulator and board
results retain their separate meanings.

Windows appears in `host.yml` and nowhere else. The firmware tiers want
bmake, an arm-none-eabi cross toolchain and a POSIX sh userland to test,
so the platform that runs them on a Windows machine is WSL, which is the
Ubuntu job already. What Windows does carry on its own is the
gizmobsd-host package: the pytest matrix runs there, and a separate job
builds the PyInstaller executables that talk to a board over USB.

## Lint

`tools/check-lint.sh` runs shellcheck at error severity over every
tracked `*.sh` file and every tracked file whose first line is a sh
shebang (share/man/makewhatis.sed carries one and is a sed script, so
it is excluded by name), then ruff over every tracked Python file.
`.shellcheckrc` declares sh for the board scripts that lack a shebang
(usr.bin/true, false, nohup, lorder, unixbench). `ruff.toml` at the top
of the tree selects E, F, W, B, UP and I at line length 100; the host
package's pyproject.toml carries the same rules for its own directory.

## Compiler warning policy

The RP2040 config template and its tracked PICO/PICO_UART Makefiles use
`-Wall -Wextra -Wundef -Werror`. The host kernel-source harness uses the
same warning groups, with its existing host-compiler compatibility
exceptions. The other ports' kernel templates still select their own
warning groups.

`-Wundef` is in the set because C17 6.10.1 replaces an undefined
identifier in `#if` with 0, so `#if BYTE_ORDER == BIG_ENDIAN` is true on
a little-endian target wherever `<sys/endian.h>` is out of scope, and
nothing else in the compiler reports it. `sys/sys/endian.h` and
`<machine/endian.h>` define `_BYTE_ORDER`, the BSD and POSIX names, and
the `htobe`/`htole`/`be16toh`/`le16toh` conversions, and
`<machine/machparam.h>` includes them beside the legacy `LITTLE`, `BIG`,
`PDP` and `ENDIAN` names.

`share/mk/warnings.mk` defines `WARNERR` from `WARNLEVEL`: the default
level, `full`, is `-Wall -Wextra -Wundef -Werror`, and `legacy` is
`-Werror` alone, so only the groups a Makefile's own CFLAGS name are
fatal there.
A leaf Makefile assigns `WARNLEVEL=legacy` before it includes sys.mk,
because sys.mk composes `CC` at include time and a later assignment arrives after the selection; the two comment lines above the assignment state the
number of distinct sites `tools/warning-census.sh` measured in that
directory, so `git grep WARNLEVEL` is the ledger of what remains open.
`share/mk/sys.mk` and `tools/Makefile.inc` put `WARNERR` on the compiler
command rather than in `CFLAGS`: several leaf Makefiles replace
`CFLAGS`, including on a command-line optimization override. Host-only
`CC` replacements and host build generators carry the same policy.
`docs/research/warning-census.md` records the measurement behind the
split: 100 of the 241 leaf directories build at the full level and 141
at legacy.

`check-warning-policy-host` belongs to the host tier and
`check-warning-policy-cross` to the cross tier. They compile clean
controls and require a deliberately emitted warning to fail using the
evaluated commands of representative tools, shared target rules and
CFLAGS-replacing leaves. Each shared route is checked again with
`CFLAGS=-O0`. The full-level cross routes, bin/echo, bin/sh,
usr.bin/smlrc and lib/libc, must reject separate `-Wall`, `-Wextra` and
`-Wundef` probes; the `-Wundef` probe compares an undefined `BYTE_ORDER`
against an undefined `BIG_ENDIAN`, and the route must first compile the
same comparison with `<sys/endian.h>` included, where the big-endian
branch holds `#error`, to an object, which proves the header is on the
route's include path and selects little-endian. The legacy route,
usr.bin/uucp, must reject the fatal probe and compile the `-Wextra`
probe to an object, which proves the declaration reached `CC`. The host
tier reads every tracked Makefile and fails a `WARNLEVEL` assignment
that follows its sys.mk include or names a level warnings.mk does not
accept. PICO and PICO_UART must reject separate `-Wall`, `-Wextra`,
`-Wshadow`, `-Wundef` and `-Wformat=2` probes and compile the endian
control, and their warning assignments must agree with the config
template. A separate control removes each added warning family and must
make its probe pass.
The cross tier also compiles each route with the
override `tools/warning-census.sh` uses, `WARNERR=-Wall -Wextra
-Wno-error`, and requires the `-Wall` and `-Wextra` probes to raise their
diagnostics and still produce an object: that is what makes the census a
measurement of every compile the policy governs, including the
CFLAGS-replacing leaves, rather than of the compiles COPTS happens to
reach. A missing compiler or a broken clean control fails;
it is not mistaken for successful warning rejection. The tests compile
objects in temporary directories and neither link nor access a board.

The CI build-log assertion remains useful for diagnostics from generators
and linkers outside the C compiler's warning policy. It is not a substitute
for enabling warning groups. These gates do not prohibit deliberate
command-line replacement of `CC`, `CWARNFLAGS`, or `WARNERR`, or an
explicit `-Wno-*` override; such overrides are not a validated build.

Validate warning-policy changes from clean objects. The inherited userland
Makefiles do not track compiler flags as object dependencies:

```
bmake MACHINE=rp2040 cleanall
bmake MACHINE=rp2040 build
bmake MACHINE=rp2040 check-warning-policy-host check-warning-policy-cross
bmake MACHINE=rp2040 check-kernel check-config-makefile
```

## Host tier

Each gate compiles the tree's own source for the host, with `-Wall
-Wextra -Werror`, around a model of what the board supplies.

### The pull-request set and the nightly run

A push to `main` runs one job, `rp2040 kernel, flash image and gates`, with a
fixed short set: the warning-free build of the kernels and the userland,
`check-kernel-headroom` and `check-dump-writer-link`, the flash image,
`check-uf2-images`, `check-lint`, `check-changed-comments`,
`check-changed-text` and `check-renode`, which boots the PICO_UART kernel on
the flash image, logs in and runs its probes. A pull request runs the same
job with the part of that set that takes seconds: after the toolchain install,
`check-lint`, `check-changed-comments` and `check-changed-text`, about a
minute in all. The build, the headroom and flash gates and the Renode boot,
about nine minutes together, run when the merge reaches `main`, so the local
gates over the changed files, `logged-build` among them, carry what a pull
request changes. Branch protection on `main` requires the job by name, so a
pull request keeps that name. The set is the same for every change, so it
skips selection; a newer push to a pull request or to `main` cancels the run
in progress there.

Every job of `firmware.yml` runs on a self-hosted runner in an Ubuntu 24.04
container, so the workflow's apt steps install the compiler a hosted
`ubuntu-24.04` runner did (arm-none-eabi-gcc 13.2.1). The `renode` job takes
the runner labeled `gizmo-renode` and every other job the runner labeled
`gizmo-ubuntu-24.04`. The two sit on different hosts: on the second one's
host the UART0 boot needed more than 1,260 s against its 840 s limit (267 s
on a hosted runner), at about 28 processor-seconds per virtual second where
the first one's host spends about 9. Each runner runs one job at a time, so
the jobs of a full run queue in turn on theirs, and each starts a job with
the container's home directory and /opt/renode emptied, as a hosted machine
would. The repository setting that holds workflows from every outside
contributor for approval stays on, and the required job skips a pull request
whose head is in another repository; GitHub reports that skip as a pass, so
such a change is run from a branch of this repository before it merges.

The weekly schedule (Sundays, 09:17 UTC), which checks out `main`, and a manual dispatch, which
checks out the ref it is given, run every tier of that job (host, cross, qemu, board-build, the other Renode tiers,
`check-clean-residue`) and every other job: the STM32 build, the required ILP32 execution and `check-flash-id`. A scheduled run that
fails reports through `tools/report-nightly-failure.sh`: it opens the issue
"Nightly gates failed", or adds a comment to the open one, with the failed
jobs and steps and the merges since the last scheduled run that passed, and
a later passing run closes the issue. A defect in a tier outside the short
set therefore reaches `main` and is found within a week, or sooner by a manual
dispatch before a risky merge, and a defect in a step
a pull request skips reaches `main` and is reported by the push run within
minutes; the gates that read a changed file are run locally before the merge
(`bmake MACHINE=rp2040 <gate>` after `logged-build`).

Measured on the GitHub ubuntu-24.04 runner (4 cores) before the short set,
the whole job took 33 minutes on average over two days of runs and 44 on
the slowest: the host tier 769 s, the six Renode tiers 1,106 s, the cross
tier 325 s, the qemu tier 99 s and the build 98 s.

| gate | proves |
| --- | --- |
| `check-ls-format` | Host program tier (`check-host`). Compile the production permission renderer and account-name caches under strict C17. Compare the nine permission bytes and the returned pointer against 12,288 cases. Exercise account names longer than the display width, cache hits, absent IDs and colliding IDs. Require a sticky-bit decoder mutation and an eight-byte truncation mutation to fail their respective checks. |
| `check-calendar-rules` | Host program tier (`HOST_PROGRAM_GATES`). `tests/calendar_rules/check.py` cuts `leapyear()` and `fmttime()` out of `bin/date2/date.c` (shipped as `/bin/date`), `date_string()` out of `usr.bin/basic/basic.c` and `ttoa()` out of `usr.bin/chpass/util.c`, compiles them on the host with the `isleap` and `TM_YEAR_BASE` definitions of `include/tzfile.h`, and requires February's length (`%t`) and the leap flag (`%L`) to follow the Gregorian rule for 1900, 2000, 2023, 2024, 2100, 2104 and 2400 in both programs, and `ttoa()` to print "June 15, 2026" and "December 31, 1999" under `TZ=UTC0`. `--selftest` restores a divisible-by-4 rule in `date`'s helper and at each of its two call sites, in `basic` and in `tzfile.h`, and chpass's "19" year prefix, and each mutant must fail on its named row; the sources before the fix fail on 1900, 2100 and "19126". The functions run with a fixed `struct tm`, not the board clock, and the remaining `date` code paths are outside the check. |
| `check-board-descriptor` | The production `board.c` compiles unchanged with strict C17 host warnings and accepts a valid PicoCalc descriptor while a short length, unknown board with a valid checksum, bare Pico paired with the panel console, CRC mismatch, erased-flash bytes, bad magic and unknown version each select the bare-Pico USB fallback. The production `mkboarduf2.py` self-test accepts one descriptor block, rejects zero and two, and preserves every byte outside the 16-byte descriptor; a block counts only when its magic, version, length and CRC all match, so the magic in a literal pool of kernel text, unaligned or at a block start, is passed over. A round trip over the built `PICOCALC/unix.uf2`, which compiles the PicoCalc descriptor like every kernel with the picocalc device, rewrites it to the bare-Pico descriptor, requires exactly one UF2 block to change and checks the complete patched descriptor; the same round trip over `PICO/unix.uf2`, which already carries the bare-Pico descriptor, leaves every byte unchanged and exits 1. Three warning-clean source mutants that skip the CRC, accept an unknown board and patch a second matching block must fail their named oracle. The gate establishes host behavior and built-image byte identity; the orchestrator's physical-board run remains separate evidence. |
| `check-uf2-validator` | `tools/check_rp2040_uf2.py --self-test` accepts a valid two-block RP2040 UF2 image and rejects one mutation each of the start magic, end magic, family flag, family ID, payload size, block number, block total and address. `check-uf2-images` applies the same parser to each `sys/arch/rp2040/compile/<config>/unix.uf2` that `MACHINE_KERNEL_CONFIGS` names (PICO, PICO_DIAG, PICO_UART, PICOCALC, PICOCALC_LEAN and PICOCALC_LEAN_DIAG), each of which must be contiguous inside `[0x10000000, 0x10020000)`, and `distrib/rp2040/flash.uf2`, which must cover `[0x10020000, 0x101a0000)` exactly; it prints each image's blocks, interval and SHA-256. Both establish container structure, not the bytes the boot ROM programs or executes. |
| `check-kernel-headroom-validator`, `check-kernel-headroom` | `tools/check_kernel_headroom.py --self-test` parses the `FLASH` entry of the MEMORY block (`128K - 256` is 130,816 bytes), computes the image end as the highest `PT_LOAD` load address plus file size inside the region, and accepts and rejects synthetic ELF images at headroom equal to the margin and one byte below it, at exact fill, at overflow, with a RAM segment and a below-origin `.boot2` segment that must not count, with segments in any order, and for a missing region, a duplicate region, an unsupported expression, a bad magic, an ELF64 file, a big-endian file, a non-ARM file, an absent or truncated program header table and an image with no flash segment. `check-kernel-headroom` then measures the `unix.elf` of every kernel `MACHINE_KERNEL_CONFIGS` names, fails any kernel whose headroom is below the margin (1,024 bytes by default, `KERNEL_HEADROOM_MARGIN` overrides it) and runs a control: a margin of 1,000,000 bytes against the PICO kernel must exit 1. The margin is 1.7 times the 592-byte difference that GCC 13.2 and GCC 16.2 produce for the `-Os` PicoCalc kernel with PSRAM and `/dev/lcdgfx`. `ld` bounds `.text` and `.data` by `FLASH` but not the `.ramfunc` initializers, whose `AT()` expression in `kern.ldscript` names an address rather than a region, so a kernel can link with that load image past the region end; the measured span includes it. The gate establishes the room left under the toolchain of the job that runs it, in the Linux `rp2040` job of `firmware.yml` directly after the kernel build. Calibration on linked kernels: the GCC 13.2 `-O` PicoCalc kernel with PSRAM built with `/dev/lcdgfx` (headroom -168 bytes, accepted by `ld`) exits 1, and the same sources at `-Os` (16,948 bytes) exit 0. It measures bytes without executing code. |
| `check-hot-layout-validator`, `check-hot-layout` | `tools/check_hot_layout.py --self-test` parses the hot block of a linker script and accepts a synthetic image whose span holds every listed symbol, then rejects one image each with a listed function outside the span, a listed table outside it, a span one line longer than the 8,192-byte way, a span start off an 8-byte line, no span bounds, a `.constprop` clone, a nested `.isra.0.constprop.0` clone or a `.cold` part of a listed function outside the span or in RAM, a listed line one way above another, a listed function linked in RAM, one in the uncached XIP alias, one without a size, a second `__hot_start`, bounds outside cached XIP and no listed symbol linked; a listed name absent from one kernel is reported and passes, one absent from both of two kernels fails, a single kernel reports that the all-kernel check was not made, and a listed clone section is checked like any other; a linker script without the block, one that defines the bounds twice or holds a statement the checker cannot read, an input that is not ELF, and images with passing symbols whose ELF machine is x86-64 or whose type is relocatable exit 2. `check-hot-layout` then reads the `unix.elf` of every kernel in `MACHINE_KERNEL_CONFIGS` and runs a control: a 4,096-byte way must fail the PICO kernel with exit 1. Calibration on linked kernels (GCC 14.2.1): the hot-block kernels pass with spans of 6,264 to 6,520 bytes, and the kernels linked before the block (stock, swap path at `-O2`, and the all `-Os` kernel with a 1,004-byte pad) exit 1. The requirement comes from the XIP cache geometry (datasheet 2.6.3.1-2.6.3.2) and the board measurements in `docs/research/rp2040-hot-path-layout.md`; the gate measures addresses without executing code, so a hot function the list omits stays outside its reach, and the two entries that name a whole input section rather than a symbol (`*locore.o(.text)` and the libgcc member `_thumb1_case_uqi.o`) are placed by the linker but not checked. |
| `check-dump-writer-link` | `tools/check_dump_writer_link.py` reads the symbol table of each kernel's `unix.elf` and requires PICOCALC, PICOCALC_LEAN and PICOCALC_LEAN_DIAG to define all three crash-dump writer symbols (`sddump` in `dev/sd.c`, `dump_write` in `rp2040/dump.c`, `dumpsys` in `rp2040/machdep.c`) and PICO, PICO_DIAG and PICO_UART to omit all three, the zero-cost rule of `sys/arch/rp2040/include/dump.h`; a control with the roles swapped (PICO required to link the writer, PICOCALC to lack it) must exit 1. It runs in the kernel headroom step of the Linux `rp2040` job. It reads symbols without executing code. |
| `check-kernel-buffer-alignment` | `tools/check_kernel_buffer_alignment.py` reads the symbol table of each kernel's `unix.elf` and requires `bufdata`, the buffer cache's memory, at a multiple of eight: file-system code reads structures out of it with word loads, a Cortex-M0+ faults on an unaligned one, and Renode permits it, so a kernel whose link put the array at an odd address booted in Renode and did not enumerate on the board (2026-11-18, bare Pico). A control requires four of `swap_exchange_sector`, a byte buffer the link places at an odd address, and must exit 1. It runs with `check-kernel-headroom` in the pull-request check. It proves the link address of the named symbol only; it does not find other buffers read through wider types. |
| `check-signal-traps` | Host tier (`HOST_GATES`: `check-host`). A POSIX shell resumes the script after a trap action for HUP, INT or TERM, so a single trap bound to EXIT and a signal lets a gate run on against its removed work directory. `tools/check-signal-traps.sh` rejects such a trap (`EXIT` or `0` beside `HUP`, `INT`, `TERM`, `QUIT` or a signal number) in every `.sh` file `git ls-files` lists (`--tracked`), less the exclusions the script names with their reasons: `usr.bin/lorder/lorder.sh`, the inherited 4.4BSD script, ends its combined action in `exit`, so a signal ends it. A tree without `.git` reports skip; a missing `git` reports not run and fails, and a checkout `git` cannot read, a failed or empty listing and an exclusion that names an untracked script fail. It tokenizes each file with shell quoting (quotes spanning lines, backslash continuation, a comment that starts a token) and reads the operands of each command whose first word is `trap`, so a trailing comment, a following command after `;`, `&` or `&&`, a brace group or subshell, a redirection, a quoted `#` and signal names inside the action do not change the verdict. Each condition operand is resolved as POSIX sh resolves it: quotes removed, case folded, the `SIG` prefix dropped, `0` (any run of zeros) read as EXIT, any other number, any signal name and `RTMIN`/`RTMAX` offsets read as a signal, so EXIT beside any signal is combined; `ERR`, `DEBUG` and an unexpanded variable are not signals. A reset (`trap - ...`), a first operand that is an unsigned integer (every operand then resets) and split traps pass. `--selftest` first checks the scan against 38 known-bad and 20 known-good command forms, one per spelling (a mutant that drops quote removal, case folding, the prefix, the `0` form, the numeric form, the full signal list, the real-time form, the integer reset, the quoted command name or the quoted action word each fails it), then runs the conforming and the combined fixture under SIGTERM: the conforming one must exit 143 with its work directory removed and its completion marker unwritten, the combined one must resume and write the marker; a conforming run to completion exits 0 with its directory removed. Through a `git` shim the selftest also requires `--tracked` to pass a conforming listing and to fail a listing with a combined trap, a stale exclusion an empty listing and a checkout `git` cannot read, and to report skip outside a checkout. The selftest body runs in a fresh `TMPDIR` that must be empty afterward, after a normal exit and after SIGTERM mid-run (exit 143), and its cleanup deletes files then directories without a recursive delete. The scan reads source text without running any gate. |
| `check-alloc-results` | Host tier (`HOST_GATES`). `tools/alloc-sites.txt` pins each reviewed allocation site of the C files `ALLOC_RESULT_SOURCES` names (`ls`, `ed` and the `awk` sources): a block names the file and why its NULL handling holds, and carries the exact source text of the allocation and that handling. `tools/check_alloc_results.py` collapses white space runs and requires every block's text to occur exactly once in its file and every mention of an allocator (`malloc`, `calloc`, `realloc`, `reallocf`, `reallocarray`, `strdup`, `strndup`, `aligned_alloc`, `posix_memalign`, `valloc`, `alloca`; in code, comments or directives) to lie inside a pinned text, so a new or edited allocation fails until a reviewer reads its NULL handling and pins it. `--selftest` accepts the reviewed text and the same text re-indented, and rejects an unreviewed allocation, an unpinned `alloca`, an edited reviewed site, the reviewed text twice, an allocator named in a comment, a pin for an unscanned file, a pin whose text lacks an allocator call and a pin without a reason. On the sources before the fix the five repaired sites fail (`ls.c` 240 and 274, `ed.c` 212, `run.c` 336 and 544); the tree's 19 mentions in 17 pinned sites pass. The check judges no C semantics: the verdict rests on the review recorded in each pin and on the text staying as reviewed. |
| `check-panic-codes` | Host tier (`HOST_GATES`). `tools/check_panic_codes.py` reads every `panic("...")` call in `sys/kern`, `sys/dev`, `sys/fs`, `sys/ufs`, `sys/sys`, `sys/arch/rp2040`, `sys/libkern` and `sys/net` (comments removed, `test` directories skipped) and holds it to `sys/arch/rp2040/doc/PANICS.md`: each code (`K`, `D` or `R` by directory, two digits) occurs at one call site whose file and enclosing function its row names; each row's code occurs in the sources; every other panic literal is a row of the verbatim list with that file and function, one for one. `--selftest` accepts a conforming fixture tree and rejects nine known-bad ones (an uncoded sentence, a code without a row, a code at two sites, a code in another function, a stale verbatim row, a verbatim sentence twice, a row without its site, a row outside its directory, a malformed code); the sources before the codes fail with 182 disagreements. The check compares text: it compiles nothing, and the enclosing function is the last definition that starts at the left margin before the call. |
| `check-signal-trace` | Host tier (`HOST_GATES`). `tools/check_signal_trace.py` reads `sys/arch/rp2040/rp2040/sig_machdep.c` and requires a `SYSTRACE_ON(SYSTRACE_SIGNAL)` record within eight lines above the `fatalsig(SIGILL)` rejection in `sendsig()`, a record in `sigreturn_reject()`, and no assignment of `u.u_error` other than `EJUSTRETURN` in `sigreturn()` outside that helper. Before it reads the source it accepts a conforming text and rejects eight defective ones (a `sendsig()` without its record, one whose record sits in a comment, one whose trace does not print, a rejection by another signal, a `sigreturn_reject()` without its record or without its `u.u_error` store, a direct `u.u_error` assignment in `sigreturn()` and the same split over two lines). Comments are blanked before the scan. It reads text and does not execute the signal path. |
| `check-nightly-report` | `tools/report_nightly_failure_test.sh` feeds job documents in the GitHub REST shape to `tools/report-nightly-failure.sh --failed` and compares the printed list: a passing run, a skipped job and a neutral job print an empty list, and a job that ended any other way (failed, timed out, cancelled, failed to start) prints its name and its steps that ended the same way, across two pages of jobs. A filter that counts only `failure` fails three of the cases. The gate reads fixed documents with `jq`; the issue calls to GitHub run only in the scheduled workflow. |
| `check-mutant-pool` | `tools/mutant_pool_test.py` drives `tools/mutant_pool.py`, which the fourfall, puzzlebox and calc mutant runners share, with a recording check: results return in list order, items run concurrently up to `MUTANT_JOBS`, a timing mutant named serial runs after the pool drains with no other check alive, and `MUTANT_JOBS=1` runs one check at a time. A known-bad pool that schedules the serial items with the rest lets one overlap four others and fails. On the 4-worker setting the CI runner gets, fourfall's play mutants take 77 s instead of 228 s, calc's mutants 69 s instead of 144 s and puzzlebox's play mutants 22 s instead of 84 s on a 12-thread host, with every mutant still rejected. `tools/available_cpus_test.py` holds the pool's default size (`tools/available_cpus.py`, which `mutant_pool.workers()` must equal with `MUTANT_JOBS` unset) and make's `-j` (`tools/online-cpus.sh`) to fixture `/proc/self` and cgroup trees, with the online count and affinity injected so every verdict holds on any host: a quota on the process's cgroup, a tighter one on an ancestor, one on an ancestor only, a fractional quota rounded up, cgroup v1 under each mount name, beside an empty sibling and on an ancestor, a hybrid host's v1 line beside a v2 line under `unified/`, a v2-only host whose root holds a sibling cgroup named `unified` with a tighter quota, `max`, malformed files, and an affinity list with ranges. Mutants that skip ancestors, round down or take the first quota (in each language), drop the hybrid `unified/` mount or walk `unified/` on a v2-only host (in each language), drop a v1 mount name or loosen the `cpu.max` pattern (shell) must fail, and on the host the two counters must agree and print 1 under `taskset` pinned to the lowest CPU of the process's affinity mask, where a Python counter that ignores affinity must not. |
| `check-clifford-t` | Host tier (`HOST_GATES`: `check-host`), pure Python on the standard library. `tools/exact_clifford_t_2q_test.py` drives `tools/exact_clifford_t_2q.py`, an integer-only two-qubit Clifford+T statevector whose amplitudes are `(a + b*w + c*w**2 + d*w**3) / sqrt(2)**k` over `Z[w]`, `w = exp(i*pi/4)`, with one shared `k`. It compares 1500 seeded random circuits of 1 to 39 gates with an independent complex-float reference to 1e-12 per amplitude and requires each exact state to sum to probability 1 in integer arithmetic. Exact cases cover the Bell pair (1/2, 0, 0, 1/2), H T H on `|0>` giving (2 + sqrt(2)) / 4, and `T**8` and `H H` returning `|00>` with scale 0. The exact states of qubit 0, closed under H and S, reproduce the Matsumoto-Amano count `192 * (3 * 2**n - 2)` of one-qubit unitaries with at most n T gates for n = 0 to 5 (arXiv 0806.3834), which also holds the shared-scale reduction to one canonical form per unitary. Three mutants must fail: `NoReduceState` (the scale never reduces, so the closure grows without bound and the bounded search stops one key past the expected count), `TAsSState` (T replaced by S changes the count and the H T H probability) and `NoScaleHadamard` (a Hadamard without its `1/sqrt(2)` scale trips the exact norm check in every random circuit that holds one). Ten 1000-gate random circuits keep every amplitude coefficient within 31 bits. The gate claims exact `Z[w]` arithmetic against a float reference, the exact norm and the counts, and nothing about target execution: no board, Renode or qemu run uses the module. |
| `check-cliffordt` | Host tier (`HOST_GATES`), a host C compiler and pure Python. `tests/cliffordt/cliffordt_test.py` builds `usr.bin/cliffordt/cliffordt.c` with `-std=c17 -Wall -Wextra -Werror` and compares it with `tools/exact_clifford_t_2q.py` state for state: every gate from each of the four basis states, fixed circuits with known results (Bell pair, H T H, `T**8`, `H H`), 2000 seeded circuits of 1 to 40 gates over every intermediate state and the final probabilities, an `h`/`t` chain that reaches the denominator exponent bound of 60 and crosses it, and the refusal of unknown gates, bad qubit indices and a word on standard input that holds a NUL byte. The oracle does not have Y, so the test composes it as S X S^-1 and holds that to the matrix. Seven mutants must each fail first at the check named for it: T as `w**2`, a dropped sign in Y and swapped CNOT operands (`single`), a skipped normalization (`known`), and the bound one too high and one too low (`bound`). The gate claims the host build against the oracle and nothing about target execution. |
| `check-agent-instructions` | The repository has regular canonical and generated compatibility files; `.claude` is an actual directory, `.claude/CLAUDE.md` is byte-identical to `AGENTS.md`, and the canonical policy has literal references instead of active imports. Calibration exercises drift, malformed, cyclic, escaping and private-home imports, parent and file modes, staged/unstaged inversions and Git infrastructure errors. The gate verifies the chosen two-file contract, not actual client instruction loading. |
| `check-battlestar-generation` | A three-job bmake fixture reproduces overlapping recipes when four side-effect outputs share one unordered generator, then proves that the production `.ORDER` declaration reduces the fixture to one invocation. A clean RP2040 integration build separately compiles the generated sources with warnings as errors. The gate validates build-graph serialization; it does not validate Battlestar gameplay or the external message text. |
| `check-comment-hygiene`, `check-changed-comments` | The calibration gate exercises complete-file C comment recognition, selected-snapshot reads and changed-comment attribution. The enforcement gate compares explicit immutable commits and rejects four narrow forms of development narration in changed `.c` and `.h` comments, and a `<verb> no|none|nothing` phrase (CH005, `tools/determiner_negation.py`) that a file's comment groups (block comments, and runs of line comments joined as `comment_groups()` joins them) hold more often after the change than before it, so an inherited comment kept, moved or reworded around inside its file passes; the report names a changed group holding the phrase and the lines of every group that holds it. The calibration adds a new phrase in a block comment and in line comments (also split across two of them), its positive rewrite with a bound (`no longer`) and a preposition (`with no`), an inherited phrase kept and moved, and copies added beside an inherited phrase. Linux firmware CI owns the immutable invocation; the Linux host tier owns calibration. |
| `check-text-hygiene`, `check-changed-text` | The calibration gate commits throwaway revisions and requires `tools/check_changed_text.py` to pass clean prose, a British word inside a code span or a double-quoted string, Markdown under `docs/research/copy-reviews` and a patch file's single-space context line, and to reject a British word in added prose (lower and capitalized), a trailing blank and a space before a tab. `tools/determiner_negation_test.py` first sorts fifteen known-bad lines (the wording #798 and #799 replaced, a title-case heading, a CRLF line break, a phrase after an inline triple-backtick span, a heading that wraps a bound, a phrase after a determiner that ends another match, a phrase between escaped backticks) and seventeen known-good ones (their replacements, bounds such as `no longer` and `no more than`, a preposition before `no`, code spans of any backtick run, quotations, block boundaries, hyphenated `no-op` and `dry-run no`), blanks a fenced block and a fence line with an info string inside it, and holds the whole-file count for moved, prepended, CRLF and reworded text; the throwaway revisions then require a new `<verb> no|none|nothing` phrase in Markdown prose to fail (TX003, also across a line break and as a second copy of an inherited phrase) and an inherited phrase kept, moved or rewritten, a code span, a fence, a bound and a copy review to pass. The enforcement gate compares the same explicit commits as `check-changed-comments` and rejects every `git diff --check` whitespace error outside `*.patch` and `*.diff` files, every word of its British-spelling list in added Markdown prose, and each determiner phrase a changed Markdown file holds more often at the head than at the base, listing every line that holds it. Linux firmware CI owns the enforcement; the host tier owns calibration. Both lists are finite: a spelling outside the British list passes, and a verb outside the phrase finder's closed list passes. The finder is lexical: a fence nested in a list or a quotation, a quotation that wraps or escapes its quote marks, and a table row without a leading pipe read as prose. `python3 tools/determiner_negation.py FILE...` prints the phrases of existing files, the worklist of the sweep the gate leaves to separate wording PRs. |
| `check-license-headers` | `tools/check_license_headers.py` reads the BSD 3-Clause conditions and the GizmoBSD year range from `NOTICE` section 1 and the year range from `etc/COPYRIGHT`, then checks every tracked file whose first 40 lines hold a `Copyright ... GizmoBSD` line: the line has the form `Copyright (c) YEARS GizmoBSD`, every year lies inside both ranges, and the conditions follow it word for word from "Redistribution and use" through "POSSIBILITY OF SUCH DAMAGE." Comment leaders, bullet or numbered list markers, wrapping and spacing are not words. `NOTICE` and `etc/COPYRIGHT` are the reference, and a file that mentions the holder in prose lacks such a line. `--selftest` passes eighteen good headers (six comment styles, three list-marker forms) and rejects a disclaimer cut at either point the tree once showed, a missing last word, a dropped clause, a changed clause, a reworded disclaimer, absent conditions, a year outside the range, a missing `(c)`, a holder suffix, an unreadable year list and a copyright line with no conditions; it rejects a reference `NOTICE` that lacks its last words, its GizmoBSD line, clause 3 or any conditions; and on throwaway Git repositories it rejects a tree with no header, names a truncated header alone and rejects a tree with no `NOTICE`. The live run fails with status 2 when the reference cannot be read or no header is found, so an empty population never passes. A file with no copyright line, or a new file that omits the header, is outside the population; the gate establishes agreement of existing headers with `NOTICE`, not presence. The host tier owns it. |
| `check-console-palette` | `tools/check_console_palette.py` reads the `lcd_palette` definition in `sys/arch/rp2040/dev/st7365p.c`, the xterm.js theme in `distrib/rp2040/host/src/gizmobsd_host/web.py` and the table copies in `tests/picocalc/lcdgfx_test.c` and `lcdgfx_ext_test.c`. The C reader rejects any trigraph (the tree builds as `gnu17`, which ignores them, and strict C17 reads them), splices lines, spells digraphs as their tokens, blanks comments and string and character literals, and requires exactly one definition at file scope, outside every preprocessor conditional, directive and macro (a `#define` or `#undef` of `lcd_palette` fails); the web reader parses `web.py` with `ast`, takes the `PAGE` f-string's JavaScript, blanks its comments and strings, and requires exactly one `new Terminal(` call whose options object holds exactly one `theme` object; both fail with CP001 on any other token than decimal RGB triples or quoted hex colors, a repeated or unknown key, or a missing ANSI key. Both readers are lexical: they leave syntax errors after the table to the compiler and the browser, and a table generated at build time is outside them. The gate requires the sources to agree entry for entry, with the theme's background equal to entry 0 and its foreground equal to entry 7 (CP002, CP003), and then measures the colors the panel shows: an entry that is not a fixed point of the `pal565` truncation and RGB565 widening fails (CP004), and CP005 to CP010 run on the panel model of the gate's `shown()`, which stores six bits per channel with the low bit of red and blue clear (the PICOCALC.md measurement; white is 62, 63, 62 of 63) and takes code 63 as full scale, so the code scaled by 255/63 is the value shown (white shows as 251, 255, 251); the gate evaluates the scaling twice, as bit replication and as rounding to the nearest integer, which differ on table entries 1, 3, 9, 11, 13 and 14, and both must pass; the storage is measured and the full-scale mapping and the code-to-light transfer are assumptions; colors 1-8 must stay 0.08 apart and colors 9-15 0.10 apart in Oklab under normal vision, protanopia, deuteranopia and tritanopia simulation (Machado 2009, severity 1.0, on linear sRGB; CP005); every color but black needs 5:1 contrast on black (CP006); each bold variant of 1-6 must be 0.05 to 0.09 lighter in Oklab L (CP007); entry 0 is black and entry 15 is white as listed, and entry 8 has Oklab chroma of at most 0.01, because SGR 90 stands for dim text in `coil`, `fourfall` and the `lcdterm_test` gray check (CP008); green must be at least 2.5 times as luminous as red (CP009); and entry 15 must be at least 0.08 lighter in Oklab L than entry 7, because bold default text maps color 7 to 15 on the LCD (CP010; xterm.js keeps the default foreground for bold default text and marks it by weight). `--selftest` requires the exact rule set of each of its 79 cases: the accepted table, also written without whitespace or with digraphs, passes; the first branch table fails CP004, CP005, CP006, CP008 and CP010 and the table before the color-vision palette fails CP004 to CP007; one on-grid mutant per rule CP004 to CP010 fails that rule alone, and pairs of colors that fall between a relaxed bound and the stated one under each of the protanopia, deuteranopia and tritanopia views, in the ranges 1-8 and 9-15 and with entries 8 and 15, a pair short only under the clear-low-bit storage, bold lifts at both bounds and at entry 14, a non-black entry 0 and a non-white entry 15 each alone, and a web background other than entry 0 pin the bounds, views, ranges and checks that `check-console-palette-mutants` enumerates (no table changed in one entry fails only under normal vision, so the normal view is pinned by a direct check of `min_separation`); a swapped web pair, a black web foreground and a stale fixture fail CP002 and CP003; and CP001 rejects nineteen C inputs (no table, a token inside the initializer, `#if 0`, an inactive `#else`, a `#if` spelled with a line splice, a disabled table beside an active old one, a table only inside a macro or disabled by `#if 0` behind the digraph hash `%:`, a table only inside a macro, a renamed symbol, a duplicate split by a line splice or hidden by comment or slash characters inside strings, function scope (also in digraph braces), a trigraph, non-ASCII digits, a component over 255, a commented-out table) and twelve web inputs (no theme, an empty theme, a token inside the theme, unquoted colors, a theme inside a JavaScript string, an unused object, a block comment, comment markers inside strings, a second `new Terminal`, a repeated key, a Python comment, a syntax error); a good table or theme inside a comment beside an active old one fails on the old one; and a missing or non-UTF-8 source makes `load_sources` raise, which the live run reports as status 2. The live run exits 1 on a finding. The measurement bounds the palette on the panel model above; its unmeasured elements are the full-scale mapping and the transfer from six-bit code to light, which the gate takes as the sRGB curve, and the tritan margin is thin (0.0813 under replication and 0.0800 under rounding against 0.08; zero-fill arithmetic would read 0.0798 and 4.98:1, a model this panel does not match). It does not measure the physical panel, whose inversion, BGR order and gamma are separate. The host tier owns it. |
| `check-console-palette-mutants` | `tools/check_console_palette_mutants.py` copies `tools/check_console_palette.py` into a temporary directory once per mutant, applies one tracked single-text edit and requires `--selftest` of the copy to exit nonzero with the named selftest case among its rejections; an unmodified copy must pass first. The 57 mutants cover, for each of CP004 to CP010, every numeric bound relaxed by 5 percent in the permissive direction (the contrast bound also by 0.2 percent), each index range shortened by one at each end, each color-vision view dropped at its use site, each check disabled, the measure swapped where a rule names one (lift on luminance, the sign of the lift ignored, red against green on lightness) and the panel model replaced (zero-fill, a kept low bit, scaling by replication, rounding or truncation). The run prints `57 mutants rejected, 0 listed equivalent, 57 total`; a mutant that no table on the RGB565 grid can tell apart would be listed `EQUIVALENT` with its reason and counted apart. Bounds are pinned to the step the mutants relax, not to the last grid color. The host tier owns it. |
| `check-run-bounded` | `tools/run_bounded.sh OUTPUT COMMAND...` runs a freshly built mutant test with its standard output and error in `OUTPUT`, ended by `timeout(1)` after `MUTANT_TIMEOUT` seconds (default 120, with a kill one second after the first signal); `OUTPUT` keeps the first `MUTANT_OUTPUT_BYTES` bytes (default 1 MiB) and one more when the command wrote beyond that, and the rest is read and discarded so that a loud failure still ends by itself and is still rejected. The status is the command's own, 124 for the time bound, or 125 when the run could not happen (a bad bound, no `timeout(1)`, a command `timeout(1)` could not start), and a caller reads 124 and 125 as "no verdict", never as a rejected mutant. A mutant that prints without end therefore ends at the time bound with a bounded file; the run returns at the bound even when the command left a child that holds the output open, and such a child can outlive the run. `--selftest` passes sixteen scenarios (a malformed, an oversized, an octal-looking and a zero bound, an output path that cannot be created and a capture that fails after the command printed, each of which must end with 125; a passing command, a failing command that keeps its status and output, a command that cannot be started, a command that exits at once and leaves a child holding the output for 6 s, which must still return at the 1 s bound with the command's status, a sleeper, a command that ignores the first signal, a loud failure on standard output and on standard error that must keep exactly the bound plus one byte, and an endless flood that must end at the time bound with the same size) and requires each of seven mutants of the script (no time bound, no output bound, a lost status, a command that did not start taken for its failure, a capture failure ignored, a malformed bound accepted, a failing status taken for a timeout) to fail the scenario it targets and no earlier one, so a copy that does not run at all (status 127) is not taken for a rejection. It prints a SKIP naming the missing `timeout(1)` (`coreutils`) and skips every run without it. `mutant_unit.sh` and `mutant.sh` of `tests/picocalc`, and the mutant scripts of `tests/loader_stamp`, `tests/psram`, `tests/tty_kernel` and `tests/libc_termios`, run the built test through it and exit 3 on a bounded run; the other mutant loops of the tree (the game and utility `mutants.py`, `tests/dirent_contracts`, `tests/libc_casefold`, `tests/libc_output`, `tests/reboot_contracts`, `tests/rp2040/divider_*`, `tests/kernel` UBSan checks) keep their own bounds or none. The host tier owns it. |
| `check-renode-models-series` | Host tier (`HOST_GATES`). `tools/renode/models-series.sh` computes the identity of the Renode model patch series, the SHA-256 of `fetch-renode-rp2040.sh` (which holds the pin) and of each patch under `tools/renode/patches` with its file name. The fetch writes it beside the built `Peripherals.dll`, and `check-boot.sh`, `check-picocalc.sh`, `check-identity.sh`, `check-capacity.sh`, `check-preempt.sh` and the recipes of `check-renode-picocalc-sd-system`, `check-renode-picocalc-sdroot` and `check-renode-ulisp` compare it before they start Renode, so a build of an earlier series is refused by a gate that would otherwise boot and measure the earlier models. `selftest` holds the comparison to a fixture series: a build without a stamp, a patch edited, added or renamed after the build and a moved pin exit 1, a series without patches and an unknown mode exit 2, and the stamped build passes before the edits and after the edit is undone. The stamp records the series of the last fetch; models rebuilt by hand from an edited tree keep it. |
| `check-picocalc-host` | The PicoCalc console's terminal (`sys/arch/rp2040/dev/lcdterm.c`) and key translation (`picokbd_map.c`) compile as strict C17 with address and undefined-behavior sanitizers and run against a model panel that records every drawn cell, its attribute and the hardware scroll start. The checks cover full-screen scrolling through the scroll ring, pending-wrap and no-wrap margins, rubout of the last column and line feed at a pending wrap, cursor addressing and motion, erase in line and display, character and line insertion and deletion, insert mode, a scrolling region with index and reverse index, SGR colors including the bright 90-97 and 100-107 forms, bold, underline and reverse, erasure under reverse video, the line-drawing set mapped onto the glyph bank with the border strokes of each of the eleven box glyphs, save and restore, the cursor-position and device-attribute reports, cursor-key mode, the drawn cursor overlay and every key class of the controller firmware including Ctrl tracking; the cell store and the model panel must agree on character and attribute for every visible cell. BEL reaches the bell primitive once per byte, inside a control sequence as well, and leaves the screen and cursor alone, while the other ignored controls stay silent. Seven mutants (full-screen scroll without the scroll start, region scroll without the redraw, erasure with the stored rather than the displayed background, SGR 90-97 mapped onto the base colors, Ctrl never latched, BEL dropped, every ignored control ringing) must fail once the shipped sources pass, as must eight more that break the glyph bank (an upload that does not store, one that does not redraw the cells showing the code, bytes above 0x7e printed as `?`, C1 bytes reaching the bank, a line-drawing map shifted by one code, a full reset that keeps uploads, an upload that skips the row check or the code check); the checks cover an upload printed by its code and recorded as nine bank rows, redefinition redrawing every cell that shows the code, an upload scrolling with the ring, the bank bounds 0x80 and 0xff, a rejected upload (each of the 18 row bits outside the six columns, codes 0x00, 0x41, 0x7f, 0x100 and -1) leaving the bank unchanged, raw bytes (0x80 and 0x9f draw `?`, 0xa0 and above draw their code, 0x7f is ignored), the 0x5e and 0x5f-0x7e edges of the DEC set, and ESC c against `ESC [ ! p` and the fault reset; and `tools/picocalc/bdf_font.py --check` requires `lcdfont.c` to match `dev/fonts/6x9-ascii.bdf`. The terminal's pixel mode (`lcdterm_gfx()`) is checked at the same model: while a pixel program owns the panel, text, scrolling, a glyph upload and the cursor update the store without calling a draw, fill or scroll-start primitive, and leaving the mode calls `lcd_gfx_reset()`, repaints every cell and the scroll start from the store and draws the cursor, so text written meanwhile appears; the fatal path (`lcdterm_abort()`) leaves the mode the same way. Ten more mutants (a draw, a fill and a scroll start that ignore the mode, a repaint that skips its last row, the scroll start or the cursor, a mode switch that skips the repaint or the text configuration, a mode entry that repaints, and a fatal path that does not leave the mode) must fail it. A second host program, `lcdgfx_test`, compiles the pixel device (`lcdgfx.c`) and the real terminal under the GNU17 kernel profile with the sanitizers, against the shim headers and a two-layer model panel: the text layer above and a pixel layer that models the controller's write path (a 320x320 array, a window that fills row by row as bytes arrive, COLMOD deciding whether three bytes of six kept bits or two bytes make a pixel, VSCSAD, VSCRDEF). The model fails the test on a window or pixel outside the panel, a byte outside a window, a command inside an open window, a half-filled window ended inside a pixel and a scroll start outside the scroll area. The checks cover exclusive open (`EBUSY`, `EAGAIN` from a console that holds the drawing flag, reopen after close), a silent terminal while open, fills and pixels in both color formats including the corners and a full-screen clear in one window, 319 lines (all octants, both directions, axis-parallel lines in one window, 300 seeded random lines) against the ideal line, frames against their outline with no pixel drawn twice, circles of radius 0, 1 and nine more up to 159 against their radius and eightfold symmetry, RGB565, palette-index and 1 bpp windows pixel by pixel in 2-, 130- and 520-byte writes (rows padded to bytes, the high nibble of an index ignored, trailing bits ignored, an even byte count required, a write past the window moving only the pixels that remain, a copy fault keeping the window), palette defaults, component truncation and the reset at each open, scroll and scroll definition bounds, color-format values and the reported bits per pixel, 51 range cases that must leave the panel untouched, and the close restore: COLMOD 0x66, VSCRDEF 0/320/160, cleared margin columns, the ring's scroll start and a panel whose text equals a text-only redraw of the same bytes (characters, attributes, glyph rows and ring top). Thirty-seven mutants of `lcdgfx.c` and `lcdterm.c` (a skipped exclusive open, restore, range check, window abandonment or scroll-start update, wrong color widening, byte order, index mask, row padding, line, circle and frame drawing, palette default, open-time format and scroll reset) must fail it. A third host program, `kbdreq_test`, compiles the keyboard-controller register mailbox (`picokbd_req.c`) as strict C17 with the same sanitizers and drives it from a poller that walks the write, read and collect phases of `picokbd.c` against a model of the vendor firmware's register handler (`receiveEvent` in `picocalc_keyboard`: read by register number, write with bit 7 set, `(register, value)` reply, backlight quantization, power-off floor). It checks the byte encoding of reads and writes, the battery, level and countdown clamps, that a request waits for the next write phase and never shares a bus transaction with a key event, the retry bound of three exchanges, rejection of a reply for another register, and that a reply arriving after its deadline cannot answer the next request. Eight mutants (write bit dropped, register echo unchecked, retry bound removed, expiry ignored while in flight, charging bit left in the percent, lower level clamp removed, countdown floor lowered, countdown ceiling removed) must fail it. A fourth program, `sdspi_test`, compiles the SD card protocol layer (`sdspi.c`) the same way and runs it against a byte-level card model that replays recorded command transcripts: an ordered list of the commands the host must send, each with its expected argument and SPI speed class and the card's answer (response delay, R1, R3 or R7 bytes, a data block or error token, a write's data response and busy time). The scenarios are an SDSC version 1 card (CMD8 illegal, three idle ACMD41 answers, byte addressing, CMD16), an SDHC card (HCS set, CCS in the OCR, block addressing, no CMD16), a version 2.0 byte-addressed card, a missing card, a card stuck in idle (the initialization wait must end between 1.00 and 1.10 s of model time), an MMC-style card answering illegal command, a wrong CMD8 check pattern and voltage range, an OCR without power-up complete, a read answered by a data error token or an error R1, a read token that never arrives (100 ms), a rejected write data response, a write that stays busy (500 ms) and the command that follows it, and out-of-range or uninitialized sectors that must put no byte on the bus. The model computes CRC7 and CRC16 bit by bit from their generators and holds every command frame and every written block to them; it accepts CMD59 once, before the first ACMD41 and at the slow clock, and CMD13 only after a write it accepted. A third scenario group covers Bus Transfer Protection: with checking on a read whose CRC16 is corrupted fails, a CSD with a corrupted CRC16 fails the initialization, a sector behind a token other than 0xFE fails although its CRC16 is good, a write whose R2 status carries an error bit fails after exactly one CMD13, and a card that answers CMD59 as illegal is driven unchecked and its corrupted CRC16 ignored. The model also fails a command with chip select high, a CMD0 or CMD8 frame whose CRC is not the fixed byte, fewer than 74 start-up clocks, an unconsumed transcript step, a chip select left low and a hang (a byte budget). The CSD decoders are checked against hand-decoded registers for version 1.0 at two block lengths (one a 2 GB card), version 2.0 at 119 GiB, a reserved version, a read block shorter than a sector and reserved bits in version 2.0. The crash dump's transfers run against the same model: `sdspi_read_span()` keeps a window that ends the sector and one inside it and keeps every stored byte inside, a window past the sector is refused before any command, and `sdspi_write_span()` pads a 100-byte span with zeros, sends a sector of zeros for an empty span, and folds into the running CRC exactly the bytes the card received while the model changes the source beside each byte as it leaves. Thirty mutants (the CRC7 generator and end bit, a CRC16 tap, the read check removed, the written CRC16 replaced by 0xff, a refused CMD59 recorded as accepted, CMD59 never sent, the R2 status ignored, CMD13 never sent, HCS, byte addressing, echo pattern, initialization timeout, write data response, both CSD formulas, CCS bit, CMD16, fast clock, busy timeout, start token, read timeout, start-up clocks, CMD0 retries, OCR ready bit, illegal ACMD41, range check, a window one byte wide, padding of 0xff, the sum read from the source after the send) must fail it. A fifth program, `sdstrat_test`, compiles the SD disk driver (`sd.c`) unchanged under the GNU17 kernel profile with the sanitizers, against the kernel's `buf.h` and `disk.h` through the headers in `tests/picocalc/shim` and a 64-sector card behind fake `sdspi_init`, `sdspi_read` and `sdspi_write` calls that count every sector reached; its register model (`regmodel.h`) stands in for `PC_REG32` and models the interrupt mask. It drives `sdopen`, `sdstrategy`, `sdsize`, `sdclose` and `sd_detect_poll` with the requests `physio()` and the buffer cache make, each starting from a stale `b_resid`: the one-sector reads and writes of `fdisk` at block 0, multi-sector and multi-block transfers, partition offsets, a request across the partition end (the sectors that fit move, nothing past the end is touched, `b_resid` holds the rest), the single-sector last block of an odd-sized partition, end of file and a block past it, counts that are not whole sectors, an unopened partition and a replaced card. Every request refused before a card command reports its whole count in `b_resid`. A card error at the first, a middle and the last sector of a read or write, with and without partition-end truncation, reports the failed and following sectors (plus the truncated tail) in `b_resid` and issues no later command; the raw 2048-byte read whose third sector fails leaves the file offset at 1024. A fake card command that plays the keyboard callout after a sector (the pin flips and holds past the debounce interval) stops the request at the next sector with `EIO` and the unmoved bytes in `b_resid`, for a read, a write and a truncated read, while a change after the last sector leaves that request complete and fails the next. A debounce model drives `sd_detect_poll()` with the pin and the timer: a swap with nothing open is absorbed by the next open, an insertion's debounce still running at the first open does not mark that card replaced, a candidate sampled before the open does not carry over, a brief excursion that returns to the committed level leaves it unchanged, a flickering level restarts the interval, and the change latches 50000 us (not 49999) after the last transition; the accepting open samples the pin with the interrupt mask set, the mask is released afterwards and every card command runs with it clear. A model of the `physio()` raw path (`b_blkno` from the offset shifted right by `DEV_BSHIFT`) drives `sdread` and `sdwrite`: four consecutive 512-byte reads at offsets 0, 512, 1024 and 1536 succeed at the first and third and get `EINVAL` at the others with no card read, a 512-byte write at offset 512 is refused with no card write, the 512-byte transfer at offset 0 works, and a request whose non-final segment is not a whole block is refused. `DIOCGETPART` returns the whole card for node 0, the table's two entries, an empty entry and `ENXIO` beyond the table or for unit 1, and `DIOCMEDIAGONE` reads 0 while the card sits where it was accepted, 1 after the swap, 1 for every partition, `ENXIO` for unit 1 and 0 again after the next open. A `DIOCREINIT` whose sector-0 read fails keeps partition 1's size and its block 0 still reads, one that reads a rewritten table adopts it, one issued while a block open holds a partition returns `EBUSY` without reading sector 0 (a raw open does not hold it), and one issued after the card was replaced returns `EIO`. The probe, called through `sddriver` with `board_id()` supplied by the test, returns 0 for a bare Pico before it reaches a register of the model and 1 for a PicoCalc. Forty-two mutants (whole-block counts only, stale residual kept, truncation residual dropped, truncation clamp removed, end-of-file residual dropped, end-of-file widened, odd tail dropped, partition offset dropped, block number taken as a sector number, read and write swapped, replaced card ignored, open mask ignored, partition table cleared before the refresh read, refreshed table never adopted, raw read unchecked, raw write unchecked, offset check removed, offset checked at sector rather than block granularity, non-final segment check removed, refused-request residual dropped, failure residual dropped, off by one sector or replacing the truncation, per-sector replacement check removed, replacement errno changed to `EINVAL`, `DIOCREINIT` allowed while a block partition is held, refused for a raw open or allowed after a replacement, debounce comparing the latest sample with the committed level, ignoring the interval, using a strict boundary, not restarting on a change or latching without a pending change, acceptance leaving the candidate, the committed level or the replaced flag alone, interrupt mask dropped, the removal answer constant or inverted, `DIOCGETPART` answering the whole card, the probe attaching on every board or on none) must fail it. The same program writes crash dumps through `sddump()`, linked with the kernel's dump stream (`sys/arch/rp2040/rp2040/dump.c`) and CRC (`subr_crc32.c`): the probe sets `dumpdev` on a PicoCalc and not on a bare Pico; a dump of three spans lands on the table's first type 0xb9 entry with a header, table, per-segment CRC-32, sector-aligned segments and zero padding that the test recomputes, keeps every write inside the partition and writes the header sector twice (zeros first); the card, a table signature, a 0xb9 entry, an entry inside the card and the dump device are each required (`ENXIO`), an undersized partition is refused with `ENOSPC` before any write and keeps its old sector 0, a failed sector leaves sector 0 zero and stops the stream, a block open of the dump partition or of the whole card is refused with `EBUSY`, and a block open of the adjacent partition, a raw open of the dump partition and a replaced card holding a block open are accepted. Fourteen more mutants (the overlap test removed, the replaced card ignored, touching extents counted, the type ignored, the card bounds ignored, the signature ignored, the probe not arming, the device unchecked, the partition offset dropped, the zeroing of sector 0 skipped, the sum dropped, the size test slackened, the length one sector short, the table left out of sector 0) must fail it, fifty-six in all here; fourteen root-selection, three partition-table, twenty-three swap-selection and eleven `/tmp`-selection mutants bring `sdstrat-mutants` to 107. A sixth program, `picoaudio_test`, compiles the bell driver (`picoaudio.c`) unchanged against the same register model and stops the tone at each of the 1000 counter phases of its period. It derives each amplifier pin's level from the registers the stop left, under the PWM slice's rules (output high while the counter is below the latched CC, CC latched only at a wrap, a disabled slice keeping its counter and latched CC, and the GPIO `OUTOVER` field replacing the level with a constant), and requires the slice disabled and both pins low at every phase, a BEL during the tone absorbed, the pins routed back to the slice by the next tone, and no tone after a panic. The previous stop (zero CC, then disable) fails 500 checks, the 250 high phases on two pins. Six mutants (left override dropped, right override dropped, override to high, slice left enabled, override kept at the next tone, busy flag kept) must fail it. `picopcm_test` compiles the sample device (`picopcm.c`) unchanged with the bell against the same register model. Its bounded `tsleep()` is the model of time: while slice 6, its wrap interrupt and IRQ 4 are enabled, each 4 ms nap runs the wrap handler 32 times and records the compare value it leaves. The test requires the ring's byte indices to wrap, 1,000 written samples to play scaled and in order through the 255-sample ring with the rest level after them, each handler call to acknowledge slice 6 and write equal channel values under the carrier period, the open to program a 500 kHz carrier and an 8 kHz sample clock and to fail on a bare Pico before any register access, a second open to fail, a BEL to be absorbed and a pending bell stop to leave the carrier running while the device is open, the close to stop the clock, mask the interrupt and hold both pins low, and a write and a close against a sample clock that never ticks to end after exactly 125 naps. Fifteen mutants (interrupt unacknowledged, level scale doubled, a ring that fills to empty, underrun at level 0, any board, shared open, unbounded write, close without drain, close without mute, wrap interrupt left enabled, open ramp dropped, close ramp dropped, BEL not absorbed, bell stop muting the samples, and a split callout/sleep that permits a pre-sleep wakeup) must fail it. The virtual-terminal fixture requires both raw-key ioctls to return `EACCES` on a hidden console; two guard-removal mutations fail those checks. A seventh program, `kbdevq_test`, compiles the raw key event queue and its session (`picokbd_evq.c`, with a test inspection hook) with the key translation (`picokbd_map.c`) as strict C17 under the same sanitizers and checks them against a plain array the test appends to. The select readiness of a session started with the wake request is checked beside it: ready for the owner in the foreground group while an event waits and for no other caller, a wake after every recorded event of each kind (a typing press, a hold, a release, a modifier press and release), none without a session or with a plain one, readiness cleared by the drain, a session ended by another party (a foreground group or mode change, a mode-setting request of another process) waking the selector once and leaving its former owner, and no other process, read-ready from any group until that owner's next request (a drain, start or stop) or exit, a plain session and the owner's own stop or close leaving every process unready, fifteen mutants of `picokbd_evq.c` and ten cut connections in `lcdselect()`, its level and tty hooks, `lcd_keyevs()` and `picokbd_evq_wake()`; the selector registration shares one critical section with the queue check, which a model that delivers an event as the level drops checks, and a mutant that drops the level between them is rejected. Keystrokes include passwords, so recording is tied to a session: nothing is held, and no key byte is left in memory, outside one; a start needs a readable descriptor (`EBADF`) in the foreground group (`EIO`, never a wait) on a tty in RAW or CBREAK mode (`EINVAL`: cooked input is never recorded) and no other owner (`EBUSY`); a drain needs the same, an active session (`EINVAL`) and the owning process (`EPERM`, including a process that shares the open file), and a refused start or drain leaves the owner's queue and drop count as they were. The queue is empty and its bytes zero when a session starts and ends, and the session ends on the owner's last close (another file's close does not end it), on the owner's request (another file's request is refused with `EPERM`) on the owning process's exit or exec while another process still holds the open file (the case of a parent shell), and on a change of the tty's foreground group or of any bit of its flag word but the line discipline's own `PENDIN` and `FLUSHO` (a getpass-like ECHO clear, RAW to CBREAK, an ECHO or CRMOD toggle), observed by an event, a drain or a start with the live flags, and does not revive when the group or the flags return; a mode-setting ioctl from a process other than the owner ends it even when it sets the flags it found, which is what `getpass()` does in an owner that already has RAW and no ECHO, and the owner's own ioctl does not. A slot reused by a new pid and a pid reused in another slot are strangers: they can neither drain, stop nor end the session, and the right pid in the wrong slot ends nothing. Every state the controller reports (pressed, hold, released, including Ctrl and the keys the tty path drops) enters in order, a state outside the event set does not, one call returns at most six events and a full queue drops its oldest, counts the drop once and saturates the count at 255 while the newest events survive. `picokbd_event()`, the function the poller of `picokbd.c` calls, must return the bytes and leave the Ctrl state that `picokbd_translate()` alone produces for every state against every key with and without application cursor mode and for a 20,000-event pseudo-random run, with a session and without. Forty-four mutants of `picokbd_evq.c` (a check that ignores the group or the mode word or always ends, a mode word that counts the line discipline's bits, a start in cooked mode or in cbreak only, a start without a snapshot, a mode-setting ioctl that is ignored or ends the owner's session, a drain, stop or start that ignores the owning process, an owner check that ignores the pid or the slot, a process exit that is ignored or ends any session, recording outside a session, a start or drain that skips the readable or foreground test, an end that leaves the queue, the drop count or the key bytes, a start that keeps the queue or steals the session, an end by any file, a close or foreground change that is ignored or ends too much, the newest event dropped, drops uncounted, the count wrapping at 256 or kept across calls, a seventh event per drain, released, hold or idle states mishandled, the key byte masked, the translation skipped, the queue slot mapping and the fullness threshold) must fail it. `wiring.sh` reads the kernel glue that no host program runs and requires `kbd_poll()` to call `picokbd_event()` and the foreground check and never `picokbd_translate()`, `lcdcons_keycheck()` to hand the queue the tty's group and flag word, `lcdioctl()` to call `lcd_modeset()` for the five mode-setting ioctls, `lcdcons_fileclose()` and `lcdcons_procexit()` to end the closing file's and the exiting process's session, both request handlers to pass the descriptor's `FREAD` flag, the caller's process group, process and pid and the tty's flag word, `vn_closefile()` to call `lcdcons_fileclose()`, and `exit()` and `exec_clear()` to call `lcdcons_procexit()`; sixteen cuts of those connections must each fail it. An eighth program, `gametile_test`, compiles the tile library `games/gametile.h` as strict C17 against a model of the tile commands (range checks of `lcdgfx.c`, tile numbers filling a block row by row, atlas uploads) and requires, over 300 random rounds and the scripted cases, one window per maximal run of changed tiles in a row in raster order, no clean tile sent, the panel equal to the shadow after a flush, a run that ends at the row edge, a failed or short call leaving its run owed for the next flush, and a range error sending nothing. The range checks of `gtile_fill`, `gtile_load` and the marking helper are run with extents of `INT_MAX`, `INT_MIN` and their neighbors, `1 << 27` tiles and pairs of them, under UBSan, and must refuse each without forming a sum or product that overflows. Twenty-nine mutants of `gametile.h` (runs crossing the row, one window per tile, runs bridging a gap, marks kept or never made, pending count wrong, range checks of `gtile_set`, `gtile_fill` and `gtile_load` moved, a column, row or atlas sum or an unadmitted byte count formed before the check, an origin left unchecked, a failed call or a short write accepted, the window height or source row wrong, loaded tiles not marking the cells that show them) must fail it; their build keeps the sanitizers on. `lcdgfx_test` also drives the tile atlas against the model panel, which now logs every window with the pixel count it received: an upload of 128 tiles in nine write sizes, blocks of one tile up to the whole 40 by 40 grid drawn as exactly one window per tile row of `tw * 8` by 8 pixels with the pixel lines of the tiles interleaved (the model panel stores each pixel at its raster position in the window), the palette in force at the draw applied to both nibbles of every byte, the draw in COLMOD 0x55, a tile row drawn at its last number and not before, 20 rejected commands drawing nothing and leaving the atlas, upload bounds (127 and 128, the middle, an overlong write left unread, an abandoned upload keeping the bytes that arrived, a copy fault resuming where it stopped), a tile number of 128 or 255 ending the block with the earlier rows drawn, a block and an upload abandoning each other and the close, and an atlas that is zero at every open. Twenty-four mutants of `lcdgfx.c` (upload and block range checks, the upload offset and clamp, the number check, the interleave order, the nibble order and palette index, the line stride, the row step, the window width, stream abandonment and restart, the clear at open and the reported atlas size) must fail it. A ninth program, `dump_test`, compiles the dump stream with `savecore(8)` (`sbin/savecore/savecore.c`, `main` renamed, the system interfaces of `savecore.h` replaced by stand-ins for free space and the running kernel's image CRC) and runs the round trip through a partition image: a saved dump matches the card byte for byte, `info.N` names the message, the dump's and the running kernel's image CRC32 (and `(differs)` for another kernel), the bounds file advances and the header sector is zeroed after the save; a second run does not find it again. A damaged segment byte, header checksum, version, zero or 31 segments, a length short of the table and a segment longer than the partition (each resealed so that its own check refuses it), one byte too little space for the dump, its info file and the 1 MiB reserve or for a `minfree` of zero, and a copy whose temporary file cannot be created each exit 1 with the dump left on the card and no file left behind; `-c` clears; a dump the stream did not finish reads as none. Nine mutants of `savecore.c` (clear before the copy, segment or header sum unchecked, version or magic unchecked, reserve dropped, `minfree` ignored, bounds stuck, temporary file kept) must fail it. `uart_test` includes the UART driver (`uart.c`) unchanged under the GNU17 kernel profile with the sanitizers and `UART_HOST_MODEL`, which replaces the PL011 helpers of `uart.h` with a model of the 32-byte transmit FIFO and its shift register (UARTFR TXFE reads an empty FIFO, BUSY a byte in either) whose transmit interrupt asserts only when the level falls through the half-full TXIFLSEL trigger (datasheet 4.2.6.3), and with a one-entry callout list that runs every eleven character times, as a 1 ms tick does at 115200 baud. With no received byte at all, output of 1, 7, 32, 33 and 1000 bytes must reach the wire in order and end with the queue, `TS_BUSY`, the transmit interrupt mask and the callout clear; output appended to a busy line follows the earlier bytes, and a stopped line holds its output until it restarts. A model of `ttywait()` after 1, 7, 32 and 100 bytes must see `TS_BUSY` set at every step until the FIFO and the shift register are empty and must return through the drain callout's wakeup; output appended during the drain leaves before the next tick, a `uartputc()` during it writes behind the queued bytes and returns, and a second pending callout fails the test. Eight mutants of `uart.c` (one byte per start, `TS_BUSY` with an empty queue, `TS_BUSY` cleared with bytes in the FIFO, a drain callout that skips UARTFR or the wakeup, a start that holds output queued during the drain, a `uartputc()` that waits out the drain, a duplicate callout) must fail it. The test enters `uartintr()` and the callout only between steps and its `spltty()` is a no-op, so it establishes the transmit state machine, not interrupt safety. The start routine, `uartputc()` and `uartdrain()` rely on `spltty()` being a global PRIMASK disable (`sys/arch/rp2040/include/intr.h`); `uartintr()` runs without it and SysTick can preempt it with `uartdrain()`, a case the comment above `uartstart()` argues from the flags and the test never enters. It leaves `uartinit()`, the receive path, interrupt nesting and the hardware unexercised. `TIOCSBRK` and `TIOCCBRK` through `uartioctl()` are held to the BRK bit of a modeled UARTLCR_H: set without disturbing the word length and FIFO enable, repeatable, cleared again, a clear with no break harmless, another request and a line with no UART (`ENODEV`) leaving the register alone, and the PICOCALC build (without `PICOCALC_SD`) answering `ENOTTY` for both; four mutants (a set that clears, a set that rewrites the register, a clear that keeps the bit, the PICOCALC guard dropped) must fail it. The duration of a break is the library's (`check-libc-termios`), and no wire, scope or board has timed one. The model lacks a wall clock: a driver loop that polls the line more than a million times without a step fails the test by that count, which is what ends the `uartputc()` mutant, and `mutant_unit.sh` accepts each of the eight mutants only when the failure text names the check it targets (`MUTANT_EXPECT`), so a sanitizer report or a signal does not count as a rejection. The mutant scripts of this directory run the built test through `tools/run_bounded.sh` (`check-run-bounded`; 120 s and 1 MiB by default, `MUTANT_TIMEOUT` and `MUTANT_OUTPUT_BYTES`), so a test that loops or prints without end gives exit 3 and "gave no verdict" instead of a hang or a rejection, while a test that fails after much output is still rejected; `mutant_bounds_test.sh` holds `mutant_unit.sh` to that on a one-function fixture (a rejected, a surviving, an unchanged, a looping, a flooding and a loudly failing mutant, and a bound the runner cannot accept, which must give exit 3 and no rejection) and requires a copy without the bound to run to an outer `timeout` of 8 s (status 124). The gate leaves SPI, I2C, the panel, the keyboard controller, the SD card, the UART, the kernel callout list and interrupt nesting unexercised; `sys/arch/rp2040/doc/PICOCALC.md` records the board evidence. A further program, `panel_decode_test`, compiles the panel test's decode header (`usr.bin/paneltest/panel_decode.h`) as strict C17 with the sanitizers and holds it to the bytes the PicoCalc board returned on 2026-11-17 (D3h `00 3b cb 00` shifted to `00 77 96`, 09h `d2 31 d2 00 00` decoded for sets 0, 19 and 20, 0Ah 9Ch, 0Bh 48h, 0Ch 66h) and to constructed scanline samples of known rate (60.06 Hz over eight frames, 120.12 Hz with a 900 us sample gap, one wrap, no wrap, a span inside the error bound); eight mutants of the header (shift without the carried bit, rate over wraps rather than frames, line count without line 0, span bound of one gap, MX on the wrong bit, pixel format on the wrong bits, rate from one wrap, gamma curve on the wrong bits) must fail it. It leaves panel reads unexercised. `panel_scan_test` compiles the GSCAN wrap rule (`sys/arch/rp2040/dev/st7365p_scan.h`) the same way and runs it over a modeled 484-line scan read every 13 us, clean and with the misreads the board returned on 2026-11-18 (one low line at the 255 to 256 and 127 to 128 carries), a high misread at the same carry and a low or high misread first sample: each case must give the clean scan's nine wraps at the clean scan's times, the expected count of rejected samples and a highest line of 483; a misread on the first read of a frame must leave the wrap count unchanged; two low misreads in sequence pass for one extra wrap, after which the track must return to the scan and count every later wrap; seven mutants of the header (a candidate confirmed by any sample, a rejected candidate that takes the wrap it fell on with it, a rise taken as the position, a track that never returns from two equal misreads, a wrap timed at its confirming sample, a rejected sample reported as the position, a track begun on an unconfirmed sample) must fail it. The model's misreads are an inference from the board's span fractions, and the rule has sampled no panel. `lcdgfx_ext_test` builds `lcdgfx.c` with `LCD_GFX_EXT`, the option the PICOCALC_SD kernel alone carries, against a model of the controller's 480-line memory: windows and fills in the write format in force, a memory read that answers an 8-bit lead and then the window's pixels in the COLMOD in force (three bytes under 0x66, two under 0x55, repeating), which is what the PicoCalc panel returned on 2026-11-19, a scan line that advances with each sample, a microsecond clock that advances with each reading and a recorded power mode. It requires a fill and a window to reach lines 320 to 479 and no further while `LCDG_FILL` keeps its 320-line bound; both formats written to all 480 lines and read back equal, whole, in odd pixel counts, two bytes a call and in 40 random rectangles; end of file after a rectangle and with none selected; an odd byte count, a second line or a twenty-first pixel in a raw read, and every out-of-range rectangle refused; the read clock restored after a copy fault; 60 random sprites whose opaque pixels hold the palette color, whose keyed pixels and surroundings hold the background, each run exactly one single-line window whatever the size of the `write(2)` calls, and an unfinished run's window closed by the next command; 200 random scan-line waits returning inside their span, a lone misread and a falling pair not ending a wait, and both timeouts at the time asked for; drawing refused in sleep and allowed in idle and display off; the close waking the panel; the ring's first line in pixels; and the ring's first line reported as the terminal held it when it gave up the panel, with text drained during the takeover and text printed afterwards both leaving it alone; and the dithering probe restoring the format in force. A caller other than the superuser is refused the read with `EPERM`, since the memory holds the console's screen from before the open, and keeps the drawing commands. The check runs again at each `read(2)`, so a rectangle the superuser selected is refused to a process that took over the open file. Thirty-eight mutants of `lcdgfx.c` must fail it. The model's reply framing is the board's; the power, read, scan-line and probe primitives of `st7365p.c` are compiled by the kernel build only. A further program, `lcdvt_test`, compiles the console driver (`lcdcons.c`) with `LCD_VT`, the option of the PICOCALC_SD kernel alone, with the real terminal and `picokbd_vt_key()` against the model panel and a tty model (`tests/picocalc/shim-vt`, whose `TS_` values the build compares with `sys/sys/tty.h`). It runs three scenarios in forked children: switching, flow control and the marker; a panic; and a fatal fault, the last two with ttyv1 shown. It requires both screen states (cells, attributes, ring offset, cursor, rendition, modes, saved cursor, parser) equal byte for byte after A to B to A and B to A to B, the scroll start restored, a frozen console whose renderer and start routine stay idle, a writer that sleeps above the high-water mark and loses no byte, a user stop that survives a round trip, a restart of a frozen console that stays off the panel, the renderer refusing a `TS_HIDDEN` tty, an escape sequence split across a switch, the unseen-output marker (set by kernel output while ttyv0 is hidden, an overlay absent from both stores, cleared on the switch to ttyv0), a switch refused while `/dev/lcdgfx` is open, a close of a frozen console that does not wait, the Ctrl+F1 and Ctrl+F2 decision, and ttyv0's text on the panel after a panic or fault with no sleep, wakeup, callout or tty call. A read or write select must reach the tty of its own minor, and a key wake the selector of each console. Twenty-three mutants must fail it. It leaves panel, keyboard, SysTick and interrupt priority behavior unexercised: the render interrupt is entered by hand, and the Ctrl+F1 key sequence on the keyboard controller is unverified on hardware. |
| `check-ci-apt-install` | `tools/ci_apt_install.sh` installs the CI packages with `apt-get update` and `apt-get install --download-only` each bounded by `timeout(1)` (150 s, killed 10 s after the first signal) and retried (3 attempts), then installs from the local archives. The firmware workflow restores and saves `~/apt-archives/*.deb` with `actions/cache` (key per job, ISO week and the hash of `firmware.yml`, restore-key the job prefix, so a job saves at most one entry a week and a new package version is kept after the week turns) and passes the directory as `CI_APT_ARCHIVES`, so a package already cached skips the download and the large `gcc-arm-none-eabi` fetch drops out of the steady state; a cold cache downloads as before. The motivating run (nightly of 2026-11-18, flash-id job) spent 16 minutes in the 57.5 MB `gcc-arm-none-eabi` download of a step that takes 57 s when healthy and was cancelled at the 20-minute job limit; apt's idle timeout does not fire while bytes trickle. `--selftest` replaces `apt-get` with a fake that logs the phase of each call and runs eight scenarios (good run, a run with `CI_APT_ARCHIVES` that must put `-oDir::Cache::archives=` on the download and install calls and not on `update`, one stalled download, one stalled update, a permanently stalled download and one that ignores TERM and spins, each of which must end within 8 s, an install failure that is not retried, a call with no package that exits 2) and requires each of six mutants of the script (no time bound, no kill after the first signal, no retry, download and install in one call, a final failure that returns success, no archive directory) to fail the scenario it targets and no earlier one. The gate exercises the retry logic against a fake; no mirror, package, cache or `sudo` is involved. A mirror that stays slow for every attempt still fails the step when the cache is cold: the dispatch run 44833234482 of 2026-11-20 ended `Install the host toolchain` of the flash-id job after three 150 s download attempts, all on the `gcc-arm-none-eabi` archive from `azure.archive.ubuntu.com`, while the same step took 44 s in the rp2040 job of a pull request run. `check-run-logging` additionally requires every workflow step that calls `apt-get` or `tools/ci_apt_install.sh` to carry a positive `timeout-minutes`, which covers the final install phase the helper leaves unbounded. It prints a SKIP naming the missing `timeout(1)` (`coreutils`) and skips every run without it. The host tier owns it. |
| `check-psram-pio` | The PicoCalc PSRAM driver. `tests/psram/pio_sim.py` decodes every word of the PIO program in `psram_pio.h` with a disassembler written apart from the encoder and requires each word to match the assembly in its comment, then executes the words cycle by cycle (the instructions the program uses, two-flop input synchronizer and one input register stage, one output register stage, all timed on clk_sys, autopull and autopush) against a model of the ESP-PSRAM64H built from Table 10-5 of its datasheet: tCEM, tCSP, tCHD, tCPH, clock period and the 45%-55% duty of each phase against the period of its own cycle (the one cycle a read stretches between the output loop and the turnaround is the only exempt one, and 8 ns high with 24 ns low is rejected), data setup and hold, the 84 MHz limit across a page, read data valid between tACLK(max) and the next fall plus tKOH, contention when SIO0-3 turn around, and the serial and quad commands the driver uses (reset pair, Read ID, quad entry and exit, 0xEB read, 0x38 write). `tests/psram/test_psram.py` drives frames directly and checks the nibbles on SIO0-3 at each SCK rising edge, then compiles `psram_xfer.c` for the host, binds its register accesses to the simulator through ctypes and runs reset, identification (the manufacturer, known-good die and all six EID bytes must reach `psram_eid` in order, on a passing part, a failing die and an absent part, and the full Read ID frame must run 98 clocks with CS low inside tCEM), quad entry and 40 random reads and writes of 1 to 301 bytes at unaligned addresses against a shadow copy, with a processor access cost swept from 2 to 12 system clocks. The host build runs `picocalc_reg.h` unchanged against a model of PADS_BANK0 reset to the datasheet value 0x56, and the six PSRAM pads must read back with DRIVE 8 mA (0x67 on SIO0-3, 0x63 on CS and SCK); a pad request without a drive strength must leave the reset 4 mA. `psram_block_offset()`, the block-to-offset step of `psramstrategy()`, must refuse negative blocks and blocks past the device, including 4194304 blocks of 1024 bytes that wrap a 32-bit offset to 0, and must refuse a length that runs past the end. Fault injection must be reported: a failing die, a wrong manufacturer, an absent part, a stuck SIO2, a 3.2 us access cost and a 30 ns pad delay. An RX overrun forced on the first Read ID must repeat the reset pairs before the second, and three overruns in a row must end the probe with the stall error. Parts that answer 0x0D/0x5D with 1 KB, 64 KB, 1 MB, 2 MB and 4 MB of address space wrap their addresses, and the probe must refuse each with the size error and accept the 8 MB part. The driver must also read correctly with either register stage moved onto the state machine's divided cycle, a placement the datasheet leaves open (sampling margins 20 / 7.5, 12 / 15.5 and 4 / 23.5 ns against tACLK and tKOH, at pad delays of 3 ns each). The boot-line selection (`psram_probe_lines()`, which `psramprobe()` prints from) is checked for four cases: a Read ID that never completed omits the read-id line, a refused ID prints the read-id line and then the not-an-ESP-PSRAM64H line, an address wrap prints the read-id line and then the wrap line, and success prints the read-id line and then the swap line; other errors print the not-usable line. Twenty-six mutants must fail once the shipped sources pass (SCK never rising, data changing in the rising cycle, CS left low, one turnaround clock short, one address nibble dropped, a 128-byte frame, a frame that ignores the 64-byte block, a word that no longer matches its comment, a turnaround one pass long, a block number multiplied before it is bounded, a request length not bounded against the device end, a pad drive strength ORed into the reset field, a clock whose low phase is twice its high phase, an EID taken one byte early, a Read ID overrun that is not retried, a probe that skips the extent test, an extent tag at 2 MB, a /tmp offset without its region's base, a swap length bounded by the device, a whole-part swap that keeps a /tmp region, a whole-part swap that leaves the map unchanged, the Read ID guard forced true, a refused ID, an address wrap and a success each mapped to the not-usable line, and the refused-ID and wrap lines exchanged). The gate tests the driver sources, so it runs in the host tier whichever kernel links them (every PicoCalc kernel links the driver). Firmware CI runs the gate in the `check-host` tier on Linux (the `linux-host` runner label). The gate leaves the PIO block, the pads, the board and the Renode model unexercised: the model's pad delays are assumptions, and `sys/arch/rp2040/doc/PICOCALC.md` records the board evidence still owed. |
| `check-diag-stats` | The testing kernels' counters, fault-record ring and console message ring (`sys/kern/subr_diag.c`, `sys/sys/diag_stats.h`) compile for the host with `-DDIAG_STATS` and run against a model of the interrupt level and `copyout()`. The checks cover saturating adds, maximum and set semantics, a snapshot that stamps version and size, a fault ring that keeps the newest `DIAG_NFAULT` records and overwrites the oldest, a message ring that returns the newest bytes in order after wrapping, a short buffer that reads the tail, a size query, `ENOMEM` for a zero-length buffer with the length reported, `EPERM` for a write, a failed copy-out, a print that lands between two chunk copies (the read keeps its first chunk and restarts at the oldest byte still in the ring) and one interrupt-level raise per stored byte. Seven mutants of the source (an add that wraps, a maximum that keeps the last value, a fault index stuck at zero, a short-buffer clamp removed, an unlocked index step, the distance clamp removed, a zero-length read that leaves the length unset) each fail the check their change breaks. It runs on the host and does not exercise the PSRAM, SD, UART or fault call sites, which only a kernel build and a board run reach |
| `check-picocalc-conformance` | Host tier (`HOST_GATES`: `check-host`), pure Python (`tools/picocalc/verify_conformance.py`, driven by `tests/picocalc/conformance_test.py`). Inspects comment-stripped `sys/arch/rp2040/dev/` PicoCalc sources and headers quantitatively against the V2.0 datasheet/schematic contract: exact GP pin assignments and SIO recovery register addresses; ST7365P 14-byte `init_gamma`, native `init_seq` without `0xf7`, `init_unlock`/`init_lock` ordering, and `paneltest_sets.h` `0..32` layout; RP2040 section 4.3.14.1 I2C1 timing (`IC_FS_SPKLEN = 6` / `48 ns <= 50 ns`, exact `100.00 kHz` `LCNT = 748` / `HCNT = 488`, `SDA_HOLD = 38`), `i2c_bus_clear()` 9-clock recovery on init/restart/recover, and `BKL`/`BK2` backlight step bounds; SD SPI `i <= NCR_MAX` (`8` bytes), `0x3fffffU` CSD v2.0 clamp and `SSPSR_BSY` wait before clearing `SSE`; and `picopcm` 16.0 ms open/close `pcm_ramp()` sweeps with `pcm_closing` zero hold before `picoaudio_mute()`. Calibrated against 12 synthetic single-file known-bad mutations across all four subsystems, each required to exit 1 and name its violation. Reads source text only: it does not run a C compiler, an emulator or hardware. |
| `check-picocalc-kbd-bootloader` | The keyboard controller's identity reader (`tools/picocalc/kbd_bootloader_id.py`) against a byte-level model of the STM32 USART bootloader that checks every complement and address checksum. A readable part must exit 0 with its product ID, flash-size word, unique ID, option bytes and Get Version reply; the product ID, CPUID and DBGMCU_IDCODE fields must decode for 0x410 and 0x414, r1p1 and r2p1, zero and nonzero values; a refusal of the Read Memory command byte (read as readout protection) must exit 3 only when Get lists Read Memory, and a refused address, a refused Get or a list without Read Memory must exit 1, the last two sending no Read Memory; a silent, garbled or short-replying part must exit 1, and after the first protocol failure the client must stop sending frames; a bootloader synced by an earlier session must answer the second 0x7F, and an ACK that arrives only after the second 0x7F must stop the session before any command byte, with a rerun recovering; Read Memory lengths outside 1 to 256 and none of Go, Write, Erase, Write Protect or Readout Protect/Unprotect may leave the client; a dump must stay inside the reported flash size; and `main()`, over a stand-in for pyserial, must open the port at 57600 baud 8E1, refuse an existing dump file before opening the port, write the dump with its sha256, exit 1 with the identity record printed and the dump recorded as failed when the dump file cannot be created, and keep a full default-length dump at 64 and 128 Kbytes to read-only commands on the wire. Three mutant clients (little-endian address, missing address checksum, length without complement) must exit 1 without claiming protection, and a decoder that swaps DEV_ID and REV_ID and a dump that writes Readout Protect at the 64-Kbyte default must be caught. The host tier owns it; the board read itself is a manual step (`docs/research/picocalc-first-power-up.md`). |
| `check-usb-reset` | The production reset-request and BOOTSEL-value predicates compile as strict C17 with address and undefined-behavior sanitizers. Exhaustive field sweeps cover all 8-bit request types/codes and all 16-bit `wValue`, `wIndex` and `wLength` encodings; the gate requires configured interface 2, host-to-device class/interface type, a zero-length transfer, the documented BOOTSEL value bits, and `wValue == 0` for flash reset. The GPIO helper covers all 128 encoded selectors and preserves its output on rejection. Calibrated mutations accepting GPIO 30 through 127, a relaxed request type, nonzero transfer length or reserved `wValue` bits, and a mutation omitting the activity-enable bit must fail. A source-wiring check verifies that EP0 stalls before either reset action and that only the two defined interface-disable bits reach the ROM; negative controls remove the predicate call or widen the ROM mask. The host test does not execute the USB controller, boot ROM or physical-board reset. |
| `check-usb-line-coding` | The exact production length predicate for CDC `SET_LINE_CODING` compiles as strict C17 with address and undefined-behavior sanitizers and accepts only a seven-byte completed OUT transfer. A mutation that accepts short transfers calibrates rejection. The host test does not execute EP0 request dispatch, the USB controller or physical-board behavior. |
| `check-usb-cdc-requests` | The production CDC PSTN 1.2 request predicate compiles as strict C17 with address and undefined-behavior sanitizers. Exhaustive request-type, request-code, `wValue`, `wIndex` and `wLength` sweeps cover `SET_LINE_CODING`, `GET_LINE_CODING`, `SET_CONTROL_LINE_STATE` and `SEND_BREAK`; reserved control-line bits and relaxed request-type mutations calibrate rejection. This host gate validates setup-field geometry, not EP0 dispatch or USB hardware. |
| `check-usb-set-configuration` | The production `SET_CONFIGURATION` request predicate compiles as strict C17 with address and undefined-behavior sanitizers. Exhaustive 16-bit value, index and length sweeps plus all 256 request-type values accept only the exact host-to-device/device request for configuration zero or the configuration descriptor's value. A mutation that accepts arbitrary nonzero configuration values calibrates rejection. The host test validates request geometry, not EP0 dispatch or USB hardware. |
| `check-usb-set-address-interface` | The production `SET_ADDRESS` and `SET_INTERFACE` predicates compile as strict C17 with address and undefined-behavior sanitizers. Exhaustive 16-bit field sweeps and all request-type values enforce the USB 2.0 Chapter 9 geometry, including address range 0 through 127 and existing alternate-setting-zero interfaces. Calibrated mutations that accept an over-range address or nonexistent interface must fail. The host test validates request geometry, not EP0 dispatch or USB hardware. |
| `check-usb-get-descriptor` | The production `GET_DESCRIPTOR` predicate compiles as strict C17 with address and undefined-behavior sanitizers. It exhausts all request-type bytes, `wValue` and `wIndex` values, accepts only device/configuration/BOS index zero and existing string indexes with the supported language selector, and leaves `wLength` variable as Chapter 9 requires. Calibrated request-type, string-index and language-index mutations must fail. The host test validates request geometry, not EP0 dispatch or USB hardware. |
| `check-usb-standard-requests` | The production `GET_CONFIGURATION`, `GET_INTERFACE`, `GET_STATUS` and endpoint feature predicates compile as strict C17 with address and undefined-behavior sanitizers. Exhaustive request-type, request-code, 16-bit field and endpoint-address sweeps cover the advertised device, interface and endpoint geometry; state tests keep EP0 GET_STATUS available before configuration and reject interface/nonzero-endpoint status until configuration; remote-wakeup and test-mode selectors are rejected; calibrated mutations accepting an oversized status length or a reserved endpoint-address byte must fail. The host test validates request geometry and state predicates, not EP0 dispatch or USB hardware. |
| `check-adc-conversion` | The ADC conversions of `sys/arch/rp2040/dev/adc.h` compile as strict C17 with address and undefined-behavior sanitizers and are held, for all 4,096 readings, to the datasheet's temperature formula in floating point within two millidegrees and to three times the pin voltage within one millivolt; the temperature never rises with the reading and the 27 degree point lies between readings 876 and 877. The input refusals of `machdep.adc.N` are held to pin sets written from the Pico datasheet and the PicoCalc pin map: the PicoCalc refuses inputs 0 and 1 (`EPERM`) and reads 2, 3 and 4; the Pico reads all five; a pin the GPIO device holds answers `EBUSY`; an input past 4 answers `EINVAL`. Seven mutants (slope divisor, 0.706 V offset, divider ratio, board-owned refusal dropped, held-pin refusal dropped, range check dropped, pin base off by one) must fail it. The host test validates arithmetic and decisions; ADC register access stays unexercised here and in every other gate. |
| `check-gpio-requests` | The pin masks, port mapping and request validation of `sys/arch/rp2040/include/gpio.h` compile as strict C17 with address and undefined-behavior sanitizers. Each board's reachable pins must equal the complement of a held-pin list the test writes from the Pico pin list and the PicoCalc pin map, and the board table `gpio_board_claims()` (free pins, slices always run, slices run while `/dev/audio` is open) must match rows the test writes from the datasheet's function list, with an unknown board granting and holding nothing; the two ports must tile GP0-GP29; the nine request numbers must equal the PIC32 header's values; open drain, input with output, an unknown command bit, another ioctl group, a parameter direction and a port number left in the request must be refused. `GPIO_PWM` must be command bit 26, valid alone and refused beside any other command; the PWM slice of each pin must equal the datasheet's function list; `gpio_pwm_check()` must accept GP28 on a PicoCalc and the Pico's free pins, refuse (`EINVAL`) every pin a board holds (GP8 and GP9 of a PicoCalc included), an empty mask and a duty past 255, and answer `EBUSY` for slice 5 on a PicoCalc and for slice 6 (GP28) while `/dev/audio` is open, and for no slice on a bare Pico; a duty of 255 must exceed the counter's TOP of 254, the carrier must be 1.92 kHz at 125 MHz, and the compare word must set channel A in the low half and channel B in the high half and keep the other channel. Twenty-one mutants (GP1 reachable on the Pico, GP27 reachable on the PicoCalc, the keyboard controller's UART pins reachable, port B reaching past GP29, open drain accepted, an unknown command bit accepted, any group accepted, PWM accepted beside another command, a held pin accepted, an empty mask accepted, slice 5 not held, the audio slice not held, the table's audio row empty, a Pico slice held, an unknown board granting a pin, a held slice skipped in the scan, a duty range of 510, a duty doubled, TOP equal to the maximum duty, the channels swapped, a slice map of four slices) must fail it. The host test validates the header; SIO, pad, PWM and function-select register access and the `ioctl()` path stay unexercised here and in every other gate. |
| `check-unixbench-run` | `usr.bin/unixbench/Run` runs its shell and C tests as a non-root user over a staged read-only copy of the install layout, with a stand-in `looper`: the helpers must be found by bare name (HOMEDIR on `PATH`), no output or test file may land in the install tree, and the log must exist; no "not found" or permission error may appear. Three mutants (HOMEDIR off `PATH`, results in the install tree, tests run in the install tree) must fail it. With no `UB_WORKDIR`, a link planted at the name of the per-run work directory (`/tmp/unixbench.UID.PID`) must make `Run` stop with the link's target untouched, and a mutant that makes that directory with `mkdir -p` must fail the case. A root caller skips with a message. The target programs and their timings run on no host. |
| `check-flash-device-bounds` | The production flash drive/partition index predicate compiles as strict C17 with address and undefined-behavior sanitizers and is exercised over all 256 encoded device minor values. A mutation that accepts the first invalid drive calibrates rejection. The same test holds the chip identity helpers of `flash.h` (an all-zero or all-ones reply refused, the capacity byte accepted only at 15h, the serial string as the unique ID in hex with the `-rp2040` suffix and its fallback), and three mutants calibrate them. The host test validates the predicates; it does not execute block strategy dispatch, the SSI exchange of `flash_cmd()` or flash hardware. |
| `check-loader-stamp` | The PicoCalc UF2 loader's flash limit (`sys/arch/rp2040/dev/loader_stamp.h`, compiled unchanged with `-Wall -Wextra -Werror`). The stamp decode must leave the whole chip writable without the magic 0xe98cc638 at flash 0x110, whatever word 0x114 holds; take a 4 KB-aligned stamped limit in [0x101a0000, 0x101fc000] as the writable end (0x101fc000 gives flash offset 0x1fc000 and a 368 KB fl1, that offset less 0x1a0000; 0x101a0000 leaves fl1 absent), for each of the 93 such limits; and fail closed for a misaligned limit, one at or below the end of the kernel's 128 KB, one that cuts the root below 0x101a0000, one inside the loader's top 16 KB (0x101fd000 up to the whole chip at 0x10200000), below the XIP window, past the chip or written as a size, so that no erase or program is admitted anywhere. `flash_write_admitted()`, the bound `flash_erase()` and `flash_program()` apply before any boot ROM call, must agree with a 64-bit oracle over every offset to 2 MB + 128 KB at 4 KB granularity (lengths to 128 KB) and 256-byte granularity (lengths to 16 KB) and at every accepted limit, refuse the off-by-one cases at the limit, a zero length, sums that wrap 32 bits and the kernel region, and refuse everything before the stamp is read (a zero end). The production raw swap writer (`flash_swap.c`) runs over a whole-chip NOR model whose erase and program apply the same bound: an image ending at the limit lands, one that crosses it and a rewrite through the spare sector stop with one refusal, every write above the limit is refused, and the top 16 KB stays byte-identical. `flash_swap_extent()` must cap an end past the chip at 384 KB. `loader_layout_decode()`, the layout `flash_limit_init()` applies, must give the whole chip, a 384 KB fl1 and GizmoBSD's own boot2 without the magic; the stamped end, a fl1 that ends at it (368 KB at 0x101fc000) and the loader's boot2 for each accepted limit; and the fail-closed end, no fl1 and the loader's boot2 for a bad limit, since the magic alone says the loader's second stage occupies flash bytes 0-255. fl1 is the swap device whenever no PSRAM probes, so swap ends at the stamped limit with every other flash write. `tests/loader_stamp/check_choke.sh` requires `flrom.erase` and `flrom.program` to be called once each, inside `flash_erase()` and `flash_program()`, after the bound; `flash_limit_init()` to decode the stamp words with `loader_layout_decode()`, set `flash_write_end` and `flswap_bytes` once each from that layout and restore the XIP divider only when the layout names the loader's boot2; `flash_enter_xip()` to restore it after the loader's boot2; and `SSI_XIP_CLKDIV` and `SSI_XIP_SAMPLE_DLY` in `flash.c` to equal the divider and RX sample delay `boot2/boot2_w25q080.S` programs. Twenty-two mutants must fail once the shipped sources pass (the bound with `<=`, a bound on the offset alone, the magic ignored, any limit accepted, an unaligned limit accepted, a limit that cuts the root accepted, a limit inside the loader's 16 KB accepted, a fail-open fallback, a swap extent that ignores the limit, a swap extent without its cap, either primitive without its bound, the whole chip made writable at init, fl1 kept at full size at init, the layout never decoded at init, a layout that keeps the full swap region, one that restores the loader's boot2 only for a valid limit, one that reports every stamp valid, either divider restore dropped, the loader's divider 4 restored, a different sample delay); a mutant that does not compile is an error, not a kill. The gate proves the arithmetic and the source wiring; it leaves the boot ROM routines unexecuted, and the stamped boot itself is not booted here (`sys/arch/rp2040/doc/PICOCALC.md`, "Coexisting with the PicoCalc UF2 loader"). |
| `check-clock-catchup` | The production tick catch-up arithmetic (`sys/arch/rp2040/rp2040/clock_catchup.h`) compiles as strict C17 with address and undefined-behavior sanitizers against a model of SysTick with one pending bit, a 1 MHz `TIMERAWL`, `lbolt`, the time of day and a callout queue at the real `HZ`. A 45 ms masked erase advances exactly 45 ticks from every SysTick phase; nested and repeated catch-up, alternating masked and live time, a `TIMERAWL` wrap inside the window, a late tick handler (never above the ticks SysTick raised, at most one lost per window) and an unarmed clock hold; the callout batch update equals `hardclock`'s per-tick walk over 20,000 random queues and leaves due callouts queued for `softclock`. Seven calibrating mutants must fail: no catch-up, the pending tick counted twice, the record not advanced, the wrap ignored, no carry into seconds, a head-only callout decrement and an unarmed clock counted. A source-wiring check requires `clock_catchup()` before every `splx(s)` in `flash_erase`, `flash_program`, `fl_checkpoint`, `fl_trim`, `fl_raw` and `flstrategy` and a calibrating copy without the calls must fail it; a second one requires `monoclock_advance(owed)` inside `clock_catchup()` (`sys/arch/rp2040/rp2040/clock.c`), which advances the monotonic clock that orders `ITIMER_REAL` deadlines, and a copy without that call must fail it. The host test does not execute SysTick, the timer or the boot ROM. Board check: `tests/rp2040/clock_catchup/board_clock_catchup.py` compares `date` against the host across a dd-and-sync workload on the flash root (prediction: excess drift near zero; without catch-up, at least 44 ms per sector erase); it needs `GIZMOBSD_BOARD_CLOCK_CATCHUP=run`. Before measuring, the script requires a shell to answer `echo SHELL` on the console, logging in as `operator` with an empty password from `login:` or `Password:`, and a console with no shell in 60 s leaves the run inconclusive. The script ends PASS (0) when the whole excess interval, propagated from the three offset measurements, lies within a tenth of that floor, FAIL (1) when it lies wholly outside or when the board clock fell behind or ran ahead during any of the three `date` loops. A loop whose per-line bounds are disjoint is followed by a probe of 40 request-bounded samples: the host sends each `date` and stamps the send and the arrival, each request carries a numbered marker, its date line must be the only one between the echo of the command and that marker, and an unanswered or ambiguous request leaves the measurement inconclusive, so the line was made between them and a steady clock's offset lies in every interval (send - value - 1, arrival - value] whatever the console's delay; intervals with no common point fail the check with their gap as the least time the clock moved, reported as falling behind or running ahead by which sample binds each bound, and intervals that share one leave the measurement inconclusive as a delayed line. On the shipped kernel the probe's round trips run 1.28 .. 1.68 s and its intervals share a window of 1.34 .. 1.46 s over three runs. The script is inconclusive (2) otherwise: for a loop whose bounds are disjoint while its probe shares an offset (a delayed line) and for a workload whose `dd` writes were not all reported. `tests/rp2040/clock_catchup/test_board_scripts.py`, run by `check-clock-catchup`, exercises that logic and the dc and bc console framing of `board_dcbc_smoke.py` on synthetic input and a stub console, each against its defective form. Observed on one board: excess intervals of +0.160 .. +0.481 s (24 passes) and -0.043 .. +0.316 s (12 passes) with the shipped kernel, and 23 times the floor with the catch-up disabled (`docs/research/picocalc-session-handoff.md`, "Board runs"); with the catch-up disabled the request-bounded probe fails the baseline loop, the board clock falling behind by at least 14.2 s across 40 date lines. |
| `check-config-generated-sync` | A generator built from the tested host sources regenerates the PICO, PICO_DIAG, PICO_UART, PICOCALC, PICOCALC_LEAN, PICOCALC_LEAN_DIAG, PICOCALC_SD and PICOCALC_SD_DIAG Makefiles byte for byte in private trees, and requires the PICOCALC_LEAN Config to equal the PICOCALC Config with its board line and without `options DEV_ADC`, `options DEV_GPIO`, `options DEV_LCDGFX`, `options DEV_PCM` and `options CAPACITY_STATS`, the PICO_DIAG and PICOCALC_LEAN_DIAG Configs to equal the PICO and PICOCALC_LEAN Configs plus their board lines and the diagnostic options `options SYSTRACE` and `options CAPACITY_STATS`, the PICOCALC_SD Config to equal PICOCALC with its board line, linker script and SD root, without `options TRIM_ON_FREE` and `options FLASH_ROOT_FTL`, plus `options SYSTRACE`, `options LCD_PANELTEST`, `options LCD_GFX_EXT`, `options DEV_GPIO_PWM`, `options LCD_VT` and its table sizes, and the PICOCALC_SD_DIAG Config to equal PICOCALC_SD plus its board line, `options PICOCALC_SD`, `options DIAGNOSTIC`, `options "GLOBAL_DEBUG=9"`, `options STORAGE_STATS`, `options DIAG_STATS`, `options CONSOLE_MIRROR_UART` and `makeoptions COPTS="-Og"` (config(8) lacks an include directive). All three PicoCalc Configs carry `NMOUNT=3`, the third slot being the mount of the PSRAM `/tmp` RAM disk (`/etc/rc.rp2040`); the lean and diagnostic rows describe no mount-count difference. A removal the base Config no longer carries is refused. Each of the nine Configs carries `options FLASH_ROOT_FTL` exactly when its root is on fl0a. The gate retains production board identities and compares comments, barriers, options, source lists and flags without normalization. Mutation controls reject stale template/Config/file-list/output combinations, a variant Config that drifts from its base, lacks a kept device or a diagnostic option, or carries an unlisted one, a lean kernel that carries a removed device or diagnostic option, a full Config that lacks a directive the lean kernel removes or regains `SYSTRACE` or `LCD_PANELTEST`, an SD Config without `SYSTRACE` or `LCD_PANELTEST` or with `TRIM_ON_FREE` or `FLASH_ROOT_FTL`, a flash-root pair without `FLASH_ROOT_FTL`, a lean, diagnostic or full PicoCalc Config that lowers `NMOUNT` to 2 (and the same table expressed as a declared removal and addition, which the production rows reject), missing inputs or outputs and generator failure; synchronized edits, unrelated source edits and concurrent isolated generation pass. |
| `check-config-reconfig-stop` | config writes `CONFIG_CKSUM`, the POSIX `cksum` of the `Config` it read, into each compile Makefile, and `Makefile.rp2040` and `Makefile.stm32` compare it with `Config` when make reads the Makefile. Every tracked compile Makefile must carry its `Config`'s cksum, which also holds config's CRC to the system `cksum`. Each skeleton's check runs in a scratch directory with a fake config: an unchanged `Config` builds, a touched but unchanged one regenerates and builds, a changed one stops before any recipe in compat and `-j4` mode, with no goal and under `-V` and `-k` (with and without `.MAIN`, which `Makefile.stm32` lacks), and with `clean` or `clean-all` beside a build; `make reconfig` alone rewrites the Makefile and the next build passes, `make reconfig all` stops, and `make clean` and `make clean-all` alone run. Seven mutants (the cksum test removed, the empty goal list skipped, goals tested with `make()`, `reconfig`, `clean` or `clean-all` refused, `reconfig` allowed beside a build) must each fail their named scenario. |
| `check-config-include-order` | The actual template and production `SYSTEM_DEP` declarations and include-link recipes hold include creation behind configuration, and host compilation behind include creation. A controller holds each prerequisite group until the expected event; removing either barrier must produce its specific premature-execution verdict. Deadline expiration is an infrastructure error. |
| `check-warning-policy-host` | enabled warnings are fatal through host tools and host-only overrides, even when CFLAGS is replaced; every WARNLEVEL assignment precedes its sys.mk include and names a level warnings.mk accepts |
| `check-icode-relocation` | GCC and Clang assemble the process-1 entry image for Cortex-M0+. The verifier checks the privilege-transition instruction sequence, the copied PC-relative path and argument-vector addresses, the system calls, the strings and the argument-vector contents; address, opcode and vector mutations must fail. The gate checks object bytes and relocation arithmetic. Board boot and privilege enforcement require separate execution evidence. Firmware CI runs the gate in `check-cross`. |
| `check-debug-paths` | `tools/check_debug_paths.py` evaluates each route's own compile command with `bmake -V`. For `bin/echo`, `usr.bin/smlrc` and the PICO kernel it compiles a C probe with `-g` under the route's `DEBUG_PATH_MAP` (`-fdebug-prefix-map` of the checkout to `.`, set in `share/mk/sys.mk` and `sys/arch/rp2040/conf/Makefile.rp2040`) and with it emptied: the mapped object carries DWARF without the checkout path, the unmapped control carries it, and the two match once `objcopy --strip-debug` removes their debug sections. For `lib/libc_aout/libc`, whose `-B` selector puts the tree's Thumb assembler ahead of the cross toolchain's, it assembles a `.S` probe mapped, unmapped and with `-g` into one byte-identical a.out object without the checkout path, because GCC forwards `--debug-prefix-map` to the assembler for every `.S` file and `usr.bin/as` consumes the operand. A stand-in assembler that reads the forwarded operand as a second source file assembles the unmapped probe and fails the mapped one with `too many input files`, which calibrates the route check. Cross-compile evidence for four probes; it does not inspect a full build's objects |
| `check-time-binding` | `tools/check_time_binding.py` reads the undefined symbols (`nm -A -P -u`) of every 32-bit ARM ELF relocatable object the last build left under `bin`, `sbin`, `usr.bin`, `usr.sbin`, `libexec`, `games`, `benchmarks` and `lib` and fails when one references a 32-bit time entry point: a name a `__TIME64_NAME()` declaration under `include` and `sys/sys` binds (24 names, among them `stat`, `time`, `ctime`, `gettimeofday`, `select` and `utimes`), which a unit at the default 64-bit view of `sys/sys/_time_t.h` reaches only as `__NAME64`. `lib/libc` is excluded, since its members other than the 64-bit ones are compiled with `_TIME_BITS=32` by design (`lib/libc/Makefile`), as are `lib/libc_aout`, whose members are a.out, and `usr.bin/smlrc/tests`, whose companion objects call the narrow names beside a Smaller C object. No header name, no ARM object or an `nm` failure is an error, not a pass. `tools/check_time_binding_test.py` calibrates the check with the cross compiler: a unit calling `time()` at the default view passes, the same unit built with `_TIME_BITS=32` and a unit declaring `long time();` by hand are each rejected for `time`, and a host object is skipped. Build-product evidence for the objects present when it runs, so it follows `build`; the linked a.out cannot carry the evidence, because `tools/elf2aout` writes `a_syms = 0` and a wide program links both symbol sets through its wrappers |
| `check-sh-gnu17` | The production shell compiles for Cortex-M0+ as GNU17 with `-Wall -Wextra -Werror` and optimized code generation. The optimized build is the deciding `-Wclobbered` evidence because longjmp-spanning state depends on the optimizer's data-flow analysis. A separate optimized `-fstack-usage` build measures static frames without changing the production objects. Compilation and static-frame measurements establish neither runtime peak stack and heap use nor board behavior. |
| `check-sh-c17-contracts` | The 28 production shell translation units compile for Cortex-M0+ under strict ISO C17 with pedantic errors, full prototype and old-style-definition diagnostics, and warnings as errors. The target then compiles the GNU17 contract and links the production shell. The contract binds typed string, argument-vector and descriptor execution-input declarations to exact function-pointer types; an incompatible declaration fixture must fail under each language mode. The gate establishes declaration and language acceptance for active production branches. Other shell pointer-width assumptions, runtime peak memory and board behavior remain open. |
| `check-sh-editor` | The shell editor and passwd-name host tests compile both the termios editor branch and the file-reader branch under strict C17 declaration diagnostics, then execute 12 editor and 10 passwd-name behavior cases. The host gate does not execute the target terminal driver or board console. |
| `check-build-failure` | a failed step cannot pass as success: lib/Makefile's all target enters every subdirectory even when the directory's mtime is not older than the make, which bmake otherwise reads as up to date against FRC and skips (the case dates the directories an hour ahead; before the subdirectory targets were phony a clean in the same second as the build left lib/startup-arm unentered and lib/crt0.o missing); its install loop stops at the first failed child and its clean loop visits every child and keeps a failure; the kernel link recipe, lifted verbatim from the generated PICO Makefile, stops at a failed newvers.sh, vers.c compile, size, objcopy, objdump or picotool, publishes no finished artifact from a failed step, tells an absent picotool from a failed one, and rejects an explicit unix.uf2 request without a working picotool. The kernel-stamp fixture forces configuration, optimization and compiler changes against newer objects, checks unchanged-option reuse including a target-dependent linker map flag, checks that `-n` and `-V` leave the objects and stamp untouched, and rejects mutants that omit compiler options or retain old objects. Every tool is a journaling stub that fails on request, and each negative case asserts the stub's own failure sentence, so the intended step is proven reached. The default-target fixture builds unix after option changes for the template and all four generated Makefiles and rejects a missing-directive mutant. The kernel version fixture also rejects an injected build-host identity and requires the release, configuration and revision in generated C. The suite fails on the tree before the fix by behavior, not by a missing fixture |
| `check-analysis` | The 2.11BSD mapper pins donor and recipient commits, retains relocated and absent paths, preserves NUL-delimited filename bytes, inventories merge parents, and distinguishes Git failure from absent entries. Calibration shows child-like defective text and parent-like equivalent text remain textual candidates, with semantic dispositions outside the tool. Dirty files and refs advanced after resolution leave the pinned comparison unchanged. The semantic-ledger verifier authenticates the retained tested-integration commit object against the landed tree, reads source and inventory blobs through both identities, derives receipt expectations from those pinned bytes, and checks row membership, dependencies, open next actions and its Markdown projection. The report sanitizer validates the original hosted hash and recognized path forms, then produces a deterministic derivative without hosted absolute paths. The verifier authenticates that derivative and requires the exact 62 pinned variants, each with PASS, owner, width, capability, invocation, executable path and hash, and expected/actual exit; selected ledger receipts join those rows. The retained donor Git objects authenticate selected ancestry, patch-ledger attestations and original source paths without a live donor checkout; they do not independently validate every numbered patch or the recipient semantics. Pinned Makefile recipes bind each executed row's regression source to its executable and inventory run recipe through a target prerequisite or a same-branch recursive submake before execution. They check active helper includes, the final compiler producer, shell-comment boundaries, expanded in-file width flags, the pinned `ILP32=-m32` value and umount's intermediate `gate.o` link. The recipe witness applies to the named immutable Git inputs; a rewritten Makefile needs a new identity, review and execution receipt. These checks establish retained-evidence and ledger integrity rather than semantic truth, bit-identical historical builds or whole-series coverage. |
| `check-sus-discovery` | The API candidate scanner requires explicit DiscoBSD and 4.4BSD roots, rejects a missing root or required scan subtree, and emits path-independent deterministic JSON. Paired fixtures distinguish a declaration-only API from a definition stored under a different source basename while leaving linkage and behavior unassessed; comma-separated declarations and conditional definition alternatives remain visible, while comment, string and call-only text cannot create fixture APIs. The selected-image utility ledger checks 107 unique names against `mi.rp2040`, textbox/utilbox/box dispatch, the Bourne-shell builtin and execution tables, source ownership and named behavior cases and gates. Mutations that move textbox names to utilbox, substitute unrelated direct or alias source owners, claim a missing Bourne builtin or shell behavior case, replace the `newgrp` external-dispatch case or duplicate a name calibrate rejection. The gate proves bounded discovery and ownership consistency; it does not establish whole-system SUS conformance or execute an external 4.4BSD checkout. |
| `check-sus-requirement-corpus` | The committed Issue 7/Issue 8 corpus pins the official archive identities and 1,617 structural entity rows: 104 Base Definitions pages, 1,329 System Interfaces pages and 184 utility or special-builtin pages. The verifier checks canonical order, edition membership, counts, row hashes, requirement-facet taxonomy, 107 selected-image utility names, seven explicitly classified extensions and every bounded RP2040 mapping's entity and evidence paths. Negative controls mutate the entity count, row hash, duplicate identity and mapped entity. An optional archive-backed invocation additionally checks both archive hashes and regenerates every entity from safe member names. The default host gate validates the copyright-safe committed corpus; it does not carry standards prose, decide option applicability, execute behavior or establish Issue 7/Issue 8 conformance. |
| `check-dpucp-profile` | The DPUCP-2024 verifier accounts for all 1,518 Issue 8 entities and all 152 Issue 8-only entities inside the 1,617-row union. It checks stable identities, citations, state vocabularies, conservative option handling, deterministic row order and hash, registered executable witnesses, mandatory witnesses for closed rows, and deciding actions for open or blocked rows. The `command`, `getopts`, utility `printf`, and `logname` rows remain partial and open while binding their measured host evidence to registered executable witnesses. The first hardware release is the exact ordered set of shell `command`, shell `getopts`, utility `printf`, `readlink`, `realpath`, `uudecode` and `timeout`; every member must retain an implemented Issue 8 row, nonempty evidence and a witness with the exact command, evidence class and calibration artifacts. Schema 3 distinguishes unreviewed implementation rows from witnessed absence claims and binds current physical budgets to contiguous production linker regions; the built `flashimg -c` supplies the logical Dhara capacity check. Historical receipts retain their recorded limits. Schema 3 also binds profile version 2024.3 and the seven later compatibility families to exact Issue 8 authority sets, option-boundary kinds and owner sets, Base residuals, dependencies, minimum useful subsets, hardware feasibility questions, screening footprint estimates, deciding experiments and existing repository sources. Fifty-three mutation controls reject physical-budget drift, Boolean limits, unsupported or overlapping linker regions, malformed capacity reports, unreviewed evidence or closure, unwitnessed absence claims, missing and duplicate rows, Issue 7-only admission, unknown states, unsupported option exclusions, unwitnessed closure, absent next actions, count and hash drift, mismatched witness evidence, removal of the `logname` host and multicall binding, substitution of its known-bad fixture, a POSIX conformance claim, profile-version drift, missing, reordered, duplicate or unknown first-release members, absent first-release implementation or evidence, first-release row/witness drift, first-release command or calibration substitution, a missing family set or contract field, an unknown family option boundary, family-authority or owner drift, an empty dependency closure, a missing family source, incomplete footprint surfaces and an absent deciding experiment. The logname behavior gate rejects an effective-user implementation that delegates to `whoami`. The profile gate establishes ledger and roadmap consistency; the registered gates execute the behavior witnesses separately. Screening footprint classes are planning evidence rather than measured byte counts. The profile claims neither POSIX nor UNIX conformance. |
| `check-dpucp-board-acceptance` | The retained physical-board record binds source and profile-contract commits, exact kernel and root UF2 identities, UF2 intervals, toolchain versions, the one approved flash execution, the by-id and resolved console identities, bounded runner settings, terminal receipt and transcript hashes, all thirteen observed cases, evidence-class attribution and residual uncertainty. Seventeen mutations reject schema, profile, evidence-class, source, surface-order, artifact, flash-count, host-path, runner-state, dropped-output, case-set, case-status, case-output, exact-case-command, Renode-promotion, residual and conformance-claim drift. The gate validates the checked-in record; it does not reopen the serial device, replay the external raw transcript, infer Renode execution, measure runtime stack or heap peaks, or close any complete POSIX requirement. |
| `check-multicall-composition` | The cross graph separates shared-product composition gates with `.WAIT`; the gate builds the selected board's root image (`${FSIMG}`), passes it to the checker as `--root-image` (the retained receipt keeps `distrib/rp2040/sdcard.img` as its historical identity), and sequentially relinks the live discovered RP2040 multicall boxes plus `/bin/sh`. Discovery scans Makefiles that include `share/mk/multicall-bss-overlay.mk`, reads `BINDIR` and `PROG` through bmake, and joins the installed `BINDIR/PROG` paths to the manifest's packed hard-link targets. `/usr/bin/compress` and `/usr/bin/stevie` are explicitly declared non-multicall targets; an undeclared target or a discovered box without manifest links fails. `--list-boxes` supplies the root relink loop, and the same discovered boxes plus the shell supply live archive consumers. The recipe deletes every map before relinking, requires a nonempty replacement and timestamps it after a.out conversion; the checker rejects a map older than its binary and checks `${LINK_MAP_FLAG}` only in recipe lines. Exact replay requires matching retained source digests and recorded ARM compiler, ARM linker and bmake versions, then compares live membership, sizes, archive members and root counters with the retained ledger. Source or toolchain drift selects live mode and prints the changed paths or toolchain diagnostic. Live mode reads `TOOLS`, `BUILTIN_TOOLS`, `ALIASES` and `UNSHIPPED_TOOLS`, requires disjoint dispatch sets across boxes, validates shipped dispatch names, and requires every unshipped dispatch name to appear in the live declaration. Every box declares an empty unshipped list in the measured tree. Both modes bind installed basename to `PROG` and installed path to `BINDIR/PROG`. The gate resolves standalone applet directories with the box search order, rejects a resolved directory without a Makefile, builds every live primary tool, measures boxes and tools with `hsaout -s`, and requires strictly positive per-box packed-block savings. Live maps must contain libc members; the gate reports member deltas, checks fixed root geometry, block arithmetic, and positive free blocks and inodes. The live-mode pass line prints the live box count, shipped-name count and free blocks beside retained values; exact replay prints retained values. Both modes validate retained ledger structure, digests, receipt hashes, arithmetic and source-blob identity. Nineteen ledger mutations and eight Makefile structure controls remain calibrated. Eighteen document-level fixtures exercise exact byte replay, source drift, unknown dispatch, strict block savings, missing and comment-only map flags, zero free blocks, unlisted packed targets, boxes without manifest entries, dropped links, executable identity, stale maps, overlapping dispatch, a `program2` decoy without a Makefile, added-box archive coverage, changed `BINDIR`, explicit unshipped declarations and measurement of the named board image rather than the receipt path. The gate establishes static composition and packed-image accounting; runtime stack and heap peaks, packed-root execution, Renode behavior and physical-board behavior remain separate evidence classes. |
| `check-dpucp-donor-ledger` | The DPUCP-2024 donor verifier preserves eight historical repository pins and eleven historical candidates, admits declared revision-specific pins and candidate bindings, and checks each source repository, path, SHA-256, license, behavior, invariants, algorithm, dependency closure, C-language boundary, C17 rewrite, expected archive members (an empty list only for a candidate `HEADER_ONLY_CANDIDATES` names, and a named one must have an empty list), size surfaces, disposition and deciding gate for 23 selected mechanisms. The 20-repository inventory records 18 fetched development tips and two unresolved immediate authorities; 16 inventory mutations reject denominator, time, identity, credential, receipt, preservation and unsupported synchronization claims. Two fixture revisions authenticate different bytes at the same path even with a dirty checkout; cross-revision hash substitution rejects. The inventory preserves failed attempts as observations and validates successful retries separately. The shell, utility-printf and recovery utility growth exception records bind exact kernel, process-window, executable-composition, archive-member inventory, a.out header arithmetic and packed-root arithmetic to machine-readable evidence; runtime peak stack and heap remain unmeasured, and independent approval remains mandatory before merge. The process-control and timeout records bind source hashes to retained Git commits and report live drift separately; seven retained-source controls reject changed digests, unavailable objects and unsafe or ambiguous identities while preserving historical records after live edits. The process-control prerequisite record binds source hashes, supervised terminal receipts, both kernel variants, retained parent and candidate rows for every OMAGIC program, full and reduced libc payloads, and packed-root arithmetic without promoting timeout; eight process-control measurement mutations reject kernel-delta, summary-only program comparison, placeholder program and receipt digests, one changed program field, root arithmetic, archive-payload drift and blank full-ELF digests. The recovery record also binds map and binary identities, the target-native link-map seam, static realpath frame classification and the rejected standalone composition. The printf calibration mutates utilbox arithmetic, a.out size, archive-member count, root accounting, and shipped-form selection; six recovery mutations reject textbox arithmetic, a.out size, root accounting, shipped-form, archive-count and dynamic-stack drift. The donor-ledger suite requires its documented mutation count to match the executed controls; 44 mutations reject candidate-set, requirement-binding, provenance, path, hash, license, semantic-field, archive-expectation, size-state, size-evidence, decision and conformance-claim drift. The archive controls require ripgrep in addition to Git and the caller-selected Python; the Linux firmware job installs it explicitly. The archive frontier additionally accounts for 13 named roots and 23 selected source/package investigations. Eighteen schema mutations and fourteen file/container/member/inventory failures calibrate its boundary; byte identities and path/size observations remain separate from semantic acceptance. The normal host gate validates both committed ledgers without requiring the external research workspaces. An explicit `${PYTHON} tools/check_dpucp_donor_ledger.py --workspace "${BSD_WORKSPACE}"` additionally reads each file from its pinned Git object and verifies its SHA-256; that caller-selected workspace check is research evidence and stays outside CI. Promotion leaves each DPUCP row open, and the record claims neither POSIX nor UNIX conformance. |
| `check-c17-source-denominator` | The schema-2 ledger accounts for every tracked C and header path exactly once and records a deterministic source kind, build surface, required language mode, extension policy, risk family, separate risk tier and seven lexical hazard-candidate families. Macro replacement tokens participate in discovery while comments and literals remain blank. Twenty-one calibrated failures reject missing, duplicate, unsafe, unknown, unwitnessed, fabricated, source-drift, stale-count-report, closure-bootstrap, invalid-refresh, temporary-write and replacement-failure states; each rejected mutation preserves the destination bytes. The 543 excluded rows retain exact quarantine hashes. The ledger records 93 accepted, 58 migration-open and 1,931 unreviewed rows; both open states retain their deciding migration units. A candidate-free lexical result is discovery evidence rather than semantic clearance. |
| `check-c17-compile-profiles` | The existing case-folding mechanism compiles with strict C17 and warnings as errors on the host and with `-std=c17 -pedantic-errors` for Cortex-M0+, where a target-only GNU statement expression calibrates rejection. Both complete kernels then compile and link with their generated GNU17 freestanding PICO and PICO_UART commands. The target composes compiler evidence and leaves the classification state unchanged. `check-c17-smaller-c` runs the native compiler suite separately; its result establishes neither ISO C17 acceptance nor the production kernel build. |
| `check-aout` | sys/sys/exec_aout.h's midmag macros and the layout check exec runs before committing to an image |
| `check-native-linker` | Host compilation of the production native linker checks 456 complete/truncated reader, section-span, and padding inputs under UBSan, once with the segment buffer and once with the buffer sized zero so that relocation patches the output file (912 runs), and rejects thirteen reader/bounds mutations. Real assembler/linker commands check absolute and text branch targets, exact displacement bounds, signed addends, data-word imports, two partial links with caller movement, existing symbol capacities, file/member extents, symbol-table boundaries, and output header sizes. Seven compiled relocation/container mutations must reach their named rejection, including an absolute lookup incorrectly capped at the undefined-symbol limit. The native import fixture links all diagnostic callable names in one object and checks each pointer, final segment boundaries and common storage. The gate belongs to `check-host` and its hosted workflow owner; it requires the built native assembler, host C compiler with UBSan, and Linux pkg-config/libbsd development files. Evidence covers host link results, not target execution, flash veneers, or resource approval. |
| `check-as-ld-scratch` | The assembler and linker are compiled from the tree and run on the six assembly inputs `tests/as_ld_scratch/gen_inputs.py` writes (a small, a mid-size and a 45 KB-text module that outgrow, respectively stay inside and pass the assembler's 32 KiB stream budget and the linker's 32 KiB relocation buffer, three archive members, relocated words, literal pools, strings, common and local bss). Eighteen outputs (objects with and without `-x` and `-X`; executables with `-s`, `-x`, `-X`; partial links with `-r`; a link of a partial link) must hash to the values of `tests/as_ld_scratch/expected.json`, recorded from the tools of commit 270422ca, which kept every segment in temporary files; the same eighteen are produced again by builds with stream budgets of 1024 and 0 and relocation buffers of 4096 and 0, the fallback paths. `strace` counts the `write`, `lseek`, file-creating `open`, `unlink` and `ftruncate` calls of one assembly (2, 3, 1, 0, 0 against 95, 306, 14, 12, 6 before) and of two links (4, 46, 1, 0, 0 for a link of three objects against 124, 398, 5, 3, 0 before; 7, 36, 5, 3, 0 for a `-r` link against 84, 265, 7, 5, 0) under ceilings in `check.py`. Calibration: the zero-budget assembler, the zero-buffer linker and a linker that sends its symbol records through a temporary file again (3 creations, 1 unlink) produce the identical bytes and exceed the ceilings, and a linker whose data region starts four bytes late changes ten outputs. Every good variant must exit 0 for each assembly, link and measured run; a linker that writes the right bytes and exits 3 is rejected. As a non-root user the gate also assembles and links under umask 0222 (output created 0444) and requires success, the base linker's bytes and mode 0555; a linker with a plain `r+` reopen and no owner write access fails it (the umask case prints SKIP as root). The gate is Linux only and needs `strace` (package `strace`; the firmware job installs it): a macOS host prints a SKIP and a Linux host without `strace` or with ptrace denied fails. It counts host system calls, not file-system block writes on the board; the board's root counters (`flash-traffic-per-workload.md`) are the measurement of those. |
| `check-fs-stress` | tools/fsutil, the host filesystem library every root image is built with: files across each indirection boundary, a free list fragmented by out-of-order deletes, a volume filled until it refuses, and the tree's own checker required to report a clean image after each round |
| `check-fsck-inode-range` | sbin/fsck built for the host at ILP32 from the program's own sources and the tree's headers, run over images made by the tools/fsutil library whose highest-numbered inode is in use. The i-list holds inodes 1 through `imax` inclusive, as `ialloc()` in sys/kern/ufs_alloc.c scans it and as fsutil numbers it, so every range test in sbin/fsck reads `ROOTINO <= ino <= imax`. Twenty-six scenarios fill a 32-inode volume (the last below uses 96): a regular file at inode 32 and an empty directory at inode 32 pass `fsck -p` with the file count fsutil reports less the legacy inode 1; an unreferenced file at inode 32 is reconnected by `fsck -y` and the image then passes `fsck -p`; with lost+found renamed and inode 32 the only free inode, `fsck -y` creates lost+found there and the image then passes `fsck -p` with one more file; with lost+found at inode 32, `fsck -y` finds it and reconnects an orphan into it; an unreferenced directory with a file inside it at inode 22 is reconnected into lost+found by `fsck -y` and the image then passes `fsck -p` with no unreferenced inode left; three layouts of unreferenced directories whose `..` entries lead round a cycle are reconnected into lost+found by `fsck -y` within ten seconds (`bounded.py` stops a looping fsck and fails the scenario): two directories naming each other at inodes 31 and 32, the same pair at inodes 30 and 31 below a freed padding file, and a third directory, at the lowest inode, whose `..` names a member of that pair; `pass3()` ends the climb along `..` at the directory whose `..` names the starting inode, or after `imax` steps, and climbs again from the starting inode while it is still unreached, because the directory the climb stopped at need not lead to it and the ascending loop has passed it by; every directory must resolve under lost+found through `image_gen --lookup` and the image then pass `fsck -p`; an unreferenced directory whose `..` holds 0xff0000, above `imax`, has the entry taken for damage by `fsck_readdir()` (its slot merges into the record of `.`), is reconnected by `fsck -y`, and has `..` laid out by `pass2check()` in the remainder of that record, which the following `fsck -n` and `fsck -p` accept with a byte-identical image. with lost+found renamed and every inode in use, `fsck -y` reports `SORRY. CANNOT CREATE lost+found DIRECTORY` (`allocdir()` returns 0 when `allocino()` finds every inode taken, where `ginode(0)` ended the run), clears the orphan and the image then passes `fsck -p` with one file fewer; tools/fsutil's own checker (`fs_check()` through `image_gen --fix`) reconnects an orphan into lost+found in three layouts: lost+found at inode 32 (where `find_inode()` in tools/fsutil/check.c refused the highest inode and reported "SORRY. NO lost+found DIRECTORY"), lost+found at inode 32 whose first block ends in an empty entry (the entry `make_lost_entry()` reuses), and the lost+found `fs_create` wrote, which holds "." and ".." alone and takes the new entry from the slack of ".." as `direnter()` in sys/kern/ufs_namei.c does (the earlier function filled only empty entries and reported "SORRY. NO SPACE IN lost+found DIRECTORY", and left `namlen` unset, which the next `fsck -p` reports as `DIRECTORY CORRUPTED`), and each repair must leave `/lost+found/#NNNNN` resolving to the reconnected inode through `image_gen --lookup`, because fsck accepts an entry with an empty name; a second fsutil report is clean and a `fsck -p` of the host fsck over the repaired image passes with the file count fsutil reports and leaves the image byte-identical; a lost+found whose ".." record runs 512 bytes past its block makes fsutil report "SORRY. NO SPACE IN lost+found DIRECTORY" and leave the record unsplit; an unreferenced directory whose ".." still names a reached directory (/, the state `drop_name()` leaves) is reconnected by phase 3 of `fs_check()`, as `pass3()` in sbin/fsck does for the topmost unreached directory of a ".." chain, and a reconnected directory is rescanned, so that `/lost+found/#00022` resolves, its ".." resolves to lost+found, its file resolves through it (`/lost+found/#00022/inner`) to the inode number the layout printed for `/d00/inner` before the directory lost its name, no file is reconnected a second time under its own name, and the second fsutil report and the `fsck -p` run find the link counts, `UNREF` and `BLK(S) MISSING` checks all clean (the earlier phase 3 reconnected only a directory whose ".." was missing, so phase 4 cleared this one and reconnected its file alone, leaving a block that the free list no longer held); the same holds for a directory holding a subdirectory that holds a file, where the subdirectory has the lower inode number and phase 3 reaches it first, follows its ".." to the outer directory and reconnects that one; an unreferenced file with no lost+found to take it is cleared, its blocks leave `used_blocks` as they leave the block map (`clear_inode()` passes the counter to `pass4()`), so that phase 5 sees the shortfall and salvages the free list, and `make_free_list()` restarts the superblock's free block count, so that a following `fsck -p` finds neither `BLK(S) MISSING` nor `FREE BLK COUNT WRONG IN SUPERBLOCK` and leaves the image byte-identical, and the superblock's free-inode count (`image_gen --inodes`) rises by the one inode cleared, which phase 5 stores as the i-list less the inodes phase 1 found allocated; a sound free list under a superblock free-block count one too high, and a free-inode count one too low, make fsutil report `FREE BLK COUNT WRONG IN SUPERBLOCK` and `FREE INODE COUNT WRONG IN SUPERBLOCK` as `pass5()` in sbin/fsck does for the blocks, store the traversed counts, and leave an image whose next fsutil report and `fsck -p` are clean; a lost+found grown to two blocks by sixteen-byte entries that leave the first block without room takes the orphan's entry in its second block; a lost+found with room for one entry and two orphans takes the first, reports `SORRY. NO SPACE IN lost+found DIRECTORY` for the second and clears it, so exactly one `#NNNNN` name resolves, the free-inode count rises by one and the next reports are clean; unreferenced directories whose ".." entries form a loop lack a topmost directory, so the climb of phase 3 ends where the chain returns to the directory it started from and reconnects that one, repeats for a start that only leads into a loop (the chain-into-loop layout, whose start has the lowest inode), and ends after `last_allocated_inode` steps as a backstop; every directory of the loop resolves under lost+found, including the lower of two directories at the two inodes below the highest in use (the padding-file layout, where the step bound is odd and a climb that stopped at it reconnected only the higher one), and `image_gen --fix` runs under a ten-second limit (`tests/fsck_inode_range/bounded.py`, which starts it as its own process group through `run_owned` of `tools/test_execution.py` and stops the group on a timeout or a signal of the run) so that a climb that never ends fails the scenario instead of hanging the gate; on a 96-inode volume (six inode blocks, so fsck holds the i-list in two windows), a lost+found whose subdirectory has a length that is not a multiple of 1024 and whose entry names an unallocated inode is repaired while the second window is dirty, and a later pass 4 read of a first-window inode evicts that window, which must not overwrite the repaired lost+found block. Every second `fsck -p` run asserts exit status 0, no damage report, no `UNREF`, no `BAD INODE NUMBER`, none of the preen repair markers (`ADJUSTED`, `SALVAGED`, `FIXED`, `CLEARED`, `RECONNECTED`, `CREATED`, `EXPANDED`) that leave the exit status 0, and an image byte-identical to the one the repair left. Forty-one mutants rewrite the programs back to their earlier form: seven restore the pre-change inode comparison at one site each (pass 1 loop, directory entry check, `makeentry()` inode and parent, lost+found lookup, `allocino()` test, `allocino()` test and loop together), an eighth restores every range site, three restore the inode window to a full `NINOBLK` blocks (the final flush in `flush()` alone, the `ginode()` write-back alone, and the final flush with the `ginode()` read and write-back), one restores the pre-4-byte-inode `dirhead` template of sbin/fsck/dir.c (the "." entry 8 bytes long where `DIRSIZ` of "." is 12, as the kernel's `mastertemplate` in sys/kern/ufs_syscalls.c has it), one drops the zero test of `allocdir()`, one restores the 12-byte `..` slot of `pass2check()` after a merged `.` record (the block then holds 24 bytes of entries, and the next run reports `DIRECTORY CORRUPTED`), three rewrite the `..` climb in `pass3()` (the `imax` bound removed, which the chain scenario fails by the ten-second timeout; the stop at the directory that names the starting inode removed, which the two cycle scenarios fail by the order of reconnection; the second climb from the starting inode removed, which all three fail because the starting directory is cleared), one restores the exclusive bound of `find_inode()` in tools/fsutil/check.c, four restore the reconnect of phase 3 (the reconnect only for a directory whose ".." is missing, no rescan of the reconnected directory, the ".." left naming the old parent, and the reconnect of the first unreached directory instead of the topmost of the chain) three restore earlier code of the repair (the cleared inode's blocks left in `used_blocks`, the superblock's free block count kept through the salvage, and the climb of phase 3 without its step bound), a fourth restores the climb without the retry for a start that only leads into a loop, one restores neither the close of the loop on its start nor the retry, and one restores neither the close nor the step bound, two drop the phase 5 comparison of the free-block count and of the free-inode count with the superblock, one ends every directory scan after its first block, and six restore `make_lost_entry()` (the record bound that keeps a damaged record from being split, the earlier function whole, the unset `namlen` of a reused empty entry, the unset `namlen` of a split entry, the refusal to split a live entry's slack, and the split that leaves the shortened record at its full length), each run through its own image generator beside the unmutated fsck, one restores `(fs_isize - 2) * INOPB` in `ufs_df()` of bin/df/df.c and one restores `fs_isize-2` in the `bad ratio` message of sbin/mkfs/mkfs.c (each run as its own program), and two calibrate the second-run check: a link count adjustment that is reported but not stored, which a second pass reports again as `(ADJUSTED)` with exit status 0, and a `ckfini()` that rewrites the superblock on every run, which only the byte comparison catches. `INOWINDOW()` in sbin/fsck/fsck.h cuts the window at `fsmin`, because a window that reaches the data blocks behind the i-list writes back the copy read when it was loaded and replaces any directory block fsck rewrote since (the restored final flush corrupts the root directory in the orphan directory scenario; the 32-inode volumes load one window, so only the 96-inode scenario evicts a dirty tail window through `ginode()`, and it alone fails the write-back mutant); each must fail the scenarios named for it in the Makefile, and the all-restored program reproduces the boot failure (`DIRECTORY CORRUPTED`, preen exit 8). Five further scenarios read the inode counts of the same images through the host builds of bin/df and sbin/mkfs at ILP32. `df_driver.c` calls `ufs_df()`, the raw-device path of bin/df, over an image file (the program reaches it only for a special file) with `main`, `sync`, `errno` and `fprintf` moved aside, and `image_gen --inodes` prints the figures sys/kern/ufs_syscalls2.c derives from the superblock: `(fs_isize - 1) * INOPB` inodes of which `fs_tinode` are free. On a freshly formatted 32-inode volume (inodes 1 through 3 in use), on the 32-inode volume with every inode in use, on the 96-inode volume and on a volume the host-built mkfs formats, `df -i` reports the used, free and total counts the layout is built to give, where `(fs_isize - 2) * INOPB` undercounted by 16 and printed the used count of the freshly formatted volume as 4294967283. A two-block volume makes mkfs print `2/1: bad ratio`, the volume size and the inode blocks requested (`fs_isize-(SUPERB+1)`), where the earlier form printed `2/0`. The gate shares fsck's `reply()` answer for the not-a-device prompt and stubs the host services whose layouts differ (`stat`, stdio streams, fstab, passwd); the board, device nodes and mounted filesystems stay outside it. The variant `fsck.inode-range.ilp32` belongs to `check-ilp32-execution`, where a skip is a failure; `check.sh` accepts a mutant as rejected only when `run.sh` exits 1 with that scenario's own verdict, and treats status 2 (image generation, a mutant that does not execute, a timeout) as an error. Elsewhere a host that cannot execute ILP32 binaries records a skip, and `REQUIRE_ILP32=yes` makes the skip a failure |
| `check-kernel` | fifteen sys/kern sources, `sys/dev/mem.c`, `sys/dev/swap.c` and the production RP2040 shutdown and SwapRAM ownership helpers compiled from the kernel tree and run against 506,890 baseline assertions: subr_rmap.c, the swap allocator, in three descriptor shapes; `swsize()` and `swcioctl()`, the temporary-swap result provider over the production allocator; kern_subr.c, the uio machinery under every read and write, whose four typed definitions also compile with `-Wold-style-definition` under Werror; tty_subr.c, the character lists every tty queues through; kern_prot.c, kern_prot2.c and kern_proc.c, the protection syscalls and process lookups they decide with, including complete credential-state preservation on every rejected transition; kern_resource.c, scheduling priority, resource limits and usage accounting; sys_generic.c, the read, write, readv, writev and ioctl entry points; sys_inode.c, the regular-file, directory and pipe `FIONREAD` provider; kern_descrip.c, the bounded file-owner and file-status helpers and fcntl caller; and sys_process.c, the ptrace admission and traced-child execution path. The `check-fork-swap-refusal` prerequisite adds 265,425 assertions (66,216 each in the compact and wide configurations, 66,342 in the diagnostic one, 66,224 with a full descriptor map, and 427 in a fixture without SwapRAM or `SWAP_IMAGE_ALIGN`) over extracted production `newproc()`, the `fork()` entry and the handler of dispatch slot 66 that `syscalls.master` names, image reservation/copy/commit/cancel/release, SwapRAM slot ownership, plus the compiled production resource-map and pool allocators. Each configuration tries all 95 aligned cursors on the original recorded free map and its two repeats with 156-, 160- and 164-block requests through direct reservation and both syscall entries. Refusal requires ENOMEM and byte-identical process slots, user state except `u_error`, PID hash, reference-bearing file/inodes, map, cursor, pool metadata and diagnostic counters, with zero PID consumption or media writes. Successful flash forks use an exactly sized extent, copy all three segments without further allocation, exclude clean text and become runnable only after image commit; successful SwapRAM admission, cancellation, pool exhaustion, repeated cancellation, cursor wrap, descriptor exhaustion, existing EAGAIN limits and process-1 refusal policy have controls. The production `swapin()` restores a SwapRAM image and must wake `runout` exactly once, after the pool is free again. `newproc()` returns -1 on refusal, 0 in the parent and 1 in the resumed child, and `fork()` publishes ENOMEM, the child PID and the child's zero result; slot 66 must return without a sleep and give the child its own image, as `fork()` does (the mutant `slot-66-without-fork`, whose handler returns a PID without a fork, fails at `child_owns_a_copy`); a successful process-1 reservation from `init_main()`'s geometry writes only the u area. The fixture without SwapRAM or `SWAP_IMAGE_ALIGN` runs the three-extent `malloc3()` arms: fragmented success, refusal with each of data, stack and u area missing, cancellation and release, each restoring the seeded map byte for byte. Logical RAM and media arrays model the storage boundary; a deterministic compression model exercises slot capacity and ownership without claiming codec or board execution. Thirty-seven mutants must exit 1 at named assertions, among them `ignore-reservation-refusal` at `u.u_error == ENOMEM`, `publish-allproc-early` at `allproc == &proc[0]`, `advance-cursor-on-failure` at `swapnext == cursor`, `allocate-again-on-copy` at `copy_consumed_reservation`, `omit-text-release` at `text_inode.i_count == 1`, `omit-swapin-ram-wakeup` at `swapin_woke_swapper`, `notify-before-swapin-restore` at `swapin_pool_free_at_wake`, `child-result-zero` at `child_result == 1`, `refusal-result-child` at `refusal_result == -1`, `accept-unreserved-state` at `empty_reservation_call`, `sched-drop-sload-restore` at `in_core_keeps_sload`, `sched-drop-requeue` at `runnable_requeued`, `sched-swapin-after-refusal` at `slept_on_runin`, `sched-sleep-after-refusal` at `no_sleep_before_exchange`, `sched-reselect-refused` at `reached_next_candidate`, `sched-keep-refused-marks` at `refusal_accounted`, `sched-unreserved-swapout` at the `K66` panic (swapout without a reservation), and, in the unaligned fixture, `omit-release-segment-free` at `release_restored` and `omit-cancel-segment-free` at `cancel_restored`. `swapout()` copies into a reservation its caller holds, so a null pointer and an empty-state reservation each panic with `K66` (swapout without a reservation). The production `sched()` from `sys/kern/vm_sched.c` runs against a resident without a flash route: a runnable flash-backed image of eight blocks waits to come in, the in-core process needs 164 blocks, the pool refuses it, and the map after the incoming extent holds only four-block fragments, so the exchange finds neither a tail nor a fresh extent (each missing segment in the unaligned fixture). Over every aligned cursor, and with a runnable and an interruptibly sleeping in-core process, `sched()` must not panic and must restore `SLOAD` on the in-core process, requeue it with `setrq()` only when it is runnable, skip the swap-in, leave the swap map, cursor, pool metadata, process slots, user state byte-identical with zero media writes, count one SwapRAM attempt per refusal, pass over the refused process for the rest of that selection round and sleep on `runin` only when no untried candidate remains; after a modeled wakeup it tries the pair again and refuses again. Where SwapRAM is compiled a second scenario adds a younger swapped-out process whose flash extent equals the in-core image's span behind an older pool-backed one that is refused: `sched()` must begin the younger process's in-place exchange before any sleep, with the refused process still swapped out, the in-core process locked for the exchange, and the swap map and pool unchanged. With room, the same fixture swaps the in-core process out with its image committed and swaps the waiting process in: where SwapRAM is compiled the incoming image is pool-backed and the outgoing image takes an ordinary flash reservation before either image moves, and the unaligned fixture takes the three-extent path. The in-place exchange of two flash-backed images is covered by `check-swap-exchange-inplace`. The diagnostic configuration includes the production `inode_hold()`, `buf_hold()` and holder tables, extracted as text by `fork_swap_extract.py`, and requires `sched()` to panic with `K68` before either image moves when the process selected for swap-out holds a locked inode or a busy buffer, and to swap it out when the lock is released with its tag left behind or the tag names a different process; six mutants of the scan (each table unseen, its flag ignored, its slot ignored) must change the panic of the case named for them first. `check-swap-lost` compiles the same extracted definitions with `SDSWAP_ENABLED`, runs every scenario above again and then a swap device that leaves (`swap_lost`, `sys/systm.h`): the device model drops each of the three transfers of a fork copy, of a scheduler swap-out and of the swap-in that follows. A dropped fork copy must return -1 with the child slot back on `freeproc`, out of the pid hash and `allproc`, the file, directory and text counts restored, the reservation returned and the parent unchanged, and a second fork must reserve and transfer nothing; a dropped swap-out must leave the in-core process loaded, unlocked and requeued and bring nothing in over it; a dropped swap-in must leave neither process loaded; and `sched()` must retire every process the device held as a zombie that reports `SIGKILL`, out of the pid hash, with its sleep and its `tsleep()` callout (`untimeout(endtsleep, p)`) ended, its raw key session ended (`lcdcons_procexit()`, the fixture compiling the `PICOCALC_ENABLED` arm), its children given to process 1 as `exit()` gives them (a traced and stopped child cleared of `P_TRACED` and sent `SIGKILL` alone, a stopped child sent `SIGHUP` and `SIGCONT`, a running child nothing) and its parent sent `SIGCHLD`; the zombie conversion is `proc_zombie()`, extracted from `sys/kern/kern_exit.c`, which `exit()` also calls, while it spares a pool-backed image, a system process and the resident one, and refuses to retire process 1 (`init lost with the swap device`); the retired images' blocks must be back in the map. A removable device never starts the in-place exchange, in the layout where a fixed one does. After the loss, with a pool-backed process runnable and a resident the pool refuses, `sched()` must return swap to the configured fixed device (`swap_lost_fallback()`, through the modeled `sdswap_fallback()`) once the lost device's map is empty, swap the resident out to it and bring the pool image in; with a block of the lost device still held, or a fixed device that reports a size of zero, the pair stays refused and the map unchanged. Twenty-eight mutants of the extracted definitions must fail it. `check-swap-lost-io` holds the production `swap_with_buf_result()` and `swap_with_buf()` to the contract that model assumes: a failed transfer panics on a fixed device and, on a removable one, sets `swap_lost` once, wakes the swapper on both channels, returns, and reaches the device no more in either lost state; four mutants of `vm_swp.c` must fail it. `check-swap-temp-lost` extracts the `/dev/tempN` transfers `swcread()` and `swcwrite()` from `sys/dev/swap.c` with `SDSWAP_ENABLED` and runs them over the production `uiomove()` against a device that fails at each transfer of four read and write shapes (whole blocks, a partial first block, a span inside one block, a span ending one byte into a block) and against one already gone: the call must return `EIO` exactly when the device left, and the bytes it consumed, its file offset and its iovector must account for exactly the blocks whose transfer completed, which for a write are on the device; two mutants of the write's rollback must fail it. Both swapper gates are host models of the swapper: no card and no card driver take part. The 228 rwuio assertions hold the vector sum to SSIZE_MAX against a 64-bit reference over 1,100 vector sets in each direction, require every nonempty read target to fit the complete process window and every nonempty write source to fit the window or one modeled read-only span before file-operation dispatch, refuse a read target in read-only memory and a write source crossing its end, preserve empty-vector behavior and the fixed window boundary, and pin descriptor, copy, short-transfer and interrupted paths. The 36 file-owner assertions pin checked process-group conversion, positive-PID lookup, four-byte user-copy staging, driver errors, malformed output, access precedence and successful-only publication. Rejected owner requests preserve the applicable output and call-count state. The 36 file-status assertions require driver acceptance before flag publication, complete direct-ioctl copying, staged F_SETFL flags, restoration of the original nonblocking state after asynchronous refusal, and visibility of an accepted nonblocking transition when compensation fails. The 688 ioctl and `FIONREAD` assertions require an aligned private `off_t` for every result provider, complete copyout only after provider success, unchanged caller bytes after provider or copyout failure, exact regular-file, directory and pipe results, pre-dispatch rejection of a crossing destination, an empty span for a zero-length directional command, an eight-bit encoded payload length, and complete command preservation at provider dispatch. Every exact input or input/output command accepted by the shipped providers must receive a complete copy in typed, aligned kernel storage; input-only commands preserve caller bytes, copyin failure prevents dispatch, and `TFALLOC` publishes only a successful provider result while retaining an accepted provider transition after later copyout failure. Every exact output-only command accepted by the shipped providers receives zero-initialized typed storage and publishes its complete encoded width only after provider success. Unknown and optional-provider commands retain complete-command and original-pointer dispatch. The 133 swap-device assertions require successful zero-length release and media-size queries while preserving negative-request release, positive shortage output, erase-aligned reservations, cursor publication, unknown-command rejection and invalid-minor rejection, and require `TFALLOC` to refuse a read-only descriptor with `EBADF` and an ordinary user with `EPERM` before it allocates, replaces or releases an extent, while the media-size query stays open to any reader; `swopen()`, `swclose()` and `swstrategy()`, extracted with `swcioctl()`, refuse a write open and a write transfer of the live device, minor 64, with EPERM at securelevel 1 and 2 while reads, level 0 and the temporary units pass through, and the open and close of minor 64 stop before any device at every level, since the kernel's own open of swapdev lasts the boot and a forwarded close would end it or, once swap has moved, reach a device the open never touched. `swstrategy()` must complete every request it refuses (a unit beyond the table, a unit without an extent, a start or an end past the extent, a write of the live device) exactly once through `biodone()` with `B_ERROR`, the error and the whole count as the residual, without a transfer, since the caller sleeps until then with the buffer busy. The 166 ptrace assertions require complete instruction/data words, aligned and bounded user-area offsets, admitted register writes, exception-return stack and Thumb PC geometry, NZCV-only xPSR changes, validated continuation state, deterministic single-step refusal, successful `-1` return disambiguation, and a `PT_KILL` that resumes the child with `SIGKILL` and the trace bit clear without calling `exit()` from the stopped child's stack. The `LCDIOC_SETGLYPH` cases build the classifier under `PICOCALC_ENABLED`, as the PICOCALC kernels do, and require a ten-byte private aligned copy, a crossing span refused before dispatch, a provider error without output and a command with a reserved bit forwarded unclassified. The thirteen `LCDG_*` commands of `/dev/lcdgfx` (`sys/sys/lcdgfx.h`: twelve inputs of 1 to 12 bytes, the tile upload and tile block among them, and the output `LCDG_INFO`) and the console's `LCDIOC_GETKEY` (`sys/sys/lcdcons.h`: a 14-byte output record of raw key events) and `LCDIOC_KEYEVS` (a four-byte input that starts or ends the session) get the same ownership check in aligned storage plus, per command, the upper span edge, the crossing span, the provider error and the reserved bit. Mutations that remove span admission, reduce it to a first-byte check, publish owner output unconditionally or dereference owner ioctl payloads directly, publish file status before driver acceptance, restore only a cleared nonblocking state, dereference file-status or `FIONREAD` payloads directly, publish a failed `FIONREAD` result, copy the wrong result width, include reserved command bits in the payload length, probe first and last addresses with zero-length subtraction, forward accepted input directly, copy one input byte, strip reserved bits before input classification, publish `TFALLOC` after provider failure, omit successful `TFALLOC` publication, forward accepted output directly, publish output after provider failure, copy one output byte, omit successful output publication, seed nonzero output storage, drop the `LCDIOC_SETGLYPH` classification, drop the `LCDG_*` classification of the five shape commands, of the window command, of the four panel controls, of the two tile commands or of `LCDG_INFO`, drop the `LCDIOC_GETKEY` or `LCDIOC_KEYEVS` classification, restore either swap-result fallthrough, suppress shortage output, free an unrounded extent, retain a released size, ignore the descriptor's write mode, omit the superuser check, let a write open or a write transfer reach the live swap device, return from a refused transfer without completing it, omit its residual, or forward the live unit's open or close to swapdev must fail with assertion status 1. Seventeen ptrace mutations restore negative trace admission, short or partially published reads, rounded or endpoint user offsets, arbitrary user-area writes, relaxed PC or SP alignment, full xPSR replacement, early PC publication, the invalid `NSIG` endpoint, unsupported step fallthrough, or the direct `exit()` in `PT_KILL`; each must fail its named assertion with status 1. The unchecked-negation mutation must terminate with process status 1 or `SIGABRT` and emit the signed-negation diagnostic when the undefined-behavior sanitizer runtime is admitted; the inventory records an explicit skipped state otherwise. The oracle calibration accepts both runtime forms and rejects success, status 2 and an unrelated diagnostic. A calibrated file-owner link check rejects the GNU dead-section option for Darwin and selects Apple ld's `-dead_strip` spelling there while retaining GNU ld's `--gc-sections` spelling on ELF hosts. The credential, rwuio, file-control, ioctl/`FIONREAD`, temporary-swap, tty local-mode, memory-device, and ptrace fixtures run again under native address and undefined-behavior sanitizers, including alignment checks, when the compiler probe admits the runtime. The tty fixture executes 262,147 assertions over every 16-bit local-mode value and three high-payload controls; five native mutations reject lost bit 15, incorrect set or clear operations, retained high-word state, and signed extraction. The ILP32 tier separately records the inherited undefined signed-shift rejection or its explicit unrun state. The memory-device fixture executes 82 assertions at native and ILP32 widths, admits complete spans inside each accepted user or kernel interval, rejects discontiguous, one-byte-overrun, invalid-start, and wrapped requests before `uiomove()`, and refuses a write above securelevel 0. Five mutations restore endpoint admission, reject valid user or kernel spans, reduce kernel admission to one byte, or drop the securelevel write check. `rwuio_setjmp.h` resolves the kernel's setjmp call to the host library's over a jmp_buf the harness owns, so the file operation stub can longjmp out of it the way sleep() does. The shutdown helper's 124 assertions are described by `check-rp2040-shutdown`. `rmap_test` also covers the ring form of the swap map (`struct map`, `sys/sys/map.h`): an extent that passes the last block, the guard run, the full-descriptor case and a 20,000-step random session in which `malloc3_contiguous_next()` must return the placement of the model in `docs/research/swap-exhaustion/placement/ring_sim.c`. `check-rmap-ring-mutants` rejects the allocator without the run join, without the guard and without the `mfree()` fold. `check-swap-ring-io` includes `sys/kern/vm_swp.c` and checks that `swap_with_buf_result()` ends a transfer at the last block of a ring map, resumes at the first and folds a block above the end; its mutant without the fold is rejected. |
| `check-usb-console` | `tests/kernel/usb_console_extract.py` routes the `REG32` and `DPRAM8` macros and the arming delay of `sys/arch/rp2040/dev/usb.c` to a controller model (SET and CLR aliases, write-one-to-clear `BUFF_STATUS`, DPSRAM buffer control words), and the gate links that driver with `sys/kern/tty.c` and `sys/kern/tty_subr.c` compiled unchanged at the target's 32-bit width. Modeled processes write and close the tty on their own `ucontext` stacks, so `ttwrite()` and `ttywait()` sleep and resume as on the board. A modeled host sends SET_CONFIGURATION, bus reset, SET_INTERFACE, CLEAR_FEATURE, DTR changes, keystrokes and SOFs, and takes bulk IN packets with or without a completion. Thirteen fixed sequences must keep `TS_BUSY` set only while a bulk IN packet is outstanding after every event; after a reading host opens the port and drains every packet, no writer above the high-water mark or last close in `ttywait()` may stay asleep, and a carriage return typed then must echo. Three further checks run the halt wait of `boot()` under `HALTREBOOT`: with PRIMASK set and a key already in the controller's bulk OUT buffer, `usbgetc()` must return the key with the tty closed and with it open, and the tty must take input again after the read; after `usbpollc(1)`, a key serviced by `usbputc()` during the halt message must still come back from `usbgetc()` with the tty open. Four more checks put bytes through `usbputc()` with the controller unconfigured, so nothing leaves the ring: the peak (`machdep.usb_tx_peak`) must reach the ring size at a full ring, each byte past it must add one to the drop count (`machdep.usb_tx_dropped`) and leave the held count at the ring size, the drop count must stop at `USB_TX_DROPPED_MAX` (INT_MAX, the largest value the `CTLTYPE_INT` sysctl reports without a sign change), and peak and drops must stay exact with the ring indexes at the unsigned wrap. The checks establish enqueue accounting in `usb_tx_put()`, not the sysctl mapping or USB controller timing. Three process-group checks require `TIOCSPGRP` to reject a leaderless foreign group and an empty group while accepting an owned group. Fourteen mutants must exit 1 at the check naming their path: one releases the controller reset without asserting it (`skip-controller-reset`), three restore a path that clears `tx_busy` alone (the recovered arm, `usb_configure()`, SET_INTERFACE), one moves `usbstart()`'s low-water wakeup back ahead of the drain into the ring, which strands a writer across a bus reset, one hands a polled byte to an open tty, which strands the halt-wait key, one leaves `rx_polled` set after the read, and one makes `usbpollc()` a no-op, so a key serviced by `usbputc()` reaches the tty queue; one keeps `usb_tx_requeue()` from moving the tail back, which loses the first packet of text queued before enumeration across a second SET_CONFIGURATION; one restores the leader-only process-group lookup; four break the ring accounting (a peak that never advances, a drop count that never increments, a drop count that passes the signed limit, an occupancy computed without unsigned wraparound that reads zero across the index wrap). The previous driver fails 11 of the 13 sequences. `usb_console_test --search DEPTH` and `--random SEED COUNT LENGTH` enumerate the event alphabet outside the gate. The "returns with no completion" event is a model input: no datasheet statement shows the controller producing it, only the driver's recovery path handling it. The model leaves out suspend, the RP2040-E15 deferral (`tx_pending`), kernel printf and interrupts taken inside process code, and its event sequences check liveness; byte order is checked by two replay cases alone (1 KiB queued before enumeration must arrive whole, also across a second SET_CONFIGURATION taken with the first packet armed), and a bus reset with no enumeration after it must leave the tty not busy, the check that rejects the `usb_configure()` mutant now that a returned packet re-arms in every sequence that re-enumerates. Host-only; a host without ILP32 execution prints a skip. `check-kernel` includes it. |
| `check-swap-exchange-headroom` | The resident image lacks a flash route, so the gate holds the routeless ownership surface in place. It runs the compact production fork fixture (51,861 assertions), compiles the production `sys/kern/vm_swap.c` with aligned swap and SwapRAM disabled, matching the PICO_UART ownership surface, and runs `tests/kernel/swap_exchange_consumer_contract.py` against the kernel sources. The contract requires nine source connections: fork reserves the child's image before it publishes a process, `sched()` reserves through `swap_exchange_switch()` before either image moves, `sched()` dispatches an exchange reservation to `swap_exchange_inplace()`, the exchange reserves its tail before media writes, a pool-backed incoming image takes an ordinary pre-write reservation, SwapRAM evacuation reserves every extent before it writes, the exec spool and `TFALLOC` allocate their own extents, and a flash image release wakes the scheduler. It forbids three names: the resident route record `struct swap_exchange_state` and the `swap_exchange_resize` hook in `sys/sys/vmsystm.h`, and any `swapram_route` interface in the RP2040 `swapram.h`. Nine removal mutants and three reintroduction mutants must each be rejected. The gate reads source text and models flash and pool storage; the board stays outside it. `check-kernel` includes it, so every CI job that runs the host kernel aggregate runs this gate. |
| `check-swap-exchange-inplace` | Links the production `sys/kern/vm_swap.c` and the resource-map allocator to a modeled 384 KiB NOR device that erases a 4 KiB sector to `0xff`, clears bits on program and reports a program over unerased bytes as a fault. The baseline runs 57,206 checks. All 576 ordered pairs of 24 image geometries (data of 0, 3,000, 4,096, 32,768, 37,000 and 65,536 bytes by stack of 1,024, 5,000, 8,192 and 24,576 bytes) exchange in both directions, and six further pairs carry clean executable text that stays out of the image and returns through `exec_text_restore()`; each exchange checks data, stack and u area byte for byte in the process window and on the device, one erase per outgoing sector, a tail of exactly `max(0, outgoing span - incoming span)` blocks, and zero tail for equal spans. A pair whose tail blocks are held and whose map lacks a run for the whole outgoing image refuses with ENOMEM, zero media operations and an unchanged map and cursor. A pair whose tail blocks are held beside one sufficient free run takes that run as a fresh extent in the flash tier, with zero media operations at reservation and a cancellation that restores the map byte for byte. Erase and program faults injected at every sector of an eleven-sector exchange each reach the `swap exchange: media fault` panic. A replay of the measured boot occupants (12, 8, 20 and 20 blocks) through `malloc3_contiguous_next()` predicts the child extents of the 60, 100 and 172 KiB fork tests at cursor 4 and sweeps all 95 aligned cursors. Seven mutants must exit 1 at named oracles: `skip-sector-erase` at the media-fault panic, `write-u-after-reading-incoming` at `expected_in_u`, `allocate-tail-after-first-write` at `tail_reserved_before_media`, `ignore-program-fault` at `run_exchange`, `copy-buffer-before-program` at `expected_out_data`, `refuse-owned-tail` at `panic_reservation.addr[0] == run`, and `load-data-over-clean-text` at `expected_in_data`. The gate executes host models and stops short of board-behavior claims. `check-kernel` includes it. The kernel `size_t` is 32 bits wide in the gate's objects and the gate copies through the addresses the exchange computes, so the modeled window must sit below 4 GiB; the non-PIE link provides that on ELF hosts. A Darwin host reserves the low 4 GiB, so there the target prints a `SKIP` line and stops. The exchange grid runs a second time on a ring map with the incoming image 8 blocks below the last block, so every longer image passes it; the `tail-ignores-ring-end` mutant is rejected. |
| `check-kernel-ilp32`: `kernel.pipe-rw.ilp32`, `kernel.pipe-rw-single.ilp32`, `check-pipe-rw-mutants` | The production pipe file-operation adapter runs through the typed two-argument dispatch at ILP32, with observed read/write calls under both filesystem layouts. It checks nonblocking, synchronous-file, synchronous-mount and append combinations; four mutations must fail at their named case. The fixture substitutes the underlying I/O calls and does not execute a filesystem or board. |
| `check-kernel-ilp32`: `kernel.exec-close.ilp32`, `check-exec-close-mutant` | `fdcloseexec()`, the production close-on-exec loop of `sys/kern/kern_descrip.c` that `execve()` runs from `exec_finish()` once the executable's inode is released (`exec_clear()` marks the closes pending with `EXEC_CLOSE_PENDING`; a close made under that inode lock can sleep in a stopped terminal's drain, the sleeper is swapped out, and the swapper then sleeps on the same lock in `exec_text_restore()`), compiles and executes at the target's ILP32 width against a close routine that records whether the descriptor slot of the file it is closing still holds that file and still carries `UF_EXCLOSE`. A close can sleep, and an `exit()` that interrupts it walks `u_ofile`, so each slot must be empty with flags 0 when the close routine runs. The 190 assertions also require untouched slots outside the mask, the `u_lastfile` mark for none, the last slot, a middle slot, a trailing run, a gap below the mark and all slots, a flagged empty slot that skips every close routine, other flag bits kept on slots not flagged for close, and a shared file (reference count 2) that only drops its count until its last descriptor closes. The mutant closes before it empties the slot, the order `exec_clear()` once used, and must exit 1 at `slot_still_held[slot] == 0`. The fixture models no terminal, signal or `PT_KILL` delivery; it establishes the slot state at the close call, not the interrupted-close race. |
| `check-kernel-ilp32`: `kernel.futimes.ilp32`, `check-futimes-mutants` | The production `futimes(2)` entry point compiles and executes at the target's ILP32 width. Fifty-five assertions require the complete two-element `timeval` copy before descriptor lookup, kernel time plus `VA_UTIMES_NULL` for a null pointer, explicit timestamp publication without that flag, inode locking across `ufs_setattr()`, unlock on success or failure, invalid-descriptor preservation, and error propagation. One mutation copies a single element and another looks up the descriptor before copying; each must exit with assertion status 1 at its named oracle. An unavailable ILP32 runtime records `kernel.futimes.ilp32` as unrun. The gate models the syscall boundary and inode calls; it does not execute a filesystem, persistence, or board hardware. |
| `check-kernel-ilp32`: `kernel.ufs-disk.ilp32`, `check-ufs-disk-mutants` | The mount, buffer-cache, inode and open/close sources of `sys/kern` (`ufs_mount.c`, `ufs_fio.c`, `ufs_bio.c`, `ufs_inode.c`, `ufs_subr.c`, `ufs_bmap.c`, `ufs_syscalls2.c`, `ufs_alloc.c`, `sys_inode.c`, `vfs_vnops.c`) link at the target's ILP32 width in the PICOCALC shape (two mounts, linear caches, SD enabled), together with the partition state and `flopen`, `flclose` and `flioctl` of `flash.c` and `isdisk`, `chrtoblk`, `iskmemdev` and `blkoverlap` of `conf.c`, which `tests/kernel/ufs_disk_extract.py` cuts out of the production files by signature. The disks are RAM: `fl` runs the production entry points over a fixed table, and `sd` is a model of the contract `sd.c` keeps (a per-partition open mask that its strategy routine checks, which `tests/picocalc/sdstrat_test.c` holds the production driver to). The gate drives `smount`, `umount`, `openi` and `vn_closefile` and requires that `umount` and a failed `mount` close the driver only when no block-special inode names the device, as `closei()` does: with a descriptor open before the mount, one descriptor, two descriptors or a descriptor closed before the unmount, the driver closes exactly once, at the last close, and the descriptor keeps reading until then. A card pulled under a read-write mount leaves `ufs_sync()` unable to write the superblock; the gate requires `umount` to succeed without write-back exactly when the driver answers `DIOCMEDIAGONE` with a nonzero value, to close the driver, clear the latched write error and discard every valid and delayed buffer of the device (a cached clean block reads again from a replacement card, and a flush leaves it untouched), and the replacement card to mount and read its own filesystem; a write error with the media present, a driver whose ioctl answers `EINVAL` or `EIO` and an open file on the mount keep `umount` failing (`EIO`, `EIO`, `EBUSY`), and a descriptor open across the unmount defers the driver close to its own close. Eight mutants (unmount and the mount failure path closing unconditionally, the removal answer ignored, assumed or inverted, the latched error kept, the close skipped, the buffers kept) must exit with status 1 and the gate's own verdict line; run against the `ufs_mount.c` of the preceding revision the gate reports 19 of 303 checks failed. The production `flioctl` must refuse `DIOCREINIT` with `EBUSY` while the mounted root `fl0a` or a descriptor on any one of partitions 1 to 4 is open, leaving the table and the setup count untouched, and must forget the table when only the whole-device node `fl0` is open (the node `fdisk` opens, since `fl` lacks a raw node); three mutants (the guard removed, the whole-device bit counted, the guard limited to partition 1) must fail it, and the preceding `flash.c` fails 7 of 413 checks. At securelevel 1 `openi()` must refuse with `EBUSY` a write open of the raw whole card, the block whole card or an overlapping MBR entry while `sd0a` or `sd0c` is mounted, a read-only raw open of the whole card must succeed, a partition that only touches the mounted one must open, `fl0` must be refused beside the mounted root and `fl1` admitted, a major `blkoverlap()` does not know must compare device numbers exactly, a node of a known unit that the driver cannot describe must count as overlapping, and securelevel 0 must admit every open; seven mutants (the exact comparison in `ufs_mountedon()`, the unit ignored, the major ignored, touching extents counted as overlap, only start offsets compared, the whole-device node treated as disjoint, an undescribable node treated as disjoint) must fail it, and the preceding `ufs_fio.c` fails 11 checks. The cooked-device extension drives the real `rwip`, `fsync`, descriptor duplication and final-close paths: a zero-size block inode flushes the represented device, errors persist across buffer release and active inode aliases, successful retries retain the first error, and final close drains outstanding writes before ending an unmounted lifetime. Reactivating a cached block inode through production `iget()` must clear the old union bytes before the inode can hold a new device error, open count or operation lock; a mutant that retains those bytes must fail the fixture verdict. Mount and large-file sync drain busy asynchronous writes. A two-stack cooperative host scheduler saves separate user areas and interrupt-priority state and bounds context switches; mount publication, unmount close and raw/cooked open contention exercise selected interleavings. Driver interruption uses call-site compiler builtin checkpoints in live ILP32 frames, including copied nested-checkpoint restoration. `blkdev_same_unit` from `conf.c` guards shared unit initialization while `blkoverlap` checks mounted extents after guard acquisition; cooked/raw whole-device aliases wait for publication and receive `EBUSY`, while an adjacent partition waits and opens. Mutations remove first-error propagation, inheritance, busy-buffer draining, reference lifetime, lock/wakeup behavior, guard transfer, checkpoint restoration and post-lock admission; each must fail the fixture verdict. The scheduler, RAM disks and builtin checkpoints model the named host contracts; production scheduling, board interrupts and physical persistence retain separate execution requirements. The flash driver's checkpoint, `fl_checkpoint()` under the production `flioctl`, records the writes completed when it runs: `sync()` with a delayed root buffer checkpoints once after its last write, `sync()` with no dirty buffer still checkpoints once, a buffer write that fails in `ufs_sync()` still checkpoints, a failed checkpoint gives `fsync` `EIO` and latches in `m_write_error` until cleared, and a mount on a driver whose every ioctl fails syncs with 0. An `IO_SYNC` write to a block device node checkpoints that device once after the buffer write and returns the checkpoint's error, skips the checkpoint when the buffer write fails, and a write without `IO_SYNC` skips it too. `fsync` on a block device node whose containing mount sits on a driver without the command checkpoints the represented device once and returns the checkpoint's error. Nine mutants (the checkpoint call in `ufs_sync()` removed, its error dropped, an unsupported command made fatal, the checkpoint skipped after a flush error, `DIOCCHECKPOINT` removed from `flioctl`, and in `rwip()` the synchronous block-device checkpoint removed, its error hidden, the checkpoint taken without `IO_SYNC`, and in `fsync()` the represented device's checkpoint removed) must fail the fixture verdict. `ufs_disk_test_diagnostic` (`kernel.ufs-disk-diagnostic.ilp32`) runs all of it over DIAGNOSTIC objects and requires each path that sets `ILOCKED` (the `ILOCK()` macro, `igrab()`, `iget()` on a cached and on an absent inode, the last `irele()` and `syncinodes()`) to leave the proc slot of its caller in `inode_holder[]`; six mutants, one in `inode_hold()` and one at each call site outside the macro, must fail first at the assertion for their path. Both executables also fail the inode read of an `iget()` whose free slot holds an unlinked file's link count, size and block addresses: the caller receives `EIO`, the free-inode and free-block tallies and caches keep their values, and the device's write count keeps its value. The mutant that leaves the slot's link count to the previous occupant must fail first at the free-inode assertion. An unavailable ILP32 runtime records `kernel.ufs-disk.ilp32` and `kernel.ufs-disk-diagnostic.ilp32` as unrun. The board, the card and interrupts stay outside the gate. |
| `check-kernel-metadata` | the syscall and errno masters regenerate every shipped output, including the private dispatch header, byte for byte and reject duplicate or missing ordinals, out-of-range argument counts, invalid conditions, orphaned or accidental public aliases, oversized name or message pools, a trace name that fails to pack and incomplete errno sequences; `errmsg_contracts.py` compiles the generated `kernel_errmsg()` for the host under the address and undefined-behavior sanitizers, reads all 83 messages back through it between guard bytes and rejects six mutated decoders; the contract checker pins syscall 23, the vfork alias and the whole record of dispatch slot 66, syscall 81 as a zero-argument entry, additive syscall 156 as two-argument `futimes`, syscall 157 as four-argument `openat`, syscall 158 as three-argument `unlinkat_beneath`, syscall 159 as five-argument `publishat_beneath`, syscall 160 as four-argument `openat_beneath`, syscall 161 as three-argument `mkdirat_beneath`, and syscall 162 as four-argument `linkat_beneath`, compact device and tty tables (block majors 0..4 in every RP2040 kernel, block major 5 and character major 11 for the SD card under `SD_ENABLED` only, character major 10 for the PicoCalc console under `PICOCALC_ENABLED` only), every capacity allocation seam, process and clist occupancy formulas, historical notices, every generated RP2040/STM32/PIC32 Makefile input, and both reset-time u-area paints before `SystemInit`. Focused mutations restore syscall 81's former one-argument metadata, shorten syscall 158 to two arguments, or shorten syscall 162 to three arguments; all three must fail. The contract checker also requires `isdisk()` in `sys/arch/rp2040/rp2040/conf.c` to classify the raw SD character major as a disk under `IFCHR`, the case `openi()` consults at securelevel 2, and a mutant that returns 0 for it must fail. Known-bad metadata, device, tty and reset-paint fixtures calibrate the verdict. The dispatch compiler gate adds 121 calibrated cases for header inclusion/types, all 163 syscall slots and 126 selected handlers across INET/GLOB options and defined-zero semantics, numeric assembly and PICO/PICO_UART production commands. Host stub executions establish table selection; optional handler implementations remain unrun. Smaller C header acceptance belongs to the separate native suite. Firmware CI owns the gate through check-host on Linux. The gate reads and generates temporary files; it neither boots a kernel nor establishes workload headroom |
| `check-rp2040-shutdown` | the production RP2040 shutdown synchronizer compiled against the kernel headers and executed at host width: admission, nested reentry, root-superblock marking, interrupt masking, immediate and delayed buffer drain, completion during the final delay, timeout reporting, mounted-device recorded-error reporting and retained error latches, and the root device's forced checkpoint: `bdev_checkpoint(rootdev)` runs once after `sync()` and after the buffer drain even when `sync()` finds every buffer clean, not at all under `RB_NOSYNC`, and a failure latches in the root mount's `m_write_error` (keeping an earlier error) and is reported, or is printed when no mount holds the root. Eight mutants must fail, three of them for the checkpoint (call omitted, call moved before `sync()`, failure dropped). Linux `check-host` owns the executable invocation. The gate establishes reporting and orchestration for modeled buffers; it does not establish physical power-loss persistence. |
| `check-root-noatime` | both RP2040 configurations and their generated Makefiles select `ROOT_MOUNT_FLAGS=MNT_NOATIME`, the initial root mount consumes the policy, `/etc/fstab` preserves it across `mount -a`, automatic read sites retain their guards, and explicit atime requests remain outside those guards. Five in-memory mutations calibrate the policy checker |
| `check-libc-environment` | setenv, unsetenv, putenv and getenv over a modeled environ |
| `check-sysctl-status` | The exact sysctl utility source runs in fresh ILP32 processes with target headers and injected sysctl records. The gate checks explicit-query status, distinct operands, assignments, snapshot ABI rejection, load-average failure and best-effort enumeration, and the exact output of `machdep.flash_jedec` (valid and unread), `machdep.pcm` and `machdep.flash_swap_wear` (rows of 16 counters, an odd reply length rejected) with and without `-n`; status, operand and node-output mutants calibrate rejection. `check-host` and firmware CI own the gate; unavailable ILP32 execution produces a skip receipt. The documented board workload runs against command shims, checks every distinct failing command, and rejects continuation and external-reporting mutants. `check-posix-sh` repeats the workload gate with the freshly built repository shell. These gates execute host fixtures, separate from physical-board acceptance. |
| `check-libc-sysctl` | `uname` and `gethostname` compiled from the tree against a `sysctl()` that answers as sys/kern/kern_sysctl.c's helpers do: the prefix that fits, the length the value needs, ENOMEM. Every `utsname` field ends terminated and the one walk over a field's contents takes its bound from the field, which a guard of the byte that walk rewrites and an exactly sized allocation under the sanitizers both hold it to; `gethostname` terminates a truncated name and reports ENAMETOOLONG. The tree's userland `size_t` is `u_int`, so the tier runs at ILP32, and the gate reaches the tree's headers while its reporting half reaches the host's. Against the pre-change sources 7 of 31 checks fail and AddressSanitizer names a heap-buffer-overflow read in `uname` |
| `check-libc-termios` | The termios header (`include/termios.h`), the speed and raw-mode helpers (`cfspeed.c`, `cfmakeraw.c`) and `tcgetattr` `tcsetattr` (`tcattr.c`), `tcdrain`, `tcflush`, `tcflow`, `tcgetpgrp`, `tcsetpgrp`, `tcgetwinsize`, `tcsetwinsize` and `tcsendbreak` of `lib/libc/gen`, compiled from the tree against a model of the sgtty ioctls (`termios_model.h`: TIOCGETP, TIOCSETP and TIOCSETN with the kernel's drain and flush rules, TIOCGETC and TIOCSETC, TIOCGLTC and TIOCSLTC, TIOCLGET and TIOCLSET, a log of every request). Header checks: every named bit of `c_iflag`, `c_oflag`, `c_cflag` and `c_lflag` nonzero and disjoint from the others of its word, each delay value inside its own field, the `c_cc` indices distinct and below `NCCS`, and the names `<termios.h>` shares with `<sys/ioctl.h>` (ECHO, NOFLSH, TOSTOP, FLUSHO, PENDIN, MDMBUF) one definition in either include order; every speed name `B0` to `B4000000` round-trips through the setters and a value past it returns `EINVAL` and leaves the state unchanged; `cfmakeraw` clears the raw-mode bits and no others. `tcgetattr` is read for each of the 32 bits of the sgtty flag word on its own (a hand-written table of the termios bits each adds and removes, so a bit without a row leaves the result unchanged), the zero state, a console default and every bit set, the 14 control characters at their termios indices (none sign-extended), the report-only rows (`IXON`, `CREAD`, `CS8`, `VEOL2`, `VSTATUS`), every speed, each of the four reads failing with the caller's struct untouched, and the five requests and no others issued. `tcsetattr` is held to: a round trip (get, change one row, set, get) for every one-to-one bit, ICRNL with ONLCR, TAB3, OPOST, each ICANON and ISIG pair in every direction, the 14 characters, VMIN and VTIME as the two bytes of TIOCGMINTIME and TIOCSMINTIME, a kernel without that request reading 1 and 0 and refusing a change, and every speed, from eight sgtty bases; reading the state and writing it back leaving every sgtty word (including unmapped bits) unchanged and issuing no set request over 600 states; each row the kernel cannot honor (iflag, oflag, delay fields, CSIZE, CSTOPB, parity, ECHONL, IEXTEN, ICANON without ISIG, VEOL2, VSTATUS, VMIN, VTIME, speeds past B4000000, unnamed bits) failing alone with `EINVAL` and a state unchanged, and succeeding beside an honored change without applying the refused part; a split ICRNL and ONLCR refused with `EINVAL` alone and, beside an honored change, leaving CRMOD as it was; an input speed of 0 following the output speed (and a terminal already at input speed 0 staying there when written back); HUPCL reaching TIOCHPCL; the request order SETC, SETLTC, LSET, SETN, SMINTIME, HPCL with PENDIN surviving; each request failing; RAW entry flushing input once. TCSADRAIN issues TIOCDRAIN before reading and a failed drain stops the call before any read or write, TCSAFLUSH makes the change through TIOCSETP (input discarded, output drained, no separate drain request) whether the words changed or not and flushes nothing for a refused request, TCSANOW leaves queued input alone; `tcflush` discards the input, the output or both queues (TIOCFLUSH with FREAD, FWRITE or both) and refuses any other selector with `EINVAL` before a request; `tcflow` maps TCOOFF and TCOON to TIOCSTOP and TIOCSTART and returns `EINVAL` for TCIOFF, TCION and any other action without a request. `tcgetpgrp` and `tcsetpgrp` read and write the foreground group through TIOCGPGRP and TIOCSPGRP (group 0 is an answer, 0 to 32767 accepted, anything else `EINVAL` from the model's range rule), and `tcgetwinsize` and `tcsetwinsize` the window size through TIOCGWINSZ and TIOCSWINSZ with SIGWINCH counted only when the size changes and the caller's struct left unwritten. `tcsendbreak` holds TIOCSBRK for 0.25 to 0.5 seconds of modeled sleep for a duration of 0, 1 and 2, then releases it with TIOCCBRK, returns -1 with `ENOTTY` before any sleep from a driver without the request, and reports a failed release. `tcdrain` issues TIOCDRAIN and nothing else, and returns the request's `EINTR`, `ENOTTY` and `EBADF` with -1. 92 mutants (`mutants.tsv`, built apart from the tree by `mutant.sh`: speed range and field mix-ups, raw-mode bits, header values that overlap or split a field, and in `tcgetattr` inverted rows, a wrong table row, a lost fixed bit, a skipped read, a sign extension and a shifted local word) must each fail it. The tier runs at ILP32 against the tree's userland headers, as `check-libc-sysctl` does |
| `check-tty-kernel` | The `sys/kern/tty.c` code that keeps VMIN and VTIME and drains output for the termios library: `extract.py` lifts `ttychars()`, `ttywait()` and the `TIOCGMINTIME`, `TIOCSMINTIME` and `TIOCDRAIN` cases of `ttioctl()` out of the production source (each located by a signature that must occur once) and `tty_kernel_test` compiles them at ILP32 against the kernel's own `struct tty`, the two bytes at offsets 98 and 99 asserted at compile time. The checks cover a fresh tty reading VMIN 1 and VTIME 0 after `ttychars()` over a tty of garbage, every one of the 65536 VMIN and VTIME pairs round-tripping through the request, bits above the two bytes ignored, no other byte of the tty touched by either request (flags, window size, speed), an unowned request left to the rest of `ttioctl()`, and the request codes (one int each way, distinct from the neighbors). `TIOCDRAIN` runs `ttywait()` against a transmitter model whose FIFO and `TS_BUSY` clear only at a transmit-complete interrupt (each `sleep()`): an idle tty returns with no start and no sleep; 1, 7, 32, 100 and 255 queued bytes leave the queue, the FIFO and `TS_BUSY` empty before the return; bytes in the FIFO alone are waited for; a transmitter that never finishes keeps the caller asleep until a signal, which leaves the queue and `TS_BUSY` as they were; the sleep is at `TTOPRI`, above `PZERO`, on the output queue; the priority level is restored; a tty without carrier or without a start routine returns at once. Drain on a hidden virtual console, which the plan names, becomes testable with V01. Seventeen mutants (`mutants.tsv`: a drain that never waits, never sleeps, sleeps below `PZERO`, returns with the FIFO busy, ignores carrier or waits for the queue only, keeps the raised priority; defaults changed or dropped, the bytes swapped or shifted wrongly, a byte dropped on set, the window size touched, every request accepted) must fail it. The mask on the set side is redundant against the `uint8_t` fields, so a mutant that drops it is equivalent and is not claimed. The extraction also requires `TIOCSMINTIME`, `TIOCDRAIN`, `TIOCSTOP` and `TIOCSTART` in the request list that sends SIGTTOU to a background caller (dropping each label from a copy of `tty.c` makes the extraction fail), and requires `TIOCGMINTIME` in the get payload list and `TIOCSMINTIME` in the set payload list of `ioctl()` in `sys/kern/sys_generic.c`, the lists that decide whether a request's parameter is copied; it checks their position in the source text without running a system call. The kernel, the board and the scheduler stay outside it |
| `check-libc-tempfiles` | tmpnam, tempnam and tmpfile, on the tree's and the host's libc |
| `check-tempfile-ownership` | Ten shipped temporary-file users retain the descriptor or stream returned by exclusive creation, use checked exclusive creation under the shipped sticky temporary directory, place derived names below a private directory, or stage below a protected parent. Sixteen calibrated mutations restore `mktemp`, a named linker or m4 stream, truncating creation, a shared sort, `updatedb`, or `rc` path, followed `re` or `sail` state, omitted sail record or ship-domain admission, unbounded sail integer conversion, or an ignored here-doc link failure; each must fail the same verifier. The gate establishes source topology. Target builds establish compilation; `check-sort-host` establishes external-sort behavior; and `check-as-ld-scratch` separately establishes linker output identity and host syscall counts. |
| `check-alarm-contract`, `check-alarm-contract-cross`, `check-libc-alarm-cross` | The production `alarm()` wrapper executes at native host width against a deterministic `setitimer()` shim, with exact seconds-to-timeval conversion, prior-timer rounding and `errno` propagation. Calibrated mutations drop rounding or clobber the `errno` reported by `setitimer()`, and each must fail its specific assertion. The public `<unistd.h>` prototype compiles in the host contract and rejects a missing argument. The root `check-libc-alarm-cross` target delegates the strict C17 Cortex-M0+ compile to `check-alarm-contract-cross` inside the cross-contract tier; host and ILP32 jobs run without an ARM toolchain. These gates establish neither timer delivery nor board behavior. |
| `check-devname-contract`, `check-devname-contract-cross`, `check-libc-devname-cross` | The production `devname()` executes at native host width under AddressSanitizer and UndefinedBehaviorSanitizer against directory and status shims whose `readdir()` entry lives inside the `DIR` that `closedir()` frees, as in libc. The contract requires the returned name to outlive the close, the requested file type to choose between a character and a block device with one number, a 63-byte entry name to fit, and "??" for an unmatched number or an unreadable `/dev`, with the directory closed after every call. `devname_contract_mutate.py` restores the three earlier defects (the entry name returned after the close, a match on any file type, a 40-byte path buffer), and each must fail with its own diagnostic. The root `check-libc-devname-cross` target compiles the source as strict C17 for Cortex-M0+ inside the cross-contract tier. These gates establish neither the board's `/dev` contents nor `sysctl kern.consdev` output on a board. |
| `check-waitpid-contract`, `check-waitpid-contract-cross`, `check-libc-waitpid-cross` | The production `waitpid()` wrapper executes at native host width against a deterministic `wait4()` shim. The run prints 68 checks. Eight pin the process selector, status pointer, option bits, null resource-usage request, return value, null status pointer and `errno` propagation. The other 60 are `wait_status_test.c` built against the tree's headers: `WIFEXITED`, `WIFSIGNALED`, `WIFSTOPPED`, `WEXITSTATUS`, `WTERMSIG`, `WCOREDUMP` and `WSTOPSIG` over 15 status cases, each on an `int` and a `union wait` rvalue with one evaluation of the argument. Calibrated mutations restore an old-style definition or change the forwarded selector; the first must fail strict C17 compilation and the second must fail the selector assertion. Five `sys/wait.h` value mutants each fail first at a named status check. An assignment to `WEXITSTATUS`, `WTERMSIG`, `WCOREDUMP` or `WSTOPSIG` must not compile, while the same unit without it does, and replacing the union the helper function returns with a compound literal must let all four assignments through. A unit calling all seven macros compiles under `-std=c99 -pedantic-errors`, and fails at `_Generic` once `__extension__` is removed; it also compiles under `-ansi -pedantic-errors`, and fails there once the helper builds its union with a designated initializer. The cross target also compiles `wait_status_test.c`. The root `check-libc-waitpid-cross` target delegates an exact strict C17 Cortex-M0+ syntax compile to `check-waitpid-contract-cross`. These gates establish wrapper behavior and target compilation; they do not execute kernel wait status transitions or board behavior. |
| `check-strsignal-mkdtemp` | `strsignal()`, `mkdtemp()`, `_gettemp()` and `sys_siglist` compile from the tree against the tree headers at native host width. The test pins four signal numbers, a created mode 0700 directory, and `EINVAL` with an unchanged template for three templates that do not end in six X characters. For `_gettemp()` it pins a template of six X characters alone (the byte ahead of it stays as it was), a second name tried when `mkdir()` reports the first as existing, one attempt and the `mkdir()` errno for any other failure, `ENOTDIR` for a parent that is a file, `ENOENT` for an absent parent with the directory part of the template intact, and a template in the root directory reaching `mkdir()`. Five mutants of `mktemp.c` (`strsignal_mkdtemp_mutate.py`) must each fail first at its named check: the unbounded scan, a search ended by an existing name, `ENOTDIR` left unset, the template left cut after a failed parent lookup, and the root parent looked up by an empty name. Name exhaustion (`EEXIST` after every candidate) is not run. A stat shim carries the host `ENOENT` into the tree `errno`, and a `mkdir` shim counts calls and refuses on request. It establishes libc behavior over host system calls, not kernel or board behavior. |
| `check-stdio-bounds`, `check-stdio-bounds-cross` | `gets(3)` is absent from the tree in the two places that make a caller impossible: `<stdio.h>` does not declare it, so a call fails at its implicit declaration, and neither `lib/libc/stdio/Makefile` nor `lib/libc_aout/libc/Makefile` builds an object, so a caller that declares it itself fails at the link. The cross form reads the built `lib/libc.a` for the symbol as well, which also catches an incremental tree where `ar` still holds a `gets.o` no rule rebuilds. `fgets` is the control at every step, so an unusable include path or an empty archive fails the gate rather than passing it. Restoring the declaration, either Makefile entry, or a rebuilt archive containing the object each fails one check. No source sweep: beyond the two facts above, one could add only a heuristic that cannot tell a call from a line of comment |
| `check-libc-zone` | the zone file reader, which is the one part of libc that decodes bytes a caller names through TZ. Runs in both shapes it is built in: the file-backed one, where every count in the file bounds a walk over a fixed-size array, and the default one, which asserts a zone file named in TZ is not opened and the answer is the kernel's single offset. A file whose first transition is stored negative, before 1970, is read at eight counts from 0 to 4294967295, which all follow it: the 32-bit view's `time_t` is unsigned while a transition is the file's signed count, so neither a count with bit 31 set nor a transition before 1970 may compare as the other sign. Host width, ILP32, and under the address and undefined sanitizers. A build that reached a file anyway does not compile, tzload() being undeclared there |
| `check-libc-ctime`, `check-libc-ctime-cross` | the exact fixed-width formatter and UTC decomposition compiled as C17 at host, ILP32 and Cortex-M0+ widths: canonical output, one-digit day padding, four-digit year and leap-second boundaries, null input, both sides of every field range, unchanged static output after rejection, decomposition of the 32-bit view's unsigned count (`time_t` is `utime32_t`, `sys/sys/_time_t.h`) at the epoch, a leap day, both sides of the carry out of bit 31, 0x90000000 and the last two counts of 2106, and 3,027 counts (27 named, 3,000 seeded over the whole range and its upper half) against CPython's `datetime` (`tests/libc_contracts/calendar32_vectors.py`), an exact freestanding production compile that accepts libc's `%D` extension, a supplemental builtin-remapped target overflow compile and calibrated negative formatter, and a behavioral control that accepts invalid fields. GCC reserves builtin format and object-size analysis for the explicit diagnostic lane because its printf grammar omits the shipped `%D` conversion |
| `check-libc-mktime` | `timegm` and `mktime` of the 32-bit view, linked with the `ctime.c` they invert, at host and ILP32 widths and under address and undefined sanitizers at both: the range is 0..4294967295 (`time_t` is `utime32_t`, `sys/sys/_time_t.h`) and the refusal is (time_t)-1, the count 4294967295, which the `tm_wday` sentinel tells from the legitimate last second; `mktime.c` writes the bound as a 32-bit constant, so the eight-byte host refuses with the same count. Named dates (2038 on both sides of bit 31, 0x90000000, 2100's missing leap day, the second before 2106-02-07 06:28:15), the 3,027 counts and 37 field sets outside their ranges of `tests/libc_contracts/calendar32_vectors.py` against CPython's `datetime`, every whole day from 1970-01-01 to 2106-02-06 against a calendar that only counts, the epoch and the last second with one second and one day on each side, normalization, carry overflow, and round trips through `localtime` and `gmtime` in GMT and in a zone file five hours west. At both ends of the range `mktime` must convert every count of the first and the last day (0..86,399 and 4,294,880,896..4,294,967,295) through `localtime` and back with the struct rewritten, in GMT and in zone files eight hours west, one hour east and fourteen hours east, where the local fields read as UTC fall before 1970 or after 2106-02-07 06:28:15, the last count included though it equals the refusal; the local fields of instants one second and one day outside each end are refused with the `tm_wday` sentinel left (40 vectors from the same oracle). `mktime_contract_mutate.py` builds the unchanged `mktime.c` (it must pass) and two mutants that must fail: the fields refused as UTC before the zone offset is applied, and an answer equal to (time_t)-1 taken as a refusal. Host execution; `check-c17-smaller-c` runs `t23_timeconvert`, which also converts its counts through `mktime` in GMT, as Thumb-1 under qemu-user A zone file whose offset changes at the count 1800 (one hour east, then two), and one that changes at 600 and at 1800, must convert every count of the first day; a mutant that drops the answer found with one of the file's offsets and a mutant that tries the first offset alone must fail. |
| `check-libc-calendar64` | the calendar functions of the 64-bit view of time: the tree's `ctime.c`, `mktime.c` and `difftime.c` compiled with `_TIME_BITS=64` (symbols `__gmtime64`, `__localtime64`, `__ctime64`, `__timegm64`, `__mktime64`, `__difftime64`) beside the 32-bit `tzset.c`, `timezone.c` and `asctime.c`, run by `tests/time64_calendar/calendar64_test.c` natively, at ILP32 and under address and undefined sanitizers at both widths. The oracle is `tests/time64_calendar/vectors.py`, which reads each instant with CPython's `datetime.date` moved by whole 400-year eras into years 1 to 9999 and so stays independent of the tree's arithmetic: 3,545 instants (named boundaries at 1970, 2038, 2106, 1900, 1600, year 0, year 9999 and both ends of the range, plus seeded uniform and log-uniform samples) for `gmtime` and `timegm`, the range ends one second past each bound and at both ends of a 64-bit count refused with `EOVERFLOW`, 21 field sets outside their ranges (each field at `INT_MIN` and `INT_MAX`) for `timegm` and `mktime`, `localtime` and `mktime` in a zone five hours west read from the kernel offset, eleven `ctime` lines, and `difftime` on counts a double cannot separate; 28,465 checks per variant. The range is every year an `int` `tm_year` holds, from -67,768,040,609,740,800 to 67,768,036,191,676,799 (`lib/libc/gen/offtime.h`); the oracle derives both bounds itself. It establishes the calendar arithmetic at the host's widths; `tests/time64_calendar` runs the same test as Thumb-1 and holds the mutants. |
| `check-libc-random`, `check-libc-random-cross` | random, srandom, initstate and setstate compiled as strict C17 at host, under the undefined-behavior sanitizer, at ILP32 and Cortex-M0+ widths: an independent 32-bit reference checks four seeds across every state-size boundary; state switching, canaries, alignment, undersized buffers and malformed metadata pin commit-before-use behavior. A fixture that installs malformed metadata calibrates rejection. The target object must remain allocation-free and import neither division helpers nor stdio |
| `check-libc-runtime-limits`, `check-libc-runtime-limits-cross` | Native and ILP32 fixtures exercise twelve distinct `sysconf` selectors, the page-size alias, `_CS_PATH` truncation and nine pathname and descriptor selectors, and native and V7 mount results through test doubles. Source mutations check selector dispatch, pathname limits, allocation size, timestamp resolution and filesystem error handling. The Cortex-M0+ object check verifies that `sysconf` imports the raw sysctl entry point and `errno`, `confstr` imports `errno`, and the pathname and descriptor queries import the two mount-statistics calls, `fcntl` and `errno`. |
| `check-libc-difftime`, `check-libc-difftime-cross` | `difftime` of the 32-bit view, whose `time_t` is the unsigned 32-bit count, at host and ILP32 widths over zero, both directions, the whole span 0..4294967295 in both directions and both sides of the carry out of bit 31. A subtract-before-convert fixture calibrates the case whose unsigned difference wraps. The Cortex-M0+ object must import exactly `__aeabi_ui2d` and `__aeabi_dsub`, proving endpoint conversion precedes the ROM-backed double subtraction. Board `fptest` calls `difftime` at the 64-bit view (`__difftime64`) and gives `__aeabi_i2d` a bit-exact cold and cached corpus; build success does not substitute for that board run |
| `check-libc-sleep` | `sleep()` of the 32-bit view at host and ILP32 widths against stand-in system calls (`gettimeofday()`, `sigprocmask()`, `pselect()`). A replay of `gettimeofday()` readings with a recording `pselect()` covers a full, an interrupted and an overlong sleep, a clock set back, three sleeps across or after the carry out of bit 31 in 2038 and one across the wrap of the count in 2106; the unslept time and the timeout passed to `pselect()` are exact, and a zero request skips the clock read. A kernel model (a clock that moves while the wait sleeps, `EINVAL` above 100,000,000 s as the older kernels answer, a tick count that saturates at 2,147,483 s, a deadline that wraps below the clock and is due at once, a signal and a failure at chosen points, and a signal held between two waits) runs twenty cases: nine requests from 1 s to UINT_MAX, two deadlines that land on or wrap past the last count before the 2106 rollover (`sleep()` stops after at most three waits and returns the unslept part), three signals during a wait, two select failures and three signals at a boundary (before the first wait, between two chunks); each must sleep in full or return the part not slept, with every timeout at or below the saturated count, the caller's mask restored and no signal lost. Three negative controls: the signed compare fails the interrupted sleep across the 2038 carry at ILP32 (`libc.sleep.negative`), the single-select function fails the kernel cases (`libc.sleep.unchunked-negative`), and the chunk loop that leaves the signal mask alone fails the boundary cases (`libc.sleep.unmasked-negative`). Host execution with stand-in system calls; no kernel or board runs |
| `check-colrm-contracts`, `check-colrm-contracts-cross` | the exact colrm source at host and Cortex-M0+ widths: strict decimal bounds, inclusive removal, open-ended and single-column ranges, tabs, backspaces, newline reset, unterminated input, null and high bytes, column overflow, read failure, immediate write failure and final-flush failure. Exclusive-stop and ignored-flush source mutations calibrate the behavioral gate; the target object must avoid compiler division helpers |
| `check-unifdef-contracts`, `check-unifdef-contracts-cross` | the off-manifest unifdef source at host, under the address and undefined-behavior sanitizers, and at Cortex-M0+ width: classic `-D`, `-U`, `-iD`, `-iU`, `-l`, `-t` and `-c` parsing; exact statuses 0 unchanged, 1 transformed and 2 error, including byte-identical and comment-fragment complements; known, unknown and repeated-symbol conditionals; ignored-arm lexical suppression; single-line and multiline comments between directive tokens and comments that close before a directive; complete and split-delimiter trailing comments on removed directives; phase-2 splices in line comments, block-comment delimiters, keywords and symbols; vertical-tab and form-feed preprocessing whitespace; strings, null bytes and an unterminated final line; the 100-symbol, 64-frame and 4096-byte-logical-line bounds; deliberate `#elif` rejection; structural, read, write and final-flush failures. Permissive-`#elif` and ignored-flush source mutations calibrate the behavioral gate; the target object must avoid compiler division helpers. The executable remains absent from `distrib/rp2040/mi.rp2040` while its measured admission cost is evaluated |
| `check-libc-printf` | snprintf and vsnprintf compiled from the tree at host and ILP32 widths: required-length returns, exact fit, truncation termination, size one, `(NULL, 0)` measurement, destination guards, and rejection of a size that cannot fit the formatter's signed count; the length modifiers `hh`, `h`, `ll`, `z`, `t` and `j`, `%n` storing the count at each width, a negative `*` precision taken as omitted, the space flag, and the `%D` extension. The formatter before those modifiers fails five checks. The pre-change ILP32 binary fails three checks before its zero-size null write faults; the corrected sources pass every check at both widths |
| `check-libc-printf-g` | the decimal conversions of the tree formatter (`doprnt.c` with `doprnt_float.c`, compiled from the tree under `tree_` names) against C17 7.21.6.1. Fixed vectors pin literals computed with CPython's `%` operator (a correctly rounded binary-to-decimal conversion; each plain `%.Nf` and `%.Ne` literal was recomputed from the exact binary value with the `decimal` module under round-half-even) and the host `snprintf` must print them too: the 0 flag pads with zeros after the sign (`%010.2f` of 3.14159 is `0000003.14`) under f, F, e, E, g and G with `+`, space, `#` and `-` overriding it, and pads an infinity or a NaN with spaces (tree alone, because newlib pads them with zeros); negative zero and negative values that round to zero keep the sign; exact ties round to even and every digit is correctly rounded, including past the 11th, 15th and 17th significant digit and for subnormals and `DBL_MAX`; `%lf`, `%lg` and `%le` use the default precision 6; `%F` prints (it once printed an empty string); a precision past the conversion buffer (about 320 digits) prints the exact digits and then zeros; and `%g` keeps the earlier vectors (style e below -4 or at the precision P, style f with P-1-X otherwise, P=0 as 1, `#`, a carry into a new decade). The generated corpora compare tree and host on 12-digit decimals at precisions 0 to 20, 4,000 arbitrary doubles with subnormals at precisions 0 to 20, and 3,000 bit patterns (negative, subnormal, exact binary fractions) under random flags, widths and precisions up to 20. The corpus is 253,774 comparisons. Seventeen mutants of `doprnt.c` and `doprnt_float.c` (leading zeros counted as significant, a threshold moved to -3, to P+1, trailing zeros kept, precision 0 as 6, `#` point dropped, `#` zeros dropped, a rounding carry that leaves the exponent, a tie rounded up, a tie that ignores the parity of the kept digit, a tie that ignores the remainder, digits capped at 11, `%F` as style e, the 0 flag lost to a precision, negative zero unsigned, `l` widening the default precision, the 0 flag padding a NaN) must each fail. Against the sources before the fix, 51,008 of the 253,774 comparisons fail. The digit generator is exact integer arithmetic on 16-bit limbs of the double's bits (no software float routine is linked), correct for any precision the 328-byte conversion buffer holds; `%g` shows the same digits. Under `__APPLE__` (or `-DHOST_DIGITS_LIMITED`) the host judges only results of at most 17 significant digits, the DECIMAL_DIG that C17 7.21.6.1p13 requires to be correctly rounded: past it the standard allows any decimal between the two 17-digit neighbors, so the macOS libc is not asked for the exact digits, and the tree is held to them by the CPython literals and the Linux and Thumb-1 runs (the run prints how many host comparisons it skipped). A failing run prints the first 25 disagreements with the format, the value's bits, the tree result and the expected text, and `printf_g_mutate.py` prints them when the unmutated sources fail. The host build establishes the conversion on x86-64 doubles; `check-qemu` runs the same test with the tree sources built for Cortex-M0+ |
| `check-libc-huge-val` | `HUGE_VAL` and the overflow returns of the tree's math library, C17 7.12 and Annex F: `include/math.h` compiled as strict C17 (`-std=c17 -pedantic-errors`) yields constant expressions `HUGE_VAL` (double), `HUGE_VALF` (float), `HUGE_VALL` (long double) and `INFINITY` (float) that are infinities of those types; `exp`, `pow`, `sinh`, `cosh` and `ldexp` overflow to a signed infinity with `ERANGE`; `log(0)`, `log10(0)`, `y0(0)`, `y1(0)` and `yn(n, 0)` return negative infinity with `ERANGE` (a pole, C17 7.12.1p4) and the same functions of a negative argument return it with `EDOM`; `pow(0, y)` for negative y returns positive infinity with `ERANGE` and `pow(0, 0)` is 1; `exp` overflows above ln(DBL_MAX) = 709.782712893384 and not before, is accurate to 2e-15 relative from -700 to ln(DBL_MAX), computes down to 2^-1024 and returns zero below, for arguments up to 1e30 in magnitude; `frexp`, `ldexp`, `sqrt`, `log`, `exp` and `pow` take an infinity or a NaN without looping; `atof` and `strtod` return an infinity for decimal text past the double range (`strtod` with `ERANGE`) and zero for a zero significand with a huge exponent; and the tree formatter prints an infinity and a NaN under 22 conversions exactly as the host `snprintf` does. The sources compile from the tree under `tree_` names. Seventeen mutants (a finite `HUGE_VAL`, finite overflow returns from `ldexp` and `exp`, missing `ERANGE` from `ldexp` and `strtod`, `frexp` without its non-finite guard, `log(0)` positive, `atof` of a zero significand as a NaN, the pole reported as a domain error by `log`, `y0`, `y1`, `yn` and `pow`, `pow(0, 0)` as an error, `exp` reduced through `arg * log2e` alone, an `exp` overflow guard under ln(DBL_MAX), an `exp` underflow guard above the representable results) must each fail; the former `exp` guard at 770 counts as an equivalent program rather than a mutant, because `ldexp` returns the same `HUGE_VAL` and `ERANGE` for every argument above ln(DBL_MAX); the `frexp` mutant hangs and counts as rejected after 20 seconds. Against the libm before the pole and reduction changes, 21 of the 183 checks fail. Against the header before the change `huge_val_header.c` does not compile (`HUGE_VALF`, `HUGE_VALL`, `INFINITY` undeclared). `check-qemu` runs the same test, with the tree's `isinf` and `isnan` serving the formatter, built for Cortex-M0+ |
| `check-libc-scanf` | `_doscan`, its float member, target `strtod` and target character-class table compiled from the tree at host width, at ILP32 and under the address sanitizer. The gate executes `vscanf`, `vfscanf` and `vsscanf` argument-list forwarding and the `_IOSTRG` stream that `sscanf` and `vsscanf` build: every integer base and length modifier; saturation at signed and unsigned destination limits; `%i` prefix detection; C17 `%X` plus historical `%D` and `%O`; finite, overflowing and underflowing decimal exponents; scansets with ranges, negation, a leading bracket and no carry between directives; partial and complete `%c` fields without white-space skipping; `%n` excluded from the count; suppression; literal matching; field widths; and the EOF against matching-failure verdicts. The malformed group feeds a 512-digit run to an unwidthed `%ld` and `%u`. The gate is calibrated against the scanner it replaced: that build aborts under the sanitizer, first on `%X` storing a long through a pointer to `unsigned int`, then on the digit run overrunning a 64-byte staging buffer inside `_innum`'s frame. A further case pushes a byte differing from the one read onto a string stream over a literal: the V7 `ungetc` stored it into the literal and faults, the one-byte `_ub` slot in `FILE` takes it and hands it back first. `check-scanf-llong` in the same directory, which this target also runs, links the 64-bit integer member `doscan_llong.c` and executes `scanf_llong_test.c` at the same three tiers: the limits of `long long` and `unsigned long long` and one past each, the `ll`, `j` and `q` spellings, field width, suppression, `%lln`, the input and matching failure verdicts, and 140,000 generated subject sequences over `%lld`, `%llu`, `%llo`, `%llx`, `%lli`, `%jd` and `%qx`, each compared in value and consumed extent with the host C library's `strtoll` or `strtoull`; every destination sits between two guard words. The same source built with `SCANF_LLONG_ABSENT` links without the member, at host width and ILP32, and holds each such directive to a matching failure with every argument left unwritten. At ILP32 the scanner without the hook fails the first group on the high word of the destination, and eight mutated members fail on the limit, carry, saturation, store width, suppression, pointer width and count they alter |
| `check-libc-ansi` | The C17 stdio interface and unbuffered input ownership at native width and optional ILP32: high descriptors, independent stream pushback on a shared descriptor, EOF/error, update-mode positioning, malloc failure, close/reopen and caller-buffer replacement. ILP32 links the real 24-byte FILE table and injects glue/FILE allocation failures. The descriptor-owned-byte mutation records `libc.ansi.shared-byte-negative` and must exit 1 at the independent-pushback assertion. The optional ILP32 AddressSanitizer/UndefinedBehaviorSanitizer variant records `libc.ansi.sanitized-ilp32`; unavailable runtimes produce explicit skip receipts. The root target reaches `tests/libc_contracts:check-ansi` through `check-host`; Linux firmware CI owns that tier. These host runs establish the exercised libc contracts, with board I/O outside their execution class. |
| `check-libc-rwmode` | `_filbuf` and `_flsbuf` compiled from the tree over a host temporary opened read-write: output, `fflush`, input continuing at the output position, input to end of file, output appending there, then the file read back whole. The V7 core fails both switches: after `fflush` the write buffer's free count let `getc` read the output buffer as input, and `putc` at end of file wrote the consumed read-ahead back as output |
| `check-libc-syslog` | syslog compiled as strict C17 over deterministic clock, errno and transport shims: priority, timestamp, tag, maximum target PID, CRLF, LOG_PERROR, repeated and escaped `%m`, long tag, literal format, argument and error-text bounds, and retry after a failed logfile open |
| `check-libc-vis` | the legacy and bounded visual encoders compiled as strict C17 with signed input bytes: all 65,536 byte, flag and octal-lookahead combinations preserve the historical encoding; focused cases pin exact and short capacities, destination guards, an unchanged destination on ENOSPC, embedded NUL input and high-bit bytes |
| `check-libc-quick-exit-cross` | Strict C17 Thumb-1 compilation, repeated public declarations, rejected signature mismatch, Smaller C preprocessing/compilation/assembly with rejected syntax, and ELF termination-only selection excluding allocation and normal cleanup. Archive member names must remain distinct under case folding; renaming iso_exit.o to _Exit.o in the member inventory calibrates rejection of its collision with _exit.o. The cross tier owns execution; the existing a.out gate separately rejects each missing lifecycle member in full and shipped native archives. |
| `check-libc-quick-exit` | Twelve strict C17 host and available ILP32 cases execute production quick/normal registration, termination and `_Exit` with modeled allocation, cleanup and kernel exit. The cases cover nested/last registration, duplicates, 32 registrations, failed allocation and retry, static first registration, static-node reuse, independent registries, empty termination and negative status. A real host child checks callback output, unchanged exit status and unflushed stdio; a sixth control replaces immediate termination with normal exit. The libc QEMU tier replays these cases with production objects using GizmoBSD headers and fixtures using newlib. Five compiled controls reject saved traversal, normal cleanup, changed status, false allocation success and dropped older entries. The host tier and required ILP32 inventory own execution through `check-libc-host-contracts`; target archive and hardware behavior require separate evidence. |
| `check-libc-exit-lifecycle` | Production `exit.c` and `atexit.c` execute with modeled allocation, stream cleanup and final termination. Six cases cover registrations during intermediate and final handlers, duplicate registration, 32 registrations with available memory, allocation failure preserving pending callbacks, and empty termination. Strict C17 host and available ILP32 builds reject saved-list traversal, omitted cleanup and changed-status mutations through named behavioral failures. `libc.exit.native` and `libc.exit.ilp32` record the nested-registration executable separately. The firmware host aggregate and required ILP32 inventory reach the gate through `check-libc-host-contracts`; those executions model cleanup and termination, with kernel teardown and physical-board behavior outside their scope. |
| `check-libc-getgrent` | lib/libc/gen/getgrent.c compiled from the tree under `db_` names with its malloc, free and fopen routed to the test over a temporary group file: setgrent allocates nothing, a failed first allocation returns NULL with ENOMEM and the next call returns the first entry, later calls and a reopen after endgrent allocate nothing more, an entry outlives endgrent unreleased, and the member vector stops at 199 of 248 members. `getgrent_contract_mutate.py` rejects a static record, a record per call, an unchecked allocation and a release at endgrent, and bounds the Cortex-M0+ object's bss under 64 bytes |
| `check-getty-contracts` | getty's 28 baud rates, literal codes through 15, unsupported-speed fallback, public capability parser, flag derivation and exact mode-application function from `main.c`, compiled with its tables, virtual gettytab text and an ordered ioctl trace: the header indexes agree with the table; parsed omitted and explicit `rw` and `ec` select `RAW` and echo or `CBREAK` and disabled echo; parsed `np` delivers `LPASS8` after the low mode through ordered `TIOCSETP` and `TIOCLSET` calls; parsed `ep` or `op` replaces the shipped parsed `ap` default; parsed tab, flow-control and explicit `f0` choices retain their meanings. Fixtures that drop local-mode application or report every parsed flag absent must fail the same gate. The login half records `TIOCLGET`, a temporary zero-valued `TIOCLSET`, and restoration of the exact inherited local-mode word. An exact-source order check requires login to clear before authentication commits, restore before environment setup and execute the shell last; missing and prematurely restored fixtures calibrate that check |
| `check-init-contracts` | init's refused-fork paths from `sbin/init/init.c`, compiled from the tree against the tree's headers with fork, wait, sleep, kill and syslog answered by scripted doubles: `spawn()` makes six attempts five seconds apart, logs the first refusal once and returns the first success; `runcom()` skips the wait status after a refusal and treats a vanished child as a failed `/etc/rc`; `single()` retries until a shell starts; a refused getty or window system leaves the `-1` restart marker, which `term()` and `wterm()` never pass to `kill()`. The same doubles drive the daemon supervisor: a refused daemon fork counts as a failed run, backs off and arms a one-second alarm without sleeping; a reaped daemon pid matches only its entry and its restart waits for the alarm; the SIGALRM handler `dalarm()` forks nothing, records the deadline that `dtimer_run()` acts on and re-arms a one-second alarm that `dschedule()` cancels when nothing is pending; `idle()`'s flag leaves every daemon unstarted. `dconsole()` opens the console from process group 1 and returns init to group 0 with SIGHUP, SIGTERM and SIGTSTP blocked across the switch, so init never adopts the console. The 50 checks run beside nine mutations (`term-kills-marker`, `wterm-kills-marker`, `spawn-no-delay`, `runcom-waits-after-refusal`, `daemon-refusal-no-backoff`, `alarm-handler-schedules`, `alarm-handler-no-rearm`, `console-joins-tty`, `console-switch-unblocked`), each of which must fail a named check; a mutation whose pattern no longer matches the source fails the build. |
| `check-init-daemons` | init's `/etc/daemons` table from `sbin/init/daemons.c`, compiled from the tree against the tree's headers: fields parse from the right so the command keeps its spaces; comments and blank lines skip; a missing or unknown field, a relative command or chroot, an id outside 0..65535, an overlong command or chroot, and a command with more words than argv slots are refused rather than truncated; `backoff` waits 1, 2, 4 ... 60 seconds and `capped` waits 5 seconds and disables after 6 restarts; a 60-second run clears the count; argv splits within its slots; the console line names the exit code, signal or refused fork. The 105 checks run beside five mutations (`backoff-uncapped`, `healthy-reset-missing`, `capped-never-disables`, `id-range-unchecked`, `command-truncated`), each of which must fail a named check. Forks, chroot and credential changes stay outside the gate; confinement and restart on the board stand outside it. |
| `check-libc-string-security` | explicit_bzero and timingsafe_bcmp compiled from the tree: zero, partial and complete erasure; zero length, equality and differences in the first, middle and final byte across all 256 byte values |
| `check-scandir-contracts` | The production scanner and typed comparator compile as strict C17 at native width, optional ILP32 and optional ASan/UBSan. Deterministic directory and moving-realloc shims exercise empty and rejected selections, 4/8/16 selected-entry growth, compact record lengths, maximum names, duplicate keys, nested comparators, unchanged output on failure, deciding errno, and every allocation-failure ordinal. The fixture asserts retained requested bytes and the simultaneous old/new vector peak. Six source mutations remove read-error propagation, errno restoration, record cleanup, selected-entry growth, compact record length or per-call comparator state; every mutant must fail its named assertion. Root `check-host` and the designated ILP32 recipes reach the gate through the execution inventory. Unsupported optional runtimes produce skip receipts. The shims exclude allocator metadata, real DIR allocation and board heap/stack high-water. |
| `check-dirent-contracts` | The five exact directory-stream members compile as strict C17 at native width, optional ILP32 and optional ASan/UBSan. Descriptor and allocation shims verify open/fstat/F_SETFD/malloc ordering, regular-file ENOTDIR rejection, FD_CLOEXEC readback, every admission failure, deciding errno and exactly-once cleanup. The inherited stream cases cover initialization, malformed records, read failure, free-entry skipping, allocation-free cookies, same-buffer/cross-buffer seeks and rewind. Five opendir mutations omit directory-type validation, flag setup, flag-error handling, descriptor cleanup or errno restoration; each fails its named assertion. The unchanged opener fails the admission fixture. Close-result cases inject EBADF, EIO and EINTR and an errno-clobbering free; four closedir mutations suppress the result, suppress errno restoration, skip free or repeat close. Every control fails its named assertion. A client whose sole include is `<dirent.h>` lists the fixture directory, and its header control compiles it against a verbatim copy of the header and requires the copy without the `struct dirent` spelling to fail on that type. Execution receipts distinguish successful variants from unavailable runtime skips; Linux firmware CI requires every designated variant through check-ilp32-execution. Host shims establish the exercised stream contracts, with kernel exec and board behavior outside their execution class. |
| `check-getwd-lifetime` | Exact getwd source traverses same-device and cross-device child paths, root and empty parent under native, ILP32 and ASan/UBSan fixtures. The close shim clears and frees the real DIR allocation; pathname bytes and open/close counts establish the borrowed-entry lifetime. A release-before-copy mutation fails the named assertion. Required ILP32 CI executes the designated variants. |
| `check-libc-casefold` | Exact strcasecmp/strncasecmp source compares all 65,536 byte pairs against an independent letter lookup oracle under signed and unsigned char. Native, ILP32 and ASan/UBSan variants exercise errno, NUL and count bounds. Four mutations corrupt high-byte mapping, signed ordering, bounded count or errno and fail named assertions. Required ILP32 CI records both signedness variants. |
| `check-libcalc` | `lib/libcalc`, the clean-room implementation of `docs/research/picomite-maths-clean-room-spec.md` (scalar functions, statistics, vectors, row-major matrices with a 1-norm condition estimate, complex numbers, quaternions, FFT, interpolation, element-wise list operations, CRC, a seeded generator, base64 and a PID controller), compiles as strict C17 and runs `tests/libcalc/calc_test.c` against the specification vectors natively, at ILP32, under ASan/UBSan and against the tree's own `lib/libm` sources compiled for the host. FFT output agrees with a reference sum to 4 eps log2(n) sqrt(n) times the input 2-norm for n from 4 to 1024; an estimated condition number above 1/(n eps) returns `CALC_E_ILLCOND`. Every mutant `calc_mutate.py` writes must be rejected. The test calls every status-returning entry point once per required pointer with that pointer NULL (`check-null-sweep` holds the sweep to the entry points of `mathematics.h`, calibrated by a copy of the test without one entry), requires the exact power-of-two scale relation of the statistics, normalization, determinant, condition estimate, rescaling and interpolation at 2^-1000 to 2^1000, compares `atanh` and `atan` next to their poles with mpmath values, and checks the PID derivative against a ramp and a held step. `check-libcalc-cross` (cross tier) compiles the library for Cortex-M0+ and holds its imports to an allow-list that a `malloc` negative control must break, and `check-qemu` runs the test as a Thumb-1 program with libgcc soft-float under qemu-arm with `REQUIRE_QEMU=1`, without the host `<complex.h>` comparison grid. The gate establishes host and emulated behavior; the board's ROM float routines are unmeasured (`docs/research/libcalc-implementation.md`). |
| `check-libbn` | `lib/libbn/bn.c`, the `BN_*` subset OpenBSD dc(1) and bc(1) call, compiles as strict C17 and runs `tests/libbn/bn_test.c` against `vectors.txt`, which `gen_vectors.py` derives from Python's integer arithmetic: addition, subtraction, multiplication, division with remainder and by zero, exponentiation, right shift, bit masking and testing, word arithmetic, comparison and decimal and hexadecimal conversion. Native, ILP32 and ASan/UBSan variants record receipts; the test also counts live allocations and injects allocation failures. Every mutant `bn_mutate.py` writes must exit 1 with a `FAIL` line inside 120 seconds. `check-libbn-cross` (cross tier) compiles a Cortex-M0+ object and holds its symbol imports to an allow-list that a negative control importing `__aeabi_lmul` and `__aeabi_uldivmod` must break, and `check-qemu` runs the same test as a Thumb-1 program under qemu-arm with `REQUIRE_QEMU=1`, so a missing emulator fails the tier. `docs/research/openbsd-dc-bn-port.md` records the dc differential against OpenBSD's libcrypto. The gate establishes host and emulated behavior, not dc(1) on the board. |
| `check-dcbc` | `usr.bin/dc` and `usr.bin/bc`, the OpenBSD sources of `docs/research/openbsd-dc-bn-port.md` with the edits that note lists, compile from the tree against `lib/libbn` as strict C17 under `-Wall -Wextra -Werror` (bc through `bison -y` and `flex`, the grammar and scanner generators `usr.bin/bc/Makefile` uses) and run the 709 cases of `tests/dcbc/cases.py` at native width, at `-m32` and under ASan/UBSan. Every dc and bc is linked with `zero_alloc.c`, which gives `malloc(0)` and `realloc(p, 0)` the tree's NULL answer that a host C library lacks, so `dc -e '5sa 0;a R la p'` (a copy of an empty register array, which the allocation wrapper treated as exhaustion) is held at 5 as the pinned OpenBSD dc prints. 284 cases carry an expectation computed here, not by any dc or bc: scale-zero arithmetic and output bases 2, 8 and 16 against Python integers, a register in each of the 257 pages of the extended table with a model of values, neighbors, stack registers and arrays, 700 and 2,500 long variable, array and function names, 143 fractional-remainder cases for dc `%`, dc `~` and bc `%` against `a - b*q` computed with Python fractions at POSIX scale `max(scale + scale(b), scale(a))` (the tree's deliberate divergence from the pinned OpenBSD sources, `docs/research/openbsd-dc-bn-port.md`), and the leading, sole and repeated array arguments of a bc call. The other 425 compare exit status, stdout and stderr with `golden.json`, which `gen_golden.sh` records from the pinned sources linked against libcrypto and libedit: 294 random operator programs, the dc and bc option handling, bc functions, loops, arrays, bases and the `-l` library functions `s c a l e j`. `check-peak` holds dc's live heap at `-m32` under ceilings in `peak.json`: one register under `-x` peaks at 4,413 bytes where allocating every register page at start measures 790,845, and 808!, a 2,001-digit number, peaks at 9,694. Three loops hold the heap near its 3.5 KB base: 10,000 passes of `0J`, 1,000 passes that move a register frame with `La`, `Sa` and `la`, and 1,000 passes that replace a register's top value with `sb`; before `skipN` freed its count and `stack_push` and `stack_set_tos` took over the array, they leaked 36, 165 and 219 bytes per pass. `check-mutants` builds dc and bc from 21 faulted copies of the register table and the `J` count in `bcode.c`, the array ownership of `stack_push` and `stack_set_tos` and the copy of an empty array in `stack.c`, the scale of the remainder in `bcode.c`, and the name table and the leading array argument in `bc.y` (page index fixed, slot index truncated, pages left uninitialized or never allocated, an eager table, a shortened register range, key compare on the first byte only, rehash that drops entries, a table that never grows or never probes, a dropped key or count, function and variable names sharing a code, a `J` count left allocated, an array copied where it is transferred, a zero-byte grow for an empty array copy, the remainder digits left unscaled in `%` and in `~`, the remainder labeled from the operands alone, the leading array argument rejected); each must fail a case, a ceiling or its 10-second bound. Every case and mutant run starts in its own process group through `run_bounded` of `tools/test_execution.py` (`tests/dcbc/procgroup.py`), so a timeout also ends the dc that bc forks and a SIGINT or SIGTERM of the driver stops the group before the driver exits; `mutate.py` fails when a process of a mutant build directory outlives its run, and `check-process-groups` calibrates that scan against a single-child kill (the scan must find the orphan) and the group launch (its scan must come back empty), then terminates a driver inside a case with SIGTERM, once through a detached launch (the scan must find the group) and once through `run_group` (its scan must come back empty). `check-grammar` holds `bc.y` at the OpenBSD grammar's 1 shift/reduce and 16 reduce/reduce conflicts, which the bc build silences because an LALR bison cannot `%expect` reduce/reduce conflicts; `check_grammar.sh` matches each whole count, so 116 reduce/reduce conflicts fail, and before judging `bc.y` it rejects fabricated 116, 216, 17, 11 and 2 counts and a copy without the multiplicative `%left` (106 shift/reduce). The `-m32` variant needs the 32-bit C library headers as well as `tools/compiler-probe.sh`'s `-m32` runtime, and prints a SKIP without them; the provisioned ILP32 CI job runs it, `check-peak` and the heap-judged mutants (also `-m32`; elsewhere those mutants print UNJUDGED) as `bmake -C tests/dcbc check-ilp32 check-peak check-mutants REQUIRE_ILP32=1` (label `posix-dcbc-ilp32`), where a missing runtime fails. Only Linux hosts run the gate; another host prints a SKIP and no execution occurs. The gate establishes host behavior at two widths, not the a.out on the board, and bc's fork to the dc evaluator runs on the host's `fork` only. |
| `check-libc-output` | Exact fprintf, vfprintf, fputs, doprnt and flsbuf sources execute with injected descriptor writes at native/ILP32 widths and under ASan/UBSan. Cases pin counts, batching, short/failing final writes, first-failure termination, temporary-buffer release and caller/heap/update-stream ownership and flag propagation. Six mutations remove counts, capacity, pointer lifetime, flush failure, first-failure termination or the private 256-byte chunk bound. Twelve payload lengths exercise every failed/short-write position across fprintf/vfprintf/fputs, exact delivered prefixes, maximum write size and ownership cleanup. Required ILP32 CI records the designated variants. The arithmetic runner executes integer/float fixtures under ASan/UBSan with a 15-second timeout and rejects a decimal-grouping mutation with UBSan. Cases cover maximal literal width/precision, cumulative/sign/prefix overflow, INT_MIN width, truncation counts, early formatter failure before %n, printf/vprintf counts and sprintf/vsprintf results. Portable fixtures link the long-long helper; absent-helper behavior remains a separate target boundary. |
| `check-cat-contracts` | cat's fixed-block raw path over read, write, descriptor and diagnostic shims: empty input, target-size reads, complete short writes, read and write failures, zero writes and invalid descriptors; a host executable also pins raw multi-file copying, every historical display option and self-output refusal |
| `check-dd-contracts` | dd's operand arithmetic, its behavior after a failed read, and where it truncates. Built at ILP32, because `off_t` is `long` and `long` is four bytes on the target: a 64-bit host would refuse the operands for being large rather than for wrapping and would measure nothing. A C harness renames `open`, `read`, `lseek` and `exit` and asserts the exact call sequence, since no ordinary file fails a read on demand; the synthetic input is bounded, so a copy that stops advancing past the failed block fails by name in under a second rather than looping. A filesystem run covers `seek=` preserving what it steps over and `conv=notrunc`. 40 checks. Three inverted sources calibrate it: dropping the checked arithmetic fails 8, dropping the error-path `lseek` alone fails 9, dropping the `O_TRUNC` removal and the `ftruncate` fails 4. Reverting the `lseek` alone fails harder than reverting both read-error hunks together, which is independent evidence that the two are one repair. The conversion tables are held to the three dd used to carry: `atoe` and `etoa` are bijections and exact inverses over all 256 bytes, and the four-exception form of `atoibm` reproduces the 256-byte table it replaced entry by entry, which the suite keeps verbatim as its reference. `atoibm` is asserted *not* to be a bijection, since 91 and 213 both reach 173 and 93 and 229 both reach 189, so no inverse of it exists. End to end, `conv=ascii` after `conv=ebcdic` returns every one of the 256 bytes through the real program, `conv=ibm` differs from `conv=ebcdic` at exactly inputs 33, 91, 93 and 124, and a short `cbs=` block pads with the EBCDIC space the table gives for 0x20. Dropping one exception fails 3 of 1290 table checks and 2 of 20 end-to-end; making the fall-through read `etoa` fails 232 |
| `check-rmdir-contracts` | rmdir's component-wise `-p` behavior over a temporary host filesystem: complete and trailing-slash chains, partial removal, preserved initial failure, continued multiple operands, `--` and usage; an exact-source syscall shim pins the top-level root stop before an empty pathname |
| `check-packed-margin` | `tools/check_packed_margin.sh`, the check `sbin/adminbox/Makefile` runs after every link on the packed size `hsaout -s` reports: the budget of N blocks holds (N - 1) * 1024 packed bytes (`hsaout_blocks` adds one indirect block past four), and the build prints the size, the cap and the margin and fails when the margin is under `MIN_PACKED_MARGIN` (128 bytes) or negative. The gate runs the script on known sizes: 22,872 bytes at 25 blocks passes with margin 1,704; a margin of exactly 128 passes and 127 fails; 24,576 (an exact fit) fails the 128-byte requirement; 24,607, the size that stopped the GCC 14.2.1 build, fails with and without a margin requirement; malformed operands exit 2. It judges the script, not the image: the image's margin is judged on each compiler that builds `adminbox`. Host-only. |
| `check-reboot-contracts` | `sbin/reboot/reboot.c` compiled unchanged on the host with its system calls (`reboot`, `kill`, `sync`, `sleep`, `geteuid`, `open`, `syslog`) replaced by recorders, run per case in a forked child: `bootloader` and `reboot -B` without `-y` must exit 64 and `-y` as a non-root user must exit 77, each with no call recorded (the refusal comes before syslog, sync and signals); root with `-y`, in either option order, must end in `reboot(RB_HALT|RB_BOOTLOADER)` (0x1008); plain `reboot`, `reboot -q`, `halt` and `-y` on them keep flags 0 and RB_HALT. The harness build shadows no C library header beyond `sys/reboot.h` and `utmp.h` (the shim directory is checked against that allow-list, calibrated by a copy holding `sys/signal.h`, which the macOS SDK's `<signal.h>` and `<sys/wait.h>` need unshadowed), and two probes without a shadowed header model a C library lacking `_PATH_WTMP` and a `kill()` in the shim's reach: each compiles with the shim and fails with its fallback removed. Five mutants (no root check, no confirmation check, confirmation always set, `-y` lost, `-B` losing its flag) must each fail the same harness, and the script's own `sed` must change the source. The same target runs `usr.bin/boardinfo/boardinfo` over stub `sysctl` and `mount` commands: every asked name printed, a name the kernel lacks printed as `unavailable` with exit 0, the PicoCalc line decided by the battery register, the mounts listed, the flash unique ID line joined from the two signed halves of `machdep.flash_unique_hi` and `_lo` (stub values with the top bit set in each half must give `deadbeef80000001`, with the target printf's 32-bit `strtoul` wrap modeled by a stub), `unavailable` for a kernel lacking a half, and four mutants caught (a misspelled kernel name, a signed decimal format, swapped halves, a misspelled half). The wrap itself is modeled, not run: the target `printf` is not exercised here. Host-only; the boot ROM entry itself is a board action and stays outside every gate. |
| `check-tee-contracts` | tee's exact source over injected reads, writes, opens, closes and signals: interrupted reads, short writes, zero writes, isolated output failure, descriptor capacity and failure status; a filesystem run pins append, truncation, grouped options, `--` and literal `-` operands |
| `check-lex-tables` | `usr.bin/lex` compiled for the host with `-DSMALL`, the table sizes the target program uses, over 20 grammars that each need more than one table holds (positions `%p`, packed transitions `%a`, packed character classes `%k`, states `%n`, parse-tree nodes, large character classes, the definition and start-condition tables, the pushback stack, the token buffer and the input line) plus a `%option` line naming an option this lex lacks: each must exit 1 with the diagnostic that names the table, and the tree diagnostic must carry the input file name. Three grammars that fit, among them `%option nounput noinput`, and the shipped `share/examples/lex` and `games/atc/lex.l` grammars must exit 0 and print a scanner; `scan.l` must exit 1 with "Parse tree too big", since it needs 967 of the 650 nodes. The run repeats under AddressSanitizer and UndefinedBehaviorSanitizer, where a store past a table aborts instead of exiting 1, and 17 mutants that each drop one check must fail it. Without a sanitizer runtime the second run and the mutants print a SKIP line. The gate executes host x86-64 code; it does not run the a.out, and the pre-fix sources fail 16 of the overflow grammars with a sanitizer report |
| `check-time-contracts` | the exact `usr.bin/time` source linked with the `sbin/utilbox` dispatch template and a `wait3` shim against the host libc, run as `time` and as `utilbox time`: exit statuses 0, 1 and 37; 127 and a named diagnostic for a missing program; 126 and a named diagnostic for a program without execute permission; 128 plus the signal for SIGINT, SIGQUIT, SIGKILL and SIGTERM deaths; the retry of one interrupted `wait3`; status 125 and a diagnostic, without a retry loop, when `wait3` fails with ECHILD. Five mutants (no EINTR retry, `status >> 8`, a missing program reporting 1, a non-executable program reporting 127, retry on every error) must be rejected by the contract itself under gcc and clang; a mutant that fails to build or leaves the source unchanged is an error. It executes on the host libc; the target a.out runs only on the board |
| `check-libtcl-contracts` | lib/libtcl's own source, built for the host with the library's `TCL_FILE_CMDS` and `TCL_ENV_CMDS` configuration and linked with the address and undefined-behavior sanitizers, runs each case in a child under an alarm. The final host link treats linker warnings as fatal. The `pwd` case compares Tcl's result with `getcwd()`. The pipeline case passes immediate input through the real temporary-file path, reads the child output, waits for successful exit and requires empty stderr; the first fork also exercises zero-entry wait-table growth without a null-source copy. Two commands joined by semicolons, one doubled, must both run, and the `regexp` and `regsub` commands must answer 1 with their variables set on a match and 0 with the `regsub` variable unset on a miss; `regsub` must also answer 1 for a match ending at the start, keep the case of the text after a `-nocase` match, match `^` only at the start across `-all`, and step past an empty `-all` match. Scripts sized just past 65535 bytes cover a variable's value through `Tcl_SetVar2` growth, the interpreter's append result through `split`, a bare word substituting two 65536-byte values, an expression's variable operand, and `lrange`/`lreplace` with `end` past the former 30000 and 32767 sentinels, 65536 `upvar` references to one global that is then unset, and a 65535-byte pattern whose length once equaled an unused cache slot's -1; direct regexp calls cover failing `*` and `+` backtracks, a 70000-character repeat matched outright and through a full backtrack, the refusal of a compiled program longer than the two-byte `NEXT()` offset reaches, and a 70000-character submatch through `regexp_substitute()`. Fifteen mutated copies of the library each restore one former defect, the separator `Tcl_Eval` did not skip, the inverted regexp result test, a `regsub` loop defect, or an `unsigned short` width or sentinel, and must fail their case by alarm, sanitizer report or wrong result. The library objects compile with `-w`, because lib/libtcl/Makefile keeps `WARNLEVEL=legacy`, and without the undefined-behavior `bounds` check, which under clang reports every write through `Var`'s four-byte trailing `string` member that `NewVar()` sizes by allocation; ASan still bounds those accesses by the real block. Both GCC and clang run the gate; the harness compiles with `-Wall -Wextra -Werror`. The receipts are native-width variants; a host without the sanitizer runtime records skips. The gate does not execute tclsh on the board or at ILP32. |
| `check-du-contracts` | du's exact source on a host filesystem: ordinary, `-a` and `-s` output; more than 1,000 simultaneously live hard-link identities; incomplete link sets; defined overcounting after injected allocation exhaustion; multiple-operand failure, trailing-slash restoration and the 1,024-byte target path bound. The exact host object excludes `telldir` and `seekdir`, while a fixture that imports both calibrates the rejection path, because a location from one directory stream has unspecified meaning in a reopened stream |
| `check-resize-contracts` | the exact resize reply parser accepts only `ESC [ rows ; columns R` with values from 1 through 999 and no trailing byte; focused cases cover leading zeroes, signs, whitespace, missing fields, a missing `R`, extra separators and overflow |
| `check-printf-contracts`, `check-printf-contracts-ilp32`, `check-printf-contracts-cross` | The exact utility source compiles under strict C17 with warnings as errors and executes at native width, under ASan/UBSan, and at ILP32; the target gate compiles the same source for Cortex-M0+. Sixty-eight checks cover `%b`, `\c`, decoded-byte precision, embedded NUL output, ordinary and numbered format reuse, malformed and nonnumeric continuation, target-width signed and unsigned integer limits, quoted-byte operands including trailing bytes and a terminating NUL, missing operands, literal and dynamic field bounds, narrowing wrap, malformed formats, repeated flags, and standard-output failure. The native target rejects a known-bad executable that accepts every invocation without producing the required output. Runtime variants publish distinct execution receipts; unavailable optional runtimes produce explicit skips. The selected byte-locale subset remains open pending an executable audit of every required XBD File Format Notation facet and utility-specific exception. Issue 8 permits omission of floating conversions and defines `%c` in bytes; positional star operands are an optional extension and mixed numbering is unspecified. The gates stop short of board execution. |
| `check-recovery-utility-contracts`, `check-recovery-utility-contracts-cross` | The exact readlink, realpath and uudecode sources compile under strict C17 with warnings as errors. Native filesystem cases cover one-operand handling, readlink newline selection and failures, realpath `-e`/`-E` precedence, canonicalized parent aliases, missing-final resolution, dangling and looping symbolic links, missing prefixes, trailing slashes and standard-output failures. A wrapped-libc variant refuses final symbolic links, which proves that the applet applies its bounded link traversal before entering the target's legacy resolver. Traditional and base64 uudecode cases preserve every byte through NUL and high-bit values and retain file mode output. Header-selected uudecode names reject parent-relative, absolute and dot components; an operator-selected `-o` path retains normal directory use. Traditional decoding rejects a malformed or short encoded line and a missing `end` footer before reporting success. Base64 decoding rejects a high-bit input byte without a signed table index. Both decoders propagate output failures. Complete base64 padding and `====` footer validation remains an open residual. ASan/UBSan exercises malformed decoder input. A compiled executable that accepts every invocation and stays silent must fail each native utility group and the sanitizer group. Execution receipts distinguish native and sanitizer runs; unavailable sanitizer runtimes produce explicit skips. The cross target compiles all three sources for Cortex-M0+, measures the realpath frame with GCC stack-usage output and enforces a 704-byte static-frame ceiling. A 1,032-byte fixture calibrates the oversize rejection path, and a synthetic dynamic-frame report calibrates the classification rejection. The cross gate stops short of target execution, packed-root fit and board behavior. |
| `check-timeout-contracts`, `check-timeout-contracts-cross`, `check-timeout-target-link` | The exact timeout source compiles as strict C17 with warnings as errors and executes against native process-control and signal primitives. The host witness covers usage and invalid-input status 125, symbolic signal names, decimal duration suffixes, zero duration, 124/125/126/127 status selection, child exit and catchable or uncatchable signal status propagation, `-p`, `-k`, SIGCONT after a stopped status, supervisor-led process-group signaling, `-f` child-only signaling, inherited dispositions and masks, selected-signal reset, external-signal forwarding, and successful-path output silence. A PID-publication control exposes an existing empty file followed by an unterminated decimal prefix, accepts the newline-terminated positive decimal value, and rejects malformed publication after the publisher exits. A trivial executable and fifteen source mutations calibrate the behavior oracle; the mutations change status 124, default group signaling, 126/127 selection, SIGCONT delivery, signal-status mimicry, uncatchable-signal handling, signal-action flag initialization, the selected signal's child disposition, the inherited blocked-`SIGALRM` parent mask, process-group leadership, pre-fork `SIGCHLD` handling, temporary self-signal ignore, pending self-signal drainage, deadline preservation after external forwarding, and zero-duration kill-after disabling. A test-only `fork()` interposer rejects a launch while `SIGCHLD` remains ignored, so the inherited-ignored-`SIGCHLD` witness deterministically rejects post-fork handler installation. A test-only source `sigaction()` interposer rejects a nonzero flag field in the signal-status mimic path. The two self-signal controls independently reject restoration of the inherited disposition before group delivery completes and omission of the explicit unblock/reblock drain. Every potentially nonterminating mutation has a one-second deadline and exact recorded child-PID cleanup. The cross gate compiles the exact source and archive-isolated `setpgid()` wrapper for Cortex-M0+. Its stack report enforces a 136-byte `main` frame, a 48-byte `parse_duration` frame, and a derived 184-byte pre-fork call-chain ceiling, each component the largest frame a supported Arm GCC reports (13.2.1: 128 and 48; 14.2.1: 136 and 40; 16.2.0: 128 and 40); an oversized duration structure calibrates rejection. The target-link gate cleans and relinks the RP2040 a.out with the shipped libc. These gates establish host behavior and target compilation/linkage, not packed-root admission, Renode behavior, or board behavior. |
| `check-find-contracts` | the locate database builders bigram and code from usr.bin/find over a generated pathname list: the pair stream, the coded database decoded back through an independent reader, the escape code for a count outside the byte range, the 256-byte header padded from a short bigram table, control-byte squelching, a final line ending at end of file without a newline, an empty list, a missing operand and an unreadable table. A host build of find itself, with tests/find_contracts/host_compat.h placing absolute pathnames under a scratch root, walks a start path ending in one or two slashes and prints it as given, follows a link and refuses a regular file named with a trailing slash, reports a missing start path with exit status 1 whether it comes before or after a readable one, matches `-name` against the last component of a slash-ended start path and of `/`, walks the start path `/`, and names each directory it cannot enter (mode 000) or open (mode 100) on standard error with exit status 1, including directly under `/`; the unreadable cases report a skip for a user that mode 000 admits. The record bound holds from both sides: a pathname of `MAXPATH-1` bytes is a record, and a longer one is refused by a message naming the bound rather than split into two records that each name a partial path. Source assertions reject every call to `gets(3)`, and each run carries a watchdog so a read that stops consuming fails by the case's name. Mutations that drop the newline strip (7 checks fail) and that drop the bound report (8 fail) calibrate the behavioral cases, while restoring `gets(3)` fails the tier at its implicit declaration |
| `check-backgammon-contracts` | the shipped `games/backgammon/subs.c` linked against stand-ins for its siblings, driving `readc()` from a pipe and `crterase()` over the erase characters a terminal is set to. `readc()` ends the game on `tchars.t_intrc` and on nothing else, so it hands `CERASE` back for `table.c` and `save.c` to compare, and a rebound interrupt character moves the exit with it; `crterase()` answers from `LCRTERA` in the local mode word, which the console drivers set and `stty(1)` and gettytab change, and from nothing else: the suite drives every erase character the game can be given against each setting of the flag, because which of backspace and DEL is bound to erase is independent of what the display does with the byte written back. Each case is read from a child process, so a regression in the quit character reports rather than taking the run down with it. Calibrations that fail it: the fixed `'\177'` quit (4 of 33 checks) and the fixed `'\003'` quit that 2.11BSD patch 478 proposed (2 of 33); and, for the display class, reading the erase character in any of its three forms, reading `LCRTBS` in place of `LCRTERA`, or answering yes unconditionally (10 of 33 each) |
| `check-id-aliases` | id, whoami, groups and logname over stubbed identity calls |
| `check-pty-runner` | bounded terminal-child completion, delayed output, output after script expectations, nonzero and signal status, terminal closure before exit, timeout cleanup and a rejected output-loss control; Linux host CI owns execution |
| `check-tiny-utility-multicall` | true, false and nohup dispatch, arguments, signals, priority, streams, terminal and exit status |
| `check-portable-utilities` | getopt, yes, strings and users, with write-error injection; chown's `owner:group` and `owner.group` operands on the caller's own file, its refusal of an empty owner or group, and rm's and mv's `--` and `-` operands |
| `check-architecture-isolation` | the two maintained ARM tuples, invalid registry inputs, all generated ARM kernel Makefiles, default and opt-in traversal, the 1,032-row relocation map, the exact retained portability-selector set, filesystem composition, atomic tuple publication, and cleanup failure visibility; deliberate bad fixtures calibrate every class |
| `check-legacy-pdp11-v7-runner` | with `BUILD_PDP11_V6=yes`, the unit tests of the isolated PDP-11 V7 reference runner; the three tests that publish evidence use Linux renameat2 and skip elsewhere, saying so |
| `check-legacy-pdp11-v7-reference` | with `BUILD_PDP11_V6=yes` and `PDP11_V7_IMAGE`, the external SIMH/V7 image, profile, transcript, and simulator identity; the result does not test the repository emulator |
| `check-netbsd-imports` | every file under `sys/fs/v7fs`, `sbin/newfs_v7fs`, `sys/fs/msdosfs`, `usr.sbin/makefs` and `sbin/newfs_msdos` matches the SHA-256 in `tools/netbsd-imports.manifest`; a file carrying a local patch also reverses through its `tools/netbsd-patches` patch to the recorded NetBSD SHA-256, and no unlisted file sits in an imported directory, so an unrecorded local edit fails here. `tools/netbsd_imports.py selftest` first calibrates the tool against a scratch git repository: sync imports the committed bytes rather than an uncommitted working-tree edit and applies a patch, and verify rejects an altered byte, an altered patched file, a missing file, an unlisted file, a forged upstream hash and a missing revision line, while sync refuses `--add` and `--patch` paths that leave the tree, before any write. It establishes byte identity with the recorded NetBSD revision plus the recorded patches, not that the code is correct |
| `check-v7fs-core` | the imported NetBSD v7fs core (ten `sys/fs/v7fs` files), NetBSD's userland I/O backend `v7fs_io_user.c` and newfs library `sbin/newfs_v7fs/main.c`, built with `V7FS_EI` under address and undefined-behavior sanitizers: in the PDP-11 and the little-endian byte order, a 1 MiB image formatted by `v7fs_newfs()` receives a 12-byte file, a 40,000-byte file through the single-indirect block and a subdirectory with a 600-byte file; the core remounts the image and reads every byte back, and an independent reader built from the Seventh Edition layouts finds the same entries and bytes and accounts for every data block (85 in files, the rest on the free list, `s_tfree` equal to the list length) and every inode. Three mutants must each exit with the assertion status: a consistent but wrong 24-bit address order that only the reader can see, directory names stored one character short, and a newfs free list one block short per list block. The original regression scenarios cover formatter, inode-bound and superblock corrections: newfs over filled media leaves only inodes 1 and 2 allocated, a 16-inode volume allocates every slot through inode 16 and then refuses without disturbing `s_tinode`, inode 785 neither loads nor writes and sector 100 keeps its bytes, and a superblock with a negative or empty free-block cache does not mount; a superblock time of 0x90000000 (July 2046) mounts, reads back through the core and prints as `Mon Jul 23 00:38:24 2046` in `v7fs_superblock_dump()` (read as a signed count it would print 1910), a core writeback of 0xffffffff lands in the `s_time` field the independent reader decodes, and two mutants, one restoring the sign clause of `v7fs_superblock_sanity()` and one printing the signed count, fail that scenario in the little-endian order; the core with each patch reversed fails its own scenario by name. The `freeinode` layout is asserted on the host and, when `arm-none-eabi-gcc` is present, for Cortex-M0+. Both production backends compile with the alignment sanitizer and packed-member warnings; aligned and deliberately misaligned loads calibrate the sanitizer. Historical full-patch reversals retain their original alignment exemption for their functional regression scenarios. The gate then builds `usr.sbin/v7fs` for the host under the same sanitizers and drives it in both orders: `newfs`, `put`, `mkdir` and `put` into a subdirectory produce an image the same core read-back and independent reader accept; `get` and `cat` return the written bytes; `ls` lists `. .. hello big sub/`; `df` reports 1,953 free blocks and 58 free inodes, then 1,956 and 60 once `rm` removes the file and the emptied directory, which holds only because the tool releases an unlinked inode as NetBSD's `v7fs_reclaim()` does; a non-empty `rm`, a duplicate `put`, a missing path, a 15-byte name and `ls` of a file exit 1, an unknown command exits 2, and a block pointer past the volume makes `cat` exit 1 without changing the image size, each without a sanitizer report. `newfs` refuses 100 sectors and an inode list too large to leave room for the free-block cache without creating the target; a `put` that does not fit on a 128-sector volume exits 1 with the free counts unchanged and no partial file; and `get` refuses a directory source, its own image and a hard link to it, leaving each destination's bytes intact. The previous tool fails the first of these and, run by hand, leaked 40 blocks and an inode on the refused `put` and overwrote its image on the self-`get`. A second oracle uses the descriptor backend with `V7FS_EI`, `STATIC_BUFFER`, and `NDEBUG` on imported files. The fixed-pool case holds all three scratch slots, requires an `EIO` inode read, releases the slots, and rejects a mutant that returns an already-held slot. Injected read and write failures exercise inode-cache refill, block allocation, direct and indirect growth, inode writeback, and contraction retry; a raw reader accounts for all root pointers and free blocks in the transition fixtures. Inode-list iteration, inode-number lookup and directory replacement return injected read errors; rename returns injected source-inode read, parent-directory read and final inode-write failures, with directory entries checked afterward. A 14-byte name in the last directory slot exercises inode-number lookup at the end of a scratch block; an AddressSanitizer mutant restores the unbounded read. Targeted mutants hide each error and the regression oracle rejects them. The write-after-transfer fixture writes an entire sector before reporting failure; it is not a partial-sector or power-loss test. Creation tests inject one write failure after transfer at each file and directory publication stage, including a full parent block. On Linux, linker-wrapped writes inject formatter sector failures, and wrapped `fsync` and `close` exercise the four modifying commands and first-error reporting; those linker-wrap cases skip on other hosts. The formatter without its local patch accepts a failed inode-list write, and a flush mutant suppresses the four requested failures. Cortex-M0+ compile-time assertions check the 32-bit offset bound. Legacy direct slots are reused only when the free-list cache or a chained free-list block identifies the old block as free; allocated slots and failed free-list reads return an error. Multi-slot and successive-expansion cases check that all free stale pointers in the unused direct tail are normalized before allocation. An allocated tail pointer remains unchanged outside the requested growth, and rejecting an allocated slot within the growth range leaves earlier slots unchanged. A formatter regression replaces a larger filesystem with a smaller volume; a wrapped first-sector read failure preserves the existing image. Mutants that skip free-list traversal, accept an allocated slot, and read the old volume end reject the named regressions. A failed compensation can leave an image requiring inspection or repair. Patch reversals and targeted mutants calibrate the named failures. Host execution only; the GizmoBSD build of the tool is compile and link evidence, and no kernel or board path is exercised |
| `check-v7-format` | the kernel inode layer (`ufs_alloc.c`, `ufs_bmap.c`, `ufs_inode.c`, `ufs_namei.c`, `sys_inode.c`) built for the host at ILP32 with `V7FS` and the codecs in `sys/kern/ufs_v7.c`, over a four-buffer cache that fails the gate when a caller asks for a buffer it holds: it reads four files the NetBSD core (`usr.sbin/v7fs`) stored on a 4,096-sector volume across the direct, single and double indirect ranges, then creates files in each range, two directory levels with 41 names, a symbolic link and a 14-byte name, refuses a 15-byte name, removes files and truncates inside each range; the core reads every surviving file back byte for byte and cannot read the removed ones, and `tests/kernel/v7_check.py`, which shares code with neither, finds every data block free or named once, the free count exact and every link count equal to its directory entries. A 24-bit address stored through the 16-bit escape survives the inode leaving core. The run then presents foreign media: an address that names the superblock, an indirect root below the data area, a wide address whose disk inode fails to read, a device that ends after the first part of its last buffer, an inode number past the table and an owner of 65,536, each of which must fail with its error and leave the volume unchanged; then a truncation whose indirect root names the superblock, a wide address that cannot be stored, a superblock claiming one block more than the device holds (refused by the mount check, and the absent block retired when an allocation reaches it), a free total of 0 beside a usable cache, an allocated inode with a negative size or link count, an inode number of 65,535 refused before any device read, and a hole read from a buffer carrying a stale residual. Twenty-three source mutants (half-buffer address in the inode layer and in `rwip`, direct-address count, free-chain chunk, address byte order, escape store, directory size, record footprint, allocated-block hand-off, unchecked address, unchecked inode number, a failed wide-address read taken for a hole, a short transfer judged by the whole buffer, an admitted wide owner, an unchecked truncation address, an allocated absent block, an unchecked device extent, an unchecked size, an unchecked link count, a wrapping free total, an ignored wide-address store failure, an inode number checked after its read, a hole judged by its buffer's residual) each fail the run by verdict; a run that cannot load its inputs or execute fails the gate instead of counting as a rejection, since a run of the test program that outlives `V7_RUN_SECONDS` (default 120) fails the gate by name, and `v7_check.py` rejects six damaged images. The recipe is the `kernel.v7-format.ilp32` execution variant: a host whose compiler cannot build and run an ILP32 undefined-behavior-sanitizer binary records a skip, which `check-ilp32-execution` turns into an error. Host execution only: no kernel configuration sets `V7FS`, and no board has mounted a V7 volume. Also runs inside `tests/kernel check` |
| `check-msdosfs-core` | the imported NetBSD msdosfs core (`msdosfs_fat.c`, `msdosfs_conv.c`, `msdosfs_lookup.c`, `msdosfs_unicode.c` under `sys/fs/msdosfs`), the makefs forks `msdosfs_denode.c`, `msdosfs_vfsops.c` and `msdosfs_vnops.c` under `usr.sbin/makefs/msdos` and `sbin/newfs_msdos/mkfs_msdos.c`, linked with the `usr.sbin/msdosfs` front end and fixed buffer pool, built for the host under address, undefined-behavior and leak sanitizers with the flags `usr.sbin/msdosfs/Makefile` itself defines. `tests/msdosfs_core/fat_reader.py`, written from the FAT specification and sharing no code with the imports, judges every image: equal FAT copies, chains in range ending in an end-of-chain mark with exactly the clusters each size needs, long-name ordinals and checksums, `.` and `..` targets, no cross-linked and no lost cluster, the FAT32 FSInfo free count, and named file contents; six damaged images (a mirror byte, a long-name checksum, an orphan chain, a shared cluster, a file size and the boot signature) calibrate it first. On FAT12, FAT16 and FAT32 the session `newfs`, `put` of a 13-byte file and a 70,000-byte long-named file, `mkdir`, `put` into a subdirectory, a nested long-named directory with a second copy, and 24 long names that grow a 512-byte-cluster directory past one cluster produces an image the reader accepts with every byte; `cat` by a case-folded name and `get` return the bytes, `ls` lists the root and the subdirectory in directory order, a duplicate `put` under another case, a missing path, `rm` of a non-empty directory and of the root, `ls` of a file and `cat` of a directory exit 1 and an unknown command exits 2 without changing the free count, and removing everything returns every cluster but FAT32's root, each without a sanitizer report. `fsck.fat -n` and `mtype` cross-check each image when dosfstools and mtools are installed, and an image `mformat` and `mcopy` write reads back through the tool; each absent tool prints `not run`. With `SOURCE_DATE_EPOCH` the entry timestamps encode that time as UTC and a repeated session is byte-identical. A `put` that cannot fit leaves the image byte-identical, `get` refuses its own image under its name or a hard link and a directory source, and a reserved FAT value in a file chain or a directory chain makes `cat` and `ls` exit 1. A two-buffer pool runs the whole session and a one-buffer pool stops with `buffer pool exhausted`. On Linux a linker-wrapped `write` that fails the FAT mirror makes `put` exit 1, which holds only because `msdosfs_buf.c` records the first failed write that `updatefats` discards; a mutant without that check exits 0. Source mutants that skip the FAT mirror, write a long-name checksum one off, leave freed FAT16 clusters linked and keep a removed short entry live each produce an image the reader rejects by name. The forks without `msdosfs_denode.patch` list a broken directory as empty, the formatter without `mkfs_msdos.patch` leaks its sector buffer under LeakSanitizer on Linux (the control is skipped, and says so, where the address sanitizer lacks a leak detector), and, when `arm-none-eabi-gcc` is present, `msdosfs_wfile` without `msdosfs_vnops.patch` fails to compile for GizmoBSD on `<sys/mman.h>`. Host execution only; the GizmoBSD build of the tool is compile and link evidence, and no kernel or board path is exercised |
| `check-fat32-tail` | the loader composite and the locator that finds its tail on a FAT32 card. `tools/picocalc/mkloaderuf2.py` writes a kernel UF2 (N blocks of 512 bytes), zero padding to `roundup(N * 512, 32768)` and the root image, and refuses a kernel UF2 the PicoCalc UF2 loader would not fully program (bad magic, family other than RP2040, payload other than 256 bytes, target outside flash below the loader's own 16 KiB, numbering gap, trailing bytes) and, as its own requirement (the loader accepts another first block and then skips its boot2 handling), a first block outside flash sector 0, a root image without the `FSMAGIC1` and `FSMAGIC2` words of `sys/sys/fs.h`, one whose length is not `fs_fsize` blocks of 1024 bytes, or one below the minimums `tools/fsutil` enforces (`fs_fsize` at least 10, `fs_isize` from 2 to below `fs_fsize`), a root image holding a 512-byte-aligned UF2 block that targets SRAM (the loader would start the file as a RAM application while it skips the tail), and an output name that is not a lowercase-extension 8.3 name (the default is `gizmobsd.uf2`; the former `discobsd.uf2` builds with a warning that two matching files on the card fail closed). `sys/arch/rp2040/dev/fat32tail.c`, which stays free of kernel headers, is linked on the host against a sector-read callback over an image and returns the tail's first sector and sector count or one of nine distinct errors (read failure, not FAT32, file absent, fragmented, bad UF2 head, tail empty or not whole sectors, no file-system magic, damaged chain, ambiguous). It finds the file `GIZMOBSD.UF2`, or its former name `DISCOBSD.UF2` until a card has booted the new one, and counts matching entries in the root directory and each subdirectory of it: a second match returns the ambiguous error, so the kernel mounts nothing when the card holds both names or one name twice. The volumes are written by `usr.sbin/msdosfs` (built with a 32 KiB buffer) on `mkfs_msdos` volumes of 512 B, 4 KiB and 32 KiB clusters (sparse files; the 32 KiB volume is 2 GiB) with the composite and a 16 MiB root image in the root directory and in a subdirectory, its name in lower and upper case, behind a root directory of several clusters. `tests/fat32tail/oracle.py`, which is itself calibrated (a wrong root image and a one-byte difference in the tail must fail its extent check) and reads through `tests/msdosfs_core/fat_reader.py` and stays independent of the locator's code, checks each volume, finds the file by long or short name, states the extent from the layout and compares the sectors of that extent with the root image. Eighty-three cases (ninety with the independent-writer volumes and a built kernel) cover those twelve volumes, a volume at sector 2048, the former name alone in the root directory and in a subdirectory, the same name in the root directory and a subdirectory, both names in one directory, in two subdirectories and in the root and a subdirectory (each ambiguous), a copy in a deleted directory and a second file whose entry is deleted (neither counted), a volume label and a lower-case short entry, a live FAT other than the first, a file fragmented by the tool (volume filled, two holes freed, a file larger than either), FAT16, exFAT, a zeroed sector and thirteen BPB images damaged in eleven fields (reserved sectors and root cluster among them), sixteen sibling directories that share one chain of 4,000 clusters (the search stops at its budget; with a 100-cluster chain it ends absent), every UF2 head, tail and magic damage, and looping, short and out-of-volume chains. A read failure at every read of four volumes must return the I/O error each time, and on five volumes, 400 walks each with four of the sectors read damaged by a seeded generator must end inside the driver's read budget with a defined result and an extent inside the image. The locator itself stops its directory search after 20,000 sector reads (the root directory and 16 subdirectories of 512 sectors, scanned once) with the damaged-chain error. The locator driver runs under the address and undefined-behavior sanitizers. Thirty-three single-point mutants of the locator must each fail a case: no contiguity check, a case-sensitive name compare, no subdirectory search, an ignored match count, the former or the new name not accepted, no 32 KiB roundup, no magic check (each of the two words), a cluster base one cluster off, no tail alignment or minimum, a FAT12 cluster threshold, no FAT capacity check, no search budget (stopped by the driver's backstop), no reserved-sectors check, no root-cluster range check, a read error ignored, no last-block, block-count, block-number or magic check of the UF2 head, no minimum file size, a deleted entry read as live or as the end of the directory, a label read as the file, a directory matching the name, the live-FAT field ignored, only the first subdirectory searched, the volume start ignored and the extent one sector short or late. The locator also compiles under strict C17 and, when `arm-none-eabi-gcc` is present, for Cortex-M0+ at `-Os` with `-Wall -Wextra -Werror` and no include path (1,312 bytes of text with `arm-none-eabi-gcc` 16.2.0), which is compile evidence only; the same compile with the PICOCALC kernel's flags behind `<sys/param.h>` and `<sys/systm.h>` gives 1,253 bytes (a parameter named `read` failed `-Wshadow` there and is named `readfn`). When dosfstools and mtools are installed, six volumes written by `mkfs.fat` and `mcopy` (three cluster sizes, root directory and subdirectory), each also accepted by `fsck.fat -n`, join as cases, so the volumes are not all the product of one formatter; each absent tool is reported as `not run`. When `sys/arch/rp2040/compile/PICOCALC/unix.uf2` (or the file `FAT32TAIL_KERNEL_UF2` names) exists it joins as a case, and the gate says `not run` otherwise; the compile with the kernel's flags needs the `machine` and `sys` links that `bmake MACHINE=rp2040 kernel` makes in `sys/arch/rp2040/compile/PICOCALC` and reports `skip` without them. The work directory (`TMPDIR`) needs 900,000 KiB free; with less the gate skips the build, reports `skip` and exits 0. The head alignment is defined twice, as `FT32_HEAD_ALIGN` and as `HEAD_ALIGN` in the builder, and the gate compares the two. Host execution only: no kernel source calls the locator, no card or board is read, and the loader's flashing of the composite is a property of its source and of the host simulation recorded outside the tree, not of this gate |
| `check-fsutil-clock` | the time stamps `tools/fsutil` writes into an image, built from `tools/fsutil` without FUSE (`-Wall -Werror`) beside `tools/hsaout`'s library. An image is read back with `fsutil -vvv` under `TZ=UTC`, and the expected text comes from Python's `asctime`. `FSUTIL_CLOCK=2415919104` (0x90000000, July 2046), under a lower `SOURCE_DATE_EPOCH` and with a host file dated 2001, stamps the superblock and every inode time of `-n` with that count, `4294967295` and `0` do the same, and `--add` of a file whose host time is 3000000000 gives that file the count in its created, modified and access times. `SOURCE_DATE_EPOCH` alone stays a ceiling: the superblock takes 1700000000 and the 2001 file keeps its own time, a ceiling of 2415919104 caps the modification time of a file dated 3000000000 to 2415919104, an empty value is the host clock, and with neither variable the superblock time lies within 600 seconds of the host clock. A value of 4294967296, `abc`, `-1`, `" 5"`, `0x10`, `5x` or 23 digits (and an empty `FSUTIL_CLOCK`) makes `-n` exit 1 with a message naming the variable before it creates the image, and makes `--add` and `--repartition` exit 1, leaving an existing image byte-identical and leaving the path empty where it was empty (a valid clock lets `--repartition` create one); a read-only run ignores the variables. Seven source mutants calibrate the 28 cases: the previous 0x7fffffff bound fails the fixed-clock and `--add` cases, a fixed clock that only caps the host time fails the fixed-clock cases, a range check without an upper bound accepts 4294967296, a bad value that falls back to the host clock accepts `abc` and `--add`, a ceiling ignored above 0x7fffffff fails the ceiling case, `add_file` without `fs_source_time()` leaves the added file its host modification time, and `--repartition` without the value check fails both repartition refusals. The link step takes its object list as positional parameters, so a `TMPDIR` containing a space passes. `op_utime`'s explicit access time survives `fs_inode_save()` through `atime_explicit`; that path is part of the untested FUSE handlers. The FUSE handlers of `mount.c` (generated times through `fs_clock()`, `op_utime` through the range check and `fs_source_time()`) stay untested: they need a FUSE mount. Host execution only; no kernel boots the images |
| `check-corering` | `sys/arch/rp2040/rp2040/corering.c`, the single-writer rings and SIO FIFO doorbell between the two cores, compiled unchanged as strict C17 against a model of `FIFO_ST`, `FIFO_WR` and `FIFO_RD` (eight words per direction, `VLD`, `RDY`, sticky `WOF` and `ROE`). Under the address and undefined-behavior sanitizers, fixed interleavings place the other core's action at a register access or inside a handler and require, after every step, that unread entries imply a pending FIFO interrupt, that entries arrive once and in order across index wraparound, that a full ring and a full FIFO lose nothing, and that the credit count always leaves a free reply entry. Under the thread sanitizer two threads exchange 400,000 numbered requests and replies (`STRESS` overrides the count) with random stalls, servicing a ring only while the model's interrupt is pending. Sixteen mutants of the source must fail. Host execution only: it establishes the protocol on a host with sanitizer-defined ordering, and nothing about SRAM write ordering, the SIO block or a running core 1; no kernel links the file |
| `check-core1` | the two decision functions of `sys/arch/rp2040/rp2040/core1.h`, compiled unchanged as strict C17 under the address and undefined-behavior sanitizers. `core1_observe()`: a ticking clock stays quiet over 20 s; an undeclared stall is probed once at exactly 100 ms and again at 4 s, and resets with a record one sample later; each new stall is probed again and the longest stays on record; a declared 400 ms section stays quiet, including the sample that pairs a record from inside the section with a section read after it cleared; a declared section that never returns resets without overwriting its own record; the microsecond timer may wrap inside a stall. `core1_sup_tick()` and its companions: 100,000 answered pings, restart after two unanswered periods with waits of 1, 2 and 4 periods, a parked state after three restarts, a fresh budget on request, one miss forgiven, replies from an older ping, an older launch or another operation ignored, and failed launches counted. Twenty-four mutants of the header must fail. Host execution only: it establishes the decisions, and nothing about the registers that feed them |
| `check-crc32` | `sys/kern/subr_crc32.c`, the nibble-table CRC-32 the packed executable loader (`hsx_stream.c`), the host packer (`tools/hsaout`) and `tests/hsaout` share, compiled as a host shared object and compared with Python's `zlib.crc32` over the check vector `123456789` (0xcbf43926), empty input, every length 0..300 of seeded random data at eight start alignments and from random register states, incremental updates split at every offset of a 1 KB buffer, all 256 single bytes and 4099-byte zero and ones runs. Nine mutants (a flipped table bit, swapped and zeroed table entries, 3-bit and 5-bit shifts, a 7-entry index mask, a dropped second lookup, a skipped final byte, a masked input byte) must each be rejected; the unmodified bit-serial predecessor also passes, which shows the oracle accepts a correct CRC-32 of a different construction. Host execution only; the Thumb-1 cycle cost is read from disassembly and not measured by the gate |
| `check-fgrep-capacity` | fgrep's allocation boundaries and its command path over regular, empty and fifo pattern sources |
| `check-config-makefile` | the config tool regenerates the tracked kernel Makefile byte for byte |
| `check-swapram-evac` | the compressed swap pool's evacuation to flash, linking the kernel's swapram.c and subr_rmap.c. A pool image lacks flash blocks, so evacuation reserves an extent for every image before it writes one: five maps that are short by one or more images must return -1 with every image still in the pool, the free total unchanged, zero media writes and every swap address zero, and the exactly sized map must move all six images. A second build with `SDSWAP_ENABLED` (`swapram_evac_test_lost`) repeats every case and then lets the removable swap device leave at each of the 27 block writes of a four-image evacuation: the call must return -1 with no write after the loss, all four images still in the pool and expanding byte for byte through `swapram_in()`, the free total unchanged and every swap address zero; two mutants of `swapram.c` (pool space freed per image as written, reservations kept after the loss) must fail it |
| `check-fs-profiles` | every maintained profile composes against the maintained manifest with resolved parents, links, closures, and paths. Its default selftest rejects the two broken toolchain selections, the deleted-path cases, a `puzzles` selection without the `gamesdir` closure that creates `/usr/games`, an `sdcard` selection without its whole-card block node or its `/mnt` mount point, and the per-build selection cases (an unknown closure, a closure both added and removed, a multicall binary with no member, a removed member whose link another part needs) rejects `ridge` added to `picocalc-lean` (it needs `lcdgfx`), accepts the `picocalc` profile without `sdcard` and without `psramtmp`, accepts `picocalc-lean` with the five gamebox members and no `ridge`, and rejects `psramtmp` without its `/dev/psram1` node or without `/sbin/mkfs`; `distrib/rp2040/check-image-selection.sh` repeats the refusals through `IMAGE_WITH` and `IMAGE_WITHOUT`, accepts `IMAGE_WITHOUT=sdcard` and `IMAGE_WITHOUT=psramtmp` on the PicoCalc and `IMAGE_WITH=sdcard` and `IMAGE_WITH=psramtmp` on `base`, reads back `GAMEBOX_TOOLS` and `PUZZLEBOX_TOOLS`, the profile and the `sdcard*.img`, `flash*.bin` and `flash*.uf2` names each `BOARD` and `UNION_KERNEL` pair selects (a lean `UNION_KERNEL` on `BOARD=PICOCALC` selects `picocalc-lean` and the `-LEAN` names, and an explicit `PROFILE` wins), and composes `picocalc` and `picocalc-lean` to read their manifests: the PICOCALC Config enables `DEV_LCDGFX` and its root installs `/dev/lcdgfx` and `/usr/games/ridge`, the lean Configs enable no `DEV_LCDGFX` and the lean root installs neither path, and a lean root given `lcdgfx` and `ridge` must be reported (the known-bad input of that check). It also requires the `benchmark` root and a `picocalc` root given `IMAGE_WITH=coremark` to install `/usr/bin/coremark` (the calibration) and the `full`, `picocalc` and `picocalc-lean` roots to omit it, since the SD root carries CoreMark. That check reads Config text and the composed manifest; the kernel stays outside it. With `BUILD_PDP11_V6=yes`, the same target consumes the two legacy fragments and additionally rejects an emulator without its pack, a PDP-11 closure without its emulator path, and a V6 closure without its guest path. `sys/arch/rp2040/doc/PROFILES.md` is the authority |
| `check-legacy-pdp11-v6` | with `BUILD_PDP11_V6=yes`, the isolated host build of the emulator boots the V6 pack on a pseudo-terminal |
| usr.bin/stevie, kilo, menu `test` | each editor driven through a pty |
| usr.bin/tail, sort `test` | output modeled against the host for every option |
| games/keen, fifteen `test` | a seeded game played through a pty; keen's four fixtures, 80 unchecked generator controls and 160 checked puzzles against an independent C17 row-permutation counter. Keen splits fixtures, unchecked cases and each checked size into bounded targets with private temporary files, so the jobserver can run the finite proof concurrently |
| `check-bubble-host`: games/bubble `test` | the rules half of `bubble.c`, compiled alone as strict C17 under AddressSanitizer and UndefinedBehaviorSanitizer, replays the vectors of `tests/vectors.txt` (neighbor sets of the staggered hexagonal board in both stagger parities and of the square board, trios, orphan drops and their scores, the descent after eight shots without a pop, the stagger flip and the new ceiling row, the floor loss, and the shot path of every aim against an independently coded walk) and checks over random boards that adjacency is symmetric and equals the overlap of terminal-column spans, that a shot rests on an empty cell beside a bubble or in the ceiling row, that a trio pops if and only if three same-color bubbles join, and that no bubble is left cut off from the ceiling. The host build is then played through a pty in both modes: the square trio, the staggered rows one terminal column apart, the hexagonal trio, an orphan drop, the descent counter and new row, the floor loss, the frame size and option parsing. `tests/mutants.py` makes 20 wrong copies of the rules, each of which must fail the logic test, and 9 wrong copies of the front end, each of which must fail the pty test. The gate establishes host behavior; the board's console is unmeasured. |
| `check-fourfall-host`: games/fourfall `test` | the rules half of `fourfall.c`, compiled alone as strict C17 under AddressSanitizer and UndefinedBehaviorSanitizer, replays every vector of `tests/vectors.txt` (shapes, kicks, collision, line clears, spawn, scoring, gravity, glyphs, the plumb line, the seven-piece bag and whole-game replays) and runs its own property, lock-timer and queue checks over random boards; then the host build is played through a pty for layout, the grayscale default, color and letter modes, the plumb line, the clear flash, pause, repaint, signals, exit restoration and option parsing. Every rules mutant must fail the logic test and every front-end mutant must fail the pty test (`tests/mutants.py`). The gate establishes host behavior; the board's console and timing are unmeasured. |
| `check-coil-host`: games/coil `test` | the rules half of `coil.c`, compiled alone as strict C17 under AddressSanitizer and UndefinedBehaviorSanitizer, replays the vectors of `tests/vectors.txt` (the 150 cells of the spiral at the corners of every lap, the shot line of every one of the sixteen directions, the insertion index on both sides of a ball and at both ends of the path, pushes that stop at a gap, runs, a clear with score, a miss, the front part holding while a gap closes, two gaps rolling at once, the rejoin of two parts with a combo-2 clear, the unrelated rejoin, loss at the last cell and win at an empty path) and checks over 200 random games that the spiral's cells are distinct and touch only their path neighbors, that the chain stays ordered inside the path with no run of three left, that the front part holds over a gap and that the shot line steps once along its longer axis. The host build is then played through a pty on a 53 by 32 terminal model: layout and borders within 24 rows, the spawn and advance order, color and monochrome cells, the sixteen-direction aim line, a clear followed by the combo-2 rejoin and the level change, a miss, the loss at the hole and the restart with a zero score, bare Esc and F1 pause, the real clock at level 9, signals, exit restoration and option parsing. `tests/mutants.py` makes 32 wrong copies of the rules, each of which must fail the logic test, and 19 wrong copies of the front end, each of which must fail the pty test. The gate establishes host behavior; the board's console and key rate are unmeasured. |
| `check-ridge-host`: games/ridge `test` | the rules half of `ridge.c` (`RIDGE_LOGIC`), compiled alone as strict C17 under AddressSanitizer and UndefinedBehaviorSanitizer, against tables worked out by hand: the rise of a full and of a cut jump tick by tick (jump speed 132, gravity 12, fall cap 96 sixteenths of a pixel), run acceleration and stopping distance on the ground and in the air, wall, ceiling, map-top and one-way-ledge contacts with the drop-through key, coyote time and the jump buffer at their tick boundaries, shards, spikes (the inset edges of the hit region), pits, checkpoints, the stomp window at both sides of its edge (including a landing on the floor in the tick that enters the crawler, and the apex of a jump, which is not a fall), crawler patrols, the goal, the clear bonus, level progress, game over, the camera's dead zone and clamps, the translation of raw key events (press, hold, release, a tap between ticks, lost events, case) and the level-data rules (start on solid ground, one goal, shard counts, spikes and flags on rock, crawler corridors with floor and headroom, no checkpoint spawn box inside a crawler patrol, at most six crawlers in any view). The respawn cases reproduce a checkpoint inside a patrol (the crawler stands still while the climber dies, so the touch would kill it again at the first tick) and require the grace period to hold, to run down only while no crawler touches, and to end. The key cases require that a held key's repeated PRESSED events fire jump, drop, pause, quit and confirm once until the release, that releasing one of two aliasing keys keeps the action held, and that lost events clear every key. 3,000 random contact trials compare `rg_move_x` and `rg_move_y` with a reference that moves one unit at a time and finds contact by rectangle intersection. A weighted A* search over the player's inputs then finds every shipped level completable and replays the winning inputs through `rg_tick` to the clear state; it is calibrated on pits 5 and 9 columns wide and walls 4 and 6 rows high, and its node budget is tested at exactly the needed size, one fewer, one and zero on exactly sized arrays. `tests/render_test.c` binds the two device calls of `games/gametile.h` to a model of `/dev/lcdgfx` and requires that the first frame paints all 1,600 cells once, that an unchanged frame and a still sprite stay off the wire, that a one-column scroll sends the two windows of the two changed cells, that a five-column scroll sends two runs of four around the one unchanged cell, that a one-pixel step of the player sends the three rows of its sprite box and one atlas upload, that two sprites whose boxes share tiles both appear in them (the climber's eye at (251, 198) beside a crawler two pixels away, and 400 randomized cluster frames, moved a few sprites at a time, against a per-pixel reference drawn terrain first and then each sprite with the climber on top), that the palette, static tiles, HUD text and sprite pixels (mirroring, frames, the world under the sprite, two sprites, a camera away from the left edge) are the values written out in the test, that a still sprite is recomposited when the scroll uncovers a cell of its box, that no one-column scroll of a shipped level sends more than 200 tiles, and, over 700 frames of play on each level and in every state with and without pause, that the panel the incremental frames left equals the panel a fresh view paints. `tests/mutants.py` makes 82 wrong copies of the rules, each of which must fail the logic test, and 31 wrong copies of the renderer, each of which must fail the render test. The gate establishes host behavior; the panel's bus time, the keyboard's repeat and release timing and the frame rate on the board are unmeasured. |
| `check-puzzlebox-host`: games/pzcommon `test` | the four puzzles of `games/puzzlebox` (flood, samegame, unruly, lightup), which run Simon Tatham's imported sources. The SHA-256 of every file under `games/pzcommon/tatham` must match `tatham.sha256`, and a changed copy and a copy with a file missing must each be rejected. Each puzzle's rule test (`tests/logic_<name>.c`, strict C17 under AddressSanitizer and UndefinedBehaviorSanitizer, leak detection on for all four; unruly's generator abandons a state per rejected attempt, and its test runs the generator through the reclaiming bracket of `games/pzcommon/pzscope.h` and then generates 200 games at the easy and normal difficulties and exercises the bracket's allocator directly) generates puzzles from fixed seeds and parameters, plays the puzzle's own solution through `execute_move` (flood and lightup one move at a time, unruly cell by cell, with the S move checked apart), judges the finished grid with a rule checker written in the test, and refuses bad parameters, descriptions and moves; Same Game lacks a solver, so the test searches for a clearing with its own depth-first search and replays it through `interpret_move` with the score the scoring rule gives. The host builds are then played through a pty on a 53 by 32 terminal model: 25 cases covering layout and borders within 24 rows, the largest boards and the refusal of larger ones, the printed solution played through the `!` test key, undo and redo, new games, the solve keys, hand-made fixtures of flood and samegame, the cursor and cell keys of unruly and lightup, `-m` monochrome and the Light Up walls that stay visible in it, seed repeatability, a 4000-character seed, Flood descriptions that use colors the console lacks a Flood grid of one color and the data segment held across 300 new Unruly games, the byte budget of the undo history, solving after the history has evicted the dealt state, bad arguments, escape sequences, signals and exit restoration. `tests/mutants.py` makes 17 wrong copies of the imported sources and 6 of the reclaiming bracket (never the tracked files), each of which must fail its rule test, and 34 wrong copies of the front end and wrappers, each of which must fail the pty test. The gate establishes host behavior; the board's console is unmeasured. A macOS host prints a SKIP and stops: the rule tests need GCC's `-fwhole-program` and GNU ld's section collection, so the Linux hosts carry the evidence.|
| `check-calc-host`: usr.bin/calc `test` | the host build of `calc.c` (strict C17, `-Wall -Wextra -Werror -Wshadow -Wconversion`, linked with the `lib/libcalc` sources) runs the line-mode table over a pipe and compares it with Python's `float`, `math` and `statistics`: infix precedence, unary minus below `^`, right-associative `^`, the nesting bound of 16 on parentheses, calls, prefix signs and exponent chains, every function and constant, degree mode, domain, overflow, syntax and division errors that leave the session intact, the RPN stack words, the programmer mode at 8, 16 and 32 bits, every unit of the table against its SP 811 factor written from the definition and 32 conversion pairs to 1e-9, temperature round trips, and three fixed vectors plus one regression against `statistics` to 1e-12. The same table runs under AddressSanitizer and UndefinedBehaviorSanitizer when the host provides them. A pty test (53 by 32 terminal model with scroll region, reverse video and cursor save) checks the item bar on the last row, the PicoCalc F1 to F10 sequences read from `sys/arch/rp2040/dev/picokbd_map.c` plus the vt220, Linux-console and modified-xterm forms, line editing, history, horizontal scrolling, and terminal restoration on `quit`, `^D`, F10, hang-up, `^C`, SIGINT, SIGTERM, SIGHUP and SIGQUIT. `tests/mutants.py` builds each deliberately wrong copy of `calc.c` (including one per unit factor, unit offset and constant) and every one must fail the named suite. The gate establishes host behavior with the host libm; the tree libm, the ROM float provider, the sgtty path and the board console are unmeasured. |
| `check-libwin-host`: tests/libwin `check` | `lib/libwin`, the strip compositor for the PicoCalc panel (`win.c` and the `/dev/lcdgfx` backend `win_lcdgfx.c`, strict C17, `-Wall -Wextra -Werror -Wshadow -Wconversion`), runs natively and under ASan/UBSan against `win_test.c`. The backend source is compiled into the test with `ioctl(2)` and `write(2)` replaced by a model of the `LCDG_WINDOW` / `LCDG_WIN_INDEX` / `LCDG_PALETTE` subset of `sys/lcdgfx.h` (it fails on a window outside the panel, a command inside a half-filled window, a write with no window or past the last pixel, a pixel byte above 15, and pixels sent before `LCDG_COLMOD` 0x55; a pixel outside the recorded damage may be rewritten only with the value the panel holds; it accepts writes of at most 1000 bytes, so the backend's short-write loop runs). The reference painter applies the painter's algorithm over the test's own copy of the scene, one pixel at a time, and shares only the font table with the library. After each of 10,000 seeded operations (create, move, resize, raise, destroy, invalidate, set title, flush, with windows partly off the panel and client operations that overrun their window) the model's pixels may differ from the reference only inside the pending damage, the strip's guard bytes and 2 KB after the scene must be intact, and after a flush the images must be equal. Fixed cases check that twenty scattered rectangles overflow the eight-entry damage list into a flush, that rectangles with a gap are not merged, touching ones merge into one window, and a partial overlap sends the shared pixels once; that a title equal to the stored one, as the window cuts it to 23 characters, does not send a window and returns before reserving room in a full damage list, while a prefix, an extension or a null title over a nonempty one sends the bar; the invalid-call refusals, the ninth-window refusal and the refusal of a window handle that belongs to a second scene; a failing backend, where the model fails one backend call in 150 during the random run (about 350 failures) and a fixed case fails a chosen call, and the test requires that a call reports failure exactly when the backend failed, that a failed call leaves the windows, their order, geometry and titles and the damage list as reported and keeps every pixel write inside the invalidated union, and that a later flush on a working backend makes the panel equal to the reference; and the byte counts printed as `MEASURE` lines. `win_mutate.py` writes 51 faulted copies of `win.c` (six for the damage cost rule: the comparison inverted, the strip term dropped, the pixel price ignored, strips counted without the floor of 5120 / w, a merge priced against the untrimmed pair; seven more for the one-bit strip path: bits rows least significant bit first, the two colors swapped, rows not padded to a byte, a third color accepted, the path never taken, a one-column strip packed, the path on by default) (a dropped damage rectangle on destroy, move, raise, hide and show, a list overflow that discards its rectangles, a merge across a gap, an off-by-one trim, client clip edges one pixel wide of the client area, reversed z-order, a strip one row too tall, a title unclipped and a title clipped to the window, a shifted glyph row, a short horizontal line, a failed flush that widens its damage to the whole panel, a swallowed backend failure in `win_create`, a handle of another scene accepted, focus not moved when the focused window is destroyed or hidden, a hidden window that still occludes, a hidden window that takes the focus or is picked as the next focus, a title bar not drawn distinctly, a raise that keeps the old focus, a new window that does not take the focus and a focus change that skips the old title bar, a `win_reserve()` that ignores its count, and four for the unchanged title: a title that damages its bar anyway, a compare that ignores the stored title's end, a compare cut one character short and a compare made after the damage list is reserved, and five for raise and lower, which damage only the box of the window's overlap with the windows it passes: the lower's box dropped, the whole window damaged on a raise, the windows on the wrong side read, hidden windows counted and the title bar left out of the box when the focus moves), 22 of `win_input.c` (a window cycle that does not reserve its damage, a cancel that restores size and position in two calls, a mode that survives its window's slot being reused, a decode loop that continues after a backend failure, a HOLD event decoded as a press, a release decoded as a press, a cancel that does not restore the geometry, a truncated escape sequence resolved as the Esc key, a modifier table not cleared by a lost count, the repeat and release of a consumed key reaching the window, an uppercase letter under Ctrl not lowered, unclamped move and resize, a bound key that also reaches the window, a mode that is not modal, an ESC lost before the next byte, a close request that ignores the handler's answer, and a decoder that writes past its two-event array, a modal window that does not stop the cycle keys, a modal state that survives its window's slot being reused, a handler failure swallowed and a close request answered with a failure swallowed), 6 of `win_lcdgfx.c` (the bits colors swapped, the bits byte count unpadded, a bits rectangle sent in indexed format, COLMOD not sent, COLMOD 0x66 sent, the 2-byte pixel price not recorded), 14 of `win_widget.c` (traversal that skips a control or visits a disabled one, a mnemonic that reaches the wrong control, a field cursor off by one, a list scroll off by one, a no-op check box set that records damage, a dialog that leaves the focus behind or stays modal, a list row not clipped, a field that repaints its whole width, a skipped reservation, an activation hook run after the state is stored, a field Enter always consumed and a dialog that checks room for one button only) and 15 of `win_input_dev.c` (a raw or tty dispatch failure swallowed by the loop, tty bytes not drained from a raw session so select spins, a lost count ignored, no poll of the event queue, a lone ESC never resolved, a batch drained only once, a timeout charged only when select times out, and for a kernel that wakes select on every event: a wake kernel still polled, wake assumed after the plain fallback, the wake request not made, the plain session not offered, an empty tty queue read, wake kept by a dead session and by close), and five unfaulted baselines (one per source); every mutant must exit 1 with a `FAIL` line and each baseline must exit 0. The same program checks the focus invariants after every operation (the focus slot names a live shown window or none and equals the test's own focus rule, every uncovered title bar is drawn in the color its focus state selects), the input layer (the two decoders against tables of every key the console sends, every strict prefix and malformed sequence of them, 200,000 fuzzed bytes with guard elements after the decoder's two-event output under the sanitizers, and every raw state and key byte; 2,500 seeded key strokes through each decoder against the test's own model of the binding table, the move and resize modes with their clamps, the focus rules and the handler event logs, compared with the per-pixel reference after each stroke; held Ctrl-W closing once, a lost count clearing Ctrl, cancel restoring an off-panel geometry exactly and a refused step keeping the mode) and `win_input_dev.c` against a model of the raw key session and the tty queue (on a kernel without the wake request select wakes only on typing presses and HOLD, RELEASED and modifier events wait for the 20 ms poll; on one with it every event wakes the wait at its own time in one select and a quiet timeout is one select, the tty bytes a raw session leaves are drained, a batch of eight events is drained, a lone ESC resolves when its wait runs out, a dead session is reported and timeouts are exact). With the backend failing at a chosen call or one in five, the input layer must report every failure at once with the scene, focus, stacking and mode as before and the same key working afterwards, cancel must restore position and size whole or leave them unchanged at every damage-list fill, a mode must end when its window is destroyed or its slot reused, and the descriptor loop must return -1 on a dispatch failure in both sources. A sweep runs fourteen operations (next, previous, close, destroy, hide and show with focus hand-off, create, raise, lower, focus, set_geometry, move, resize, set_title) at every damage-list fill level and both focus policies with the next flush failing: each must fail whole with scene, focus, stacking and mode unchanged or succeed, add no more rectangles than its reserved count (2, or 4 for the cycle) and never overflow the list. A tty source that stays readable with an endless incomplete escape sequence must end `win_input_wait()` within its timeout plus one poll. `widget_test.c` runs the widget layer (`win_widget.c`) on the same compositor against a second model panel that also accepts `LCDG_WIN_BITS` windows, with a per-control reference painter written from the geometry in `win_widget.h` (the font table is the only shared code) and a model of the keys (string model for fields, selection and scroll arithmetic for lists, traversal order, mnemonics, menus). It compares the panel with the reference for every control in focus, disabled, hidden, menu-open, list-scroll and field-cursor states; paints 400 times into clipped strips and requires every byte outside the clip and the guard bytes to be untouched; walks 150 random enabled and hidden layouts with Tab and F5 and requires each shown enabled control exactly once per cycle; checks each Ctrl-letter mnemonic against an explicit table; replays 4,000 seeded keys and state changes against the model and the reference image after every event; counts backend bytes (a no-op state set writes zero bytes, a changed status character is one 6 by 10 cell, a typed character in a focused field one 12 by 10 run); sweeps 21 widget operations at eight damage-list fills with the next backend call failing, requiring a whole failure (controls, focus, scene and damage as before) or an incremental repaint equal to a full repaint of the retained state; and drives message boxes (OK, Cancel, Esc, Ctrl-O, close request, Enter in a hookless field, focus return to a non-adjacent opener, modal cycle keys, failures in open and finish, and the control capacity of a dialog with and without Cancel). It does not run the kernel's session code or a board. The gate establishes the library and its backend protocol against a model of the panel; it does not run the kernel driver (`check-picocalc-host` does) or the board. |
| `check-picofetch-host`: usr.bin/picofetch `test` | the host builds of `picofetch.c`, `usr.bin/picotop/picotop.c` and the shared drawing layer `pcdraw.c` (strict C17, `-Wall -Wextra -Werror -Wshadow -Wconversion`) run over the fixture readings of `tests/hwinfo_fixture.c`, which fills `struct hwinfo` for eight named scenarios (a PICOCALC kernel, a PICO kernel, ADC readings present, failed battery, flash identity and PCM reads, levels near their limits, an unread flash identity, a kernel without `machdep.flash_jedec`, a peripheral clock apart from the core clock). `tests/render.py` applies the output to a 53 by 32 terminal model that fails on a cell outside the grid, an escape or SGR value outside the console's set, and a byte outside the cell codes, and that erases the last cell on an erase-to-end-of-line after a full row, as the console does. It checks the 79 glyph shapes the bank tier uploads against the shapes `pcdraw.h` documents, stated independently; the plain tier's exact lines with no escape and no byte above 0x7e; the absent and failed reading states, including the `Chip` line for the flash identity (identity, unread, absent, failed) and the `Audio` line for `machdep.pcm`; the mirror-ball logo square by square and one color per facet; bars at a sixth of a cell with their colors (a half bar, 19 sixths, a red nearly full root, a red 9 percent battery); the palette row; CR LF row ends under the bank tier; the report height of 30 rows (the core clock line carries the bus clock only when the two differ, and the battery line carries the backlight levels, so the two new lines fit); `-n`, `-l` and a narrow terminal; picotop's shares and rates from two fixture collections (80 busy of 200 ticks, per-process shares, disk transfers per second), the same shares from tick counters two thousand million ticks up, its three process orders, the two-segment CPU bar with its edge cells, the history graph, option refusals, and on a pty the keys, the interval bounds and the tty modes restored on `q` and on SIGTERM. The same tests then run as ILP32 programs (`-m32`), where `long` is 32 bits as on the target, so a product that overflows on the board fails on the host; a host that cannot link and run `-m32` prints a SKIP line and the overflow mutant reads `not run`. `tests/mutants.py` builds 47 deliberately wrong copies, as ILP32 programs where available, and every one must fail. The gate establishes the renderers on a host; `hwinfo_sysctl.c`, the `LCDIOC_SETGLYPH` upload and the sgtty path run on no host (the Renode PicoCalc tier runs them against the modeled panel). |
| `check-scrshot-host`: usr.bin/scrshot `test` | the pixel conversion and file writers of `usr.bin/scrshot/scrfmt.h` (strict C17, `-Wall -Wextra -Werror -Wshadow -Wconversion`), driven by `tests/scrfmt_test.c` one row at a time as `scrshot.c` calls them, for ten cases (widths 1 to 5 and 7, a pinned six-color image, the 256 by 256 sweep that visits every RGB565 value once, and 320 by 320 and 320 by 480 panels). `tests/check.py` builds the expected PPM (P6 header, RGB order), top-down 24-bit BMP (54-byte header, BGR order, rows padded to four bytes) and raw RGB565 bytes with `struct` from the same pixel rule and compares each file byte for byte; the six pinned colors are checked against hand-computed 8-bit values. Thirteen mutants of `scrfmt.h` (red and blue swapped in PPM or BMP, BMP rows unpadded or padding unwritten, a positive BMP height, a file size without the header, a wrong red shift, green or blue widened without bit replication, green read as five bits, RGB565 bytes read or copied in the wrong order, PPM width and height swapped) must fail it. The panel read in `scrshot.c` (the `LCDG_READ` rectangles and the ring top from `LCDG_XINFO`) runs on no host; the Renode panel model answers the memory read (`RAMRD`, 2Eh) from its graphics RAM since db8585c0e, which `check-picocalc` exercises with known pixels and the `-P` capture of `usr.bin/i86` exercises through the kernel's `LCDG_READ`; a board run of `scrshot` is not made |
| `check-backlight-host`: usr.bin/backlight `test` | the host build of `backlight.c` (strict C17, `-Wall -Wextra -Werror -Wshadow -Wconversion`) against `tests/bl_fixture.c`, which replaces `bl_sysctl.c` with a model of the keyboard controller's two light registers: it conditions a level as the vendor firmware's `backlight.ino` does (the screen down to a multiple of 16 within 16-240, the keys down to a multiple of 32, below 32 off), records each request, reports the real user id the case names, and fails every request, or every set alone, with `EOPNOTSUPP`, `EPERM` or `EIO` on demand. `tests/check.py` runs 40 cases (39 on a host without `/dev/full`), each in a fresh directory where the boot-level file has a relative name, and compares exit status, standard output and error, the requests, the kept levels and the boot-level file: both lights listed, a screen or key level set and the kept level printed, a light read, levels refused before any request (241, 2400, a 20-digit number, a sign, hex, a trailing byte, a leading space, an empty argument, an unknown or upper-case light name, an extra argument, `-s` after the level), `-s` refused for a user other than root and for the keys, the kept level saved by root and a shorter level replacing a longer file whole, a boot-level path that cannot be opened or written (`/dev/full`), and each refusal's message. Fourteen mutants of `backlight.c` (the level bound one higher, an empty or trailing-byte level accepted, `-s` for any user or for the keys, an extra argument accepted, `kbd` read as `lcd`, the requested level printed or saved in place of the kept one, the boot file not truncated, a failed write ignored, an absent controller reported as a silent one, a failed set ignored, only the screen listed) must fail it; the mutant of the failed write is skipped with the case on a host without `/dev/full`. On a host the fixture's model replaces the sysctl calls of `bl_sysctl.c`; `check-renode-picocalc` runs the target program |
| `check-lexeme-host`: usr.bin/lexeme `test` | the host build of lexeme, the word processor (`lexeme.c`, `lexeme_buf.c`, `lexeme_doc.c`, `lexeme_find.c`, `lexeme_menus.c`, `lexeme_modes.c`, `lexeme_pick.c`, `lexeme_term.c`; strict C17, `-Wall -Wextra -Werror -Wshadow`, termios in place of sgtty) runs on a 53 by 32 pseudo-terminal, the PicoCalc console's size, and `tests/lexeme_test.py` reads its output through an ECMA-48 screen model (cursor addressing, erase, SGR, the DEC line-drawing switch, and SGR bold, underline, reverse and color per cell). Twenty-five cases each pair a result that must hold with one that must be refused: a Word save beside a planted link at the old temporary name and the first exclusive name, which must leave the link target whole; a Word file with 70 distinct character formats, whose load must be refused with the document in the editor kept, beside one with 40 that loads; a 250-match Replace that one Undo restores whole and one Redo repeats; `tests/buf_test.c`, built with `BUF_TEST` against the program's own `lexeme_buf.c`, runs every delete, replace, character and paragraph format change and paste of a three-paragraph document of one- to four-byte pieces and checks that each undoes to the same text, properties and undo count, that each succeeds from a table left with `BUF_RESERVE` free slots and nothing to compact (and the smallest such count is the one used: one fewer fails), and that an allocation failure injected at each allocation point in turn, in the small document and in tables one to four slots short of full, leaves text, properties and undo records unchanged while the edit succeeds past the last point; it also requires a character format change that finds the table one record short to be refused with the document and the table unchanged, a full history to drop a three-record replace whole, and a character change, a paragraph change and a delete over 384 runs, twice the history, each to be restored whole by one Undo; a Word 5.1 document built by the test from SPEC.md loading with its bold run and centered paragraph, saved back as Word and parsed (CR LF marks, one bold run ending at the right offset, the last paragraph run one past the text, centered), a Text-only save of a formatted document that asks, leaves the file unwritten on N and writes the plain bytes on Y, and a foreign character set and a file shorter than its page count both refused, and a deleted paragraph mark that joins the text into the following centered paragraph; bold applied to a selection by the Alt speed key (Ctrl-A B) and no further, an underlined typing format, undo and redo of the format, Format Paragraph centering, a bad measurement refused, a 1-inch left indent wrapping with no word lost, and Format Character italic on a selection and no further; the COMMAND menu wrapped to three lines, a Transfer Save whose bytes are read back and whose temporary file is removed, a save into a missing directory reported with nothing created, a directory load refused with the document kept; a 60-word paragraph wrapped at spaces with no word lost or split, then cut at the edge with wrap off; search with the `?` wildcard, a missing text reported, case Yes refusing a different case, Replace with Y, N and A giving two replacements; typing, undo by Ctrl-Z F1 (the Shift prefix) and redo, a cut shown in the `{}` scrap field and a Shift+Del that leaves it; the vi mode (insert, open line, `yy p`, `:q` refused on a modified document, `gg dd x :wq`, visual `vlld`, `u` and Ctrl-R); the nano mode's hints, two accumulating Ctrl-K cuts, Ctrl-U, Ctrl-O and a Ctrl-X that asks on a modified buffer; the file picker's order (parent, directories, files), Esc back to the form and a letter jump that loads; a 360,000-byte Transfer Merge that spills the add stream to its temporary file, edits at both ends and in page 50, one undo, a byte-exact save, and a save renamed over the loaded file; a second merge after a save has read the spill file, which must append at its end; a save beside a planted link at the old temporary name and at the first exclusive name, which must leave the link target whole; a run of replacements whose add stream cannot spill, which must end with the failure message shown and the document as it was before the Replace; an A answer that must not switch the next Replace to no asking; a 65-character search that must not match on its first 64; a CSI parameter that wraps to the Delete code modulo 2^32, which the decoder must reject; SIGTERM and SIGHUP, after which the terminal must be out of the alternate screen and canonical again; typing over a selection in nano mode, and a replacement that cannot be stored in Word mode, which must leave the selected text; an edit undone back to the saved bytes, which reads clean, and an edit after an undo, which reads modified; vi counts (`2dd`, `d2d` and `2d2d` removing eight lines, `3J`, `2p`); colors and the line-drawing end mark, none with `-c`, and a refused `-l` option. `tests/mutants.py` builds forty-three wrong copies (a Word save on a fixed temporary name, a refused format that keeps its new table records, a full history that drops one record instead of the oldest command, a Replace written as one record per replacement, a load without its table prescan, a paste and a format change without their reservations, a slot reservation one short, a delete that skips its reservation, a Word save with bare LF marks, a join that keeps the first paragraph's format, a record pointer four bytes off, no phantom paragraph end, the character set unchecked, bold not drawn, centering not halved, an indent that does not narrow the row, an undone format that keeps the new properties, a typing format ignored, wrap without the last space, an undo that drops deleted text, a spill read one byte off, a save without the rename, the case flag ignored, N replacing, `dd` keeping the newline, nano cuts that do not accumulate, a piece split one byte off, directories listed last, colors with color off, Shift+Del filling the scrap, a spill append at the read position, a save temporary opened without O_EXCL, an A answer that persists, a pattern table cut at 64 atoms, a CSI parameter that wraps, a signal handler that leaves the terminal raw, a nano selection kept on typing, a selection deleted before the insert, a dirty state that follows the undo depth, and a vi operator, join and paste that drop their counts), and each must fail the case it names. The gate establishes the host build; the sgtty raw mode, the 60 ms lone-ESC wait over a real console, `<sys/dir.h>` directory reading and the PicoCalc keyboard run on no host, and the target build establishes only that they compile and link. |
| `check-i86-host`: usr.bin/i86 `test` | the host build of the PC emulator (`main.c`, `pc.c`, `gfx.c`, `cpu.c`, `mem.c`; strict C17, `-Wall -Wextra -Werror -Wshadow`) boots the guest program of `tests/guest.asm` from a 360 KB image made from `tests/guest.hexdump` on the 8086, the 80186 and the 80286, each with 8, 64 and 640 resident one-kilobyte pages and once with 256 KB of guest memory, with the clock replaced by an instruction count. The guest prints one line per result: the processor it detects by PUSH SP and by a shift count of 32, a pattern in every kilobyte above 64 KB written after a zero pass (so a small frame count forces writes, reads, clean drops and elided zero pages, which `tests/check.py` requires in the page statistics, and no page traffic at all with 640 frames), the IDIV quotient of -128 (interrupt 0 on the 8086, 80h on the others), a word at offset FFFFh wrapping inside its segment, a sector written, read back and refused past the end, the tick count moving under HLT, inside a loop and across keyboard-service calls made with interrupts off, a masked timer line delivering nothing until it is unmasked, two ticks reaching a handler at vector 60h after the controller is initialized with that base and automatic end of interrupt, fifteen keys put into the firmware's buffer through interrupt 16h function 5 with the sixteenth refused, a handler on interrupt 1Ch entered with interrupts off, display cells written directly and through interrupt 10h, a request for mode 7 answered by mode 3, three keys with their key codes and the count of timer ticks across the wait for them, and the eight scan bytes a handler on vector 9 reads at port 60h for those keys, after which no shift flag and no in-service bit stays set. The same run with the display drawn is replayed on a model terminal (cursor addressing, scroll region, line feed) whose screen must equal the display `-d` prints, in at most 3,500 bytes of output. The sector the guest writes at cylinder 1 must land at the image offset the geometry implies, for the floppy and for a 2 MB hard disk image whose partition entry names 4 heads of 40 sectors, and a head byte of FFh must fall back to 16 heads of 63. Images of 720 KB, 1.2 MB, 1.44 MB and 2.88 MB must each report their own cylinders, sectors, drive type and parameter-table sector count. On the 80186 and the 80286 the undefined members of the FE and FF groups must raise interrupt 6 with the frame of the instruction. A read-only image must refuse the write; an existing page-file path must be refused with status 3 and left intact; an invalid opcode with no guest handler on the 80286 must end the session with status 4 and the instruction's address; a guest that halts with interrupts off must end a scripted session and must cost an interactive one under 0.4 seconds of processor time in one second of waiting; SIGTERM must end a waiting emulator with status 143 and no page file; the page file must stay unnamed while a session uses it, so that a file another program puts at its path stays, and without `-s` the name it is created under must carry the process number (read from the open file's link under `/proc`; `NOT RUN` where that directory is absent). With its input at the end of a file the session must end where the guest waits for the keyboard and not before, and a guest halted with interrupts off must end it too. On a pseudo-terminal the emulator must take typed keys in raw mode, open its menu on Control-], list the images beside the current one, keep the disk when a named image does not exist, replace it when one does (the guest reads the boot sector's label again on each r and must print DISK-A, DISK-A, then DISK-B), leave on q with the guest's screen drawn again, and restore the terminal mode; a termination signal while the menu waits must end the session with status 143 and the terminal restored, an image under a directory name the menu cannot hold must offer no other directory's images, and a file name carrying an escape sequence must be listed with a question mark in its place; and the tick count across the guest's wait for the keys must exceed sixteen, which a wait with interrupts held off cannot reach. A quiet session on a pseudo-terminal must leave on Control-] with no Enter behind it, a program's own interrupt 6 on the 80286 model must return from the firmware where a failing instruction ends the session, a session whose page file lies under a directory path of 140 characters must page and leave that directory empty, and a session whose output reader closes must end with status 141 and no page file. A session whose page file is cut to nothing while it is stopped, and which is continued with a termination signal pending, must end with status 3 and the terminal's mode and margins restored: the read that fails is the one the exit's last frame makes (not run without `/proc`). `tests/sstrun` then executes the 4,485 vectors of `tests/sst8088-sample.txt.gz` on the 8086 model and the 3,047 of `tests/sst80286-sample.txt.gz` on the 80286 model (hardware-captured states from the SingleStepTests suites, `tests/README.md`) and compares registers, defined flags and memory, the 8088 set a second time with 16 resident pages. The register forms of LEA, LES and LDS must leave the machine state unchanged on the 8086 and 80186 models and raise interrupt 6 on the 80286, an instruction that faults with the trace flag set must enter its handler with one frame, a repeated string instruction must give up its step after 256 iterations with the instruction pointer on its prefix and finish in later steps, and a runner whose replies lack their memory fields must fail the comparison. `tests/pittest.c` drives the 8254 of `pc.c` through its ports and `pc_poll()` on a host clock it moves, a pause of that clock standing for a host that slept past counter 0's deadlines: the counts read, the interrupts taken and the steps to the next poll must be exact in every case, and each mutant of `PIT_MUTANTS` in `tests/check.py` must build, finish and fail first at the case it names. The guest of `tests/mouse.asm` then drives COM1 on a pseudo-terminal as a serial mouse driver does: the data area must name COM1 at 3F8h and count one serial port, the scratch register must keep its byte, loopback must read RTS and OUT2 back as CTS and DCD, return a byte sent and, with RTS set, let nothing from the mouse in for two ticks, the mouse's `M` must be absent at once after RTS rises and present two ticks later, interrupt line 4 must stay quiet until OUT2 is set by a word written to ports 3FBh and 3FCh and then deliver one interrupt with identification 04h, and a word read must return modem control and line status together. Typed keys must then give these reports: an arrow is a cursor key until Control-\\ turns mouse keys on, then each arrow moves 8 mickeys in its direction, a second arrow typed after the guest's line moves 8 again, Home still types, `[` and `]` click the left and right button, `{` holds the left button through a movement and releases it, four arrows in one write move 8, 16, 32 and 64, fifteen arrows and `[` in one write fill the sixteen reports the mouse holds and the click's dropped release must still arrive, at most six bytes arrive in one timer tick, and with mouse keys off again `[` types; the lines are matched in order in the output before the menu, since the screen drawn again after it repeats them. The guest of `tests/ems.asm` then calls interrupt 67h with 256 KB of expanded memory and writes its lines to its own disk, read back from the image: status, page frame E000h, free and total pages, version 4.0 and eighteen mappable pages; an allocation of three pages and the refusals 87h, 88h and 89h; three pages filled through physical page 0 and read back with sums the test computes from the fill rule; one page at physical pages 0 and 3, read through page 3 before and after another page is filled through physical page 2; a disk sector read straight into the frame; save and restore (and 8Dh), mapping two pages by segment, a move and an exchange across a page boundary read back through a direct mapping, the alternate map set (a switch stores the map in the area left, 5B00h in the current one), handle 0 keeping no pages, the errors 83h, 8Ah, 8Bh, 84h and 86h, a handle list whose buffer crosses the top of the megabyte and continues at 0:0, a move to a conventional address where the source page shows (94h) and to the same address showing another page, 9Eh for DMA register sets, the access key of 5Dh (A4h for a wrong key, 5900h and 5Bh refused while the functions are off, 5D02h taking the key back and refusing when none is out), partial maps of 4Fh with more entries than physical pages (A3h) and with a bad second entry, which must leave the first unapplied, an unmapped page reading FFh, and the pages free again. The lines must be the same with eight resident pages, which send the expanded pages through the page file, and with 64, each run exiting 0 with its page file gone; without `-e` the service must be absent. One hundred thirty-six mutants of the six sources and `mem.h` must each fail. The emulator is then built a second time with `tests/panel.c`, a model of `/dev/lcdgfx`, in place of the device, and `tests/panel.py` runs the ten stages of `tests/panel.asm` with `-g`: 80 and 40 columns with every character, attribute and the cursor, the first cells holding the rows the guest reads from the firmware font at F000:FA6E; mode 4 with both fields filled, pixels written, exclusive-ored and read back, characters by teletype and by function 09h clipped at the row's end, and both palettes; mode 6 with a character in the last cell that scrolls the screen; windows scrolled up and down and the color register; a second entry to mode 4 that must clear what the first left, with a disk sector read straight into display memory; mode 4 set through port 3D8h alone; a graphics mode left for text after a key. The frame the model holds at the close must equal, in all 102,400 pixels, the frame `panel.py` computes from the stage's description, the adapter's memory layout and colors and the tables `font/mkfont.py` generates (it stays independent of `gfx.c`, and `font.h` must be what the generator writes). The model starts with a frame and a palette no stage produces, counts as an error every command the device would reject, an unknown command, a window left short, a write without a window or beyond one and a pixel byte above 15, takes 256 bytes a write, and must report success and two bytes a pixel. Two stages draw, wait and change two bytes or one cell with the cursor moved: against the same session ended at the wait, the change must cost exactly the 27 scan lines of the two pages written, or three cells. With the device absent the terminal must be the display and say so; with eleven frames a graphics mode must be refused and with twelve work; on a pseudo-terminal Control-] must close the device with the stage's frame, put the menu on the terminal and reopen to the same frame, Control-\\ must put the mark of mouse keys, a white arrow, at line 26 and column 308 of the frame, the menu's return must draw it again and a second Control-\\ must remove it; and a device that cannot be reopened must leave the terminal as the display: with the guest waiting for a key in mode 4 at Control-], the one close must hold that mode's frame, and after the key the firmware must report mode 1 and the guest's text must reach the terminal. The expanded memory guest must also give its lines unchanged on the panel display with 32 resident pages, enough to hold all of one expanded page and the guest, while graphics mode 4 borrows eight of them. Forty-seven mutants of `gfx.c`, `mem.c` and `pc.c` must each fail the panel test. When nasm is installed `guest.hexdump`, `mouse.hexdump`, `ems.hexdump`, `panel.hexdump` and `dos/ems.hexdump` (EMS.SYS) must equal the assembly of `guest.asm`, `mouse.asm`, `ems.asm`, `panel.asm` and `dos/ems.asm`; without it those comparisons print `NOT RUN`. The gate establishes the interpreter and machine on a host with the 8088 and the 80286 as oracles, and the panel display against a model of the device; the 80186 differences are checked only where the guest program exercises them, no DOS system boots in it (`I86.md` records those by hand), and the target a.out, its sgtty terminal code and the kernel's pixel driver run on no host (`check-picocalc-host` tests that driver). |
| `check-fstat-host`: usr.bin/fstat `check` | the name choice `proc_comm()` of `usr.bin/fstat/fstat.c`, copied out of the production source by `tests/proc_comm_gate.py` and compiled under strict C17 (`-Wall -Wextra -Werror`) against `tests/proc_comm_test.c`, whose `struct kinfo_proc` mirrors the field types and the `KP_VALID_COMM` and `KI_COMMSZ` values of `sys/sys/sysctl.h` (the gate reads that header and fails when a mirrored line changes). The test requires `swapper` for pid 0 with an empty name under `KP_VALID_COMM`, `-` for a record without that bit, and the name of a named process. A copy with the pid-0 branch removed must fail the test, and the gate fails when that mutant passes. The gate establishes the extracted function on a host; the `KERN_FILE` loop of `show_files` and the listing on the board run on no host. |
| `check-qemu`: tests/dcbc `check-qemu` | dc, the same sources as `check-dcbc`, compiled for ARMv6-M against newlib with `lib/libbn`, the tree's `lib/libc/stdlib/getopt.c` (newlib's `getopt` lacks `optreset`, and dc parses its arguments with the target's) and `tests/dcbc/qemu_shim.c` (an `err(3)` family newlib lacks), and run under qemu-arm user mode over 403 dc cases: the 231 explicit ones, 52 golden programs and the first 120 random programs. Cases whose expected text comes from glibc (the bad-option message, a directory argument, a lone `-`) are skipped there. bc is not run: newlib in user mode lacks `fork`. `REQUIRE_QEMU=1` fails the tier when qemu-arm is absent. The run executes the instruction sequence of dc and libbn on Thumb-1; it does not run the GizmoBSD a.out, its libc or its syscalls. |
| `check-qemu`: usr.bin/calc `check-qemu` | the line interface of `calc.c` and the `lib/libcalc` sources compiled for ARMv6-M against newlib (`-DCALC_NO_TTY`) and run under qemu-arm user mode on the same table; with `REQUIRE_QEMU=1` a missing emulator fails, otherwise the target prints `SKIP`. It executes Thumb-1 code with libgcc soft-float, not the GizmoBSD a.out, the boot ROM float routines or the tree libm. |
| `check-qemu`: tests/libc_contracts `check-qemu` | the tree's `lib/libc/stdlib/strtol.c` and `strtoul.c` against `strtox_test.c`, `lib/libc/gen/random.c` against `random_contract_test.c`, and the tree's `doprnt.c`, `doprnt_llong.c`, `flsbuf.c`, `snprintf.c` and `vsnprintf.c` against `printf_contract_test.c`, and the tree's `doscan.c`, `doscan_llong.c` and the scanner's other members against `scanf_llong_test.c`, each compiled for Cortex-M0+ with the target's unsigned `char` (the host variants force `-fsigned-char`) and run as a Thumb-1 program under qemu-arm on `QEMU_ARM_CPU` (`cortex-m0`). The tests are the host tests unchanged; the printf and scanf tests link the tree's stdio over `qemu_stdio_shim.c` in place of newlib's, and the scanf test's oracle is the tree's `strtoll.c` and `strtoull.c`, because newlib's reach newlib's stdio through `_impure_ptr`; `check-c17-headers` holds that pair to glibc and newlib, and `REQUIRE_QEMU=1` makes a missing emulator an error. A strtol overflow mutant, a random() increment mutant and a printf sign mutant are each rejected, and the scanf test fails on Thumb-1 with the scanner from before `doscan_llong.c` and with a member whose limb carry is dropped. It executes the tree's integer conversion, 32-bit generator and format code on ARMv6-M instructions through the Linux syscall seam, not the GizmoBSD a.out or its libc archive. The same target then runs `printf_g_contract_test.c` with the tree formatter built for ARMv6-M (`-mcpu=cortex-m0plus -mfloat-abi=soft -Os`) and linked against newlib, whose `snprintf` is the oracle, run under qemu-arm user mode on the same ARMv6-M CPU model on every eighth value of each `check-libc-printf-g` corpus (31,899 comparisons; the run skips a `%g` exact tie, where newlib keeps the trailing zero C17 removes, and the fixed vectors pin ties; the full corpus, 253,542 comparisons, passed once at divisor 1), then `huge_val_contract_test.c` in full (183 checks) with the tree libm, `ldexp`, `frexp`, `atof`, `strtod`, `isinf` and `isnan` built the same way; with `REQUIRE_QEMU=1` a missing emulator fails, otherwise the target prints `SKIP`. It executes Thumb-1 code with libgcc soft-float and newlib's `modf`, not the GizmoBSD a.out, the boot ROM float routines or the tree libm. |
| `check-qemu`: tests/c17_headers `check-qemu` | `strtoll_test.c`, `aligned_alloc_test.c`, `inttypes_test.c`, `ctype_test.c` and `wide_test.c`, the `check-c17-headers` tests unchanged, with the tree's `strtoull.c`, `strtoll.c`, `atoll.c`, `imaxdiv.c`, `imaxabs.c`, `strtoimax.c`, `strtoumax.c`, the five multibyte members, `wcstoimax.c`, `wcstoumax.c`, `aligned_alloc.c`, `malloc.c` and the six ctype members compiled for Cortex-M0+ and run as Thumb-1 programs under qemu-arm on `QEMU_ARM_CPU`, linked against newlib, whose `strtoll` and `strtoull` are the conversion oracle; libgcc's 64-bit division is the `imaxdiv` oracle, and the tree's narrow conversions are the wide ones' oracle, as on the host. The arena word is four bytes there, so an 8-byte alignment takes the carving path the host run reaches only from 16 bytes up. `REQUIRE_QEMU=1` makes a missing emulator an error. It executes the conversion and allocator code on ARMv6-M instructions through the Linux syscall seam, not the GizmoBSD a.out, its libc archive or its `sbrk` |
| `check-qemu`: tests/qemu_cpu_model `check` | a Thumb-1 control, a Thumb-2 `movw` and an unaligned word load run on `QEMU_ARM_CPU` and on qemu-arm's permissive `max` model: the model the tier uses exits 132 (SIGILL) on the first and 135 (SIGBUS) on the second while `max` accepts both, so a fault belongs to the CPU model. It establishes the emulator's ARMv6-M instruction and alignment contract for qemu-user, not RP2040 bus, MPU or peripheral behavior. |
| `check-qemu`: tests/time64_wrappers `check` | the system call wrappers of the 64-bit view of time (`sys/_time_t.h`, `lib/libc/gen/time64_*.c`), compiled for Thumb-1 and run under qemu-arm against stand-in 32-bit entry points (`narrow_calls.c`): `stat`, `lstat` and `fstat` widen each file time zero-extended, so a count of 0x90000000 reads as 2,415,919,104, and copy every other field; `gettimeofday` widens the clock the same way; `settimeofday` narrows a count only from 0..4294967295, and `utimes` and `futimes` from 0..4294967294, since the kernel reads 4294967295 there as a time to leave alone; `adjtime`, `select`, `pselect`, `getitimer`, `setitimer`, `getrusage` and `wait4` carry intervals with their sign and narrow only from the range of a long; a null pointer reaches the entry point as null, a refused value fails with `EINVAL` before the entry point is called, and `wait4` leaves the caller's usage alone for a stopped child, whose usage the kernel does not write. 98 checks. `check.sh` reads each member with `nm` (one `__NAME64` symbol each) and rejects thirteen mutants (among them an accepted file-time sentinel): a sign-extended clock or file time, widened ranges, a zero-extended interval, dropped usage counters, a negative `pselect` timeout, a structure overwritten after a failed, childless or stopped-child call, and a null structure replaced by a buffer. The stand-ins and the 32-bit members are compiled with `_TIME_BITS=32`, as `lib/libc/Makefile` compiles libc. No kernel runs, so the gate establishes the conversions and nothing about the system calls behind them; the shipped programs, which take the view by default, are covered by `check-time-binding` for their bindings and by `check-renode` for a clock past 2038. |
| `check-qemu`: tests/time64_calendar `check` | the members of the 64-bit view that are a second build of a 32-bit source: `ctime.c`, `mktime.c`, `difftime.c`, `time.c` and `wait3.c` from `lib/libc/gen` and `utime.c` and `ftime.c` from `lib/libc/compat`, each compiled with `_TIME_BITS=64` for Thumb-1 and run under qemu-arm on `QEMU_ARM_CPU`. `calendar64_test.c` is the `check-libc-calendar64` test unchanged (3,545 instants against CPython's `datetime`); `calls64_test.c` adds `time` and `ftime` reading a clock with bit 31 set through `__gettimeofday64`, `utime` passing two counts to `__utimes64` and failing with `EINVAL` outside 0..4294967294 before the entry point, and `wait3` returning the child's usage in the wide layout through `__wait464`, against the stand-in entry points of `tests/time64_wrappers/narrow_calls.c`, and a null `utime` pair reaching `utimes` as null; 28,482 checks. `check.sh` reads every member with `nm`: each 64-bit member defines exactly its `__NAME64` symbols (`ctime64.o` also `__discobsd_offtime64`), avoids importing each of `__aeabi_lmul`, `__aeabi_ldivmod`, `__aeabi_uldivmod`, `__aeabi_lasr` or the `di3` routines and no symbol of the 32-bit interface, and each 32-bit build references no `__NAME64` symbol; a 32-bit `ctime.o` and an object with a 64-bit product are rejected as calibration. Nine mutants are rejected: the day divisor 675 and the seven low bits of the day split, the era factor 773, the era bias dropped, the 400-year leap rule, the floor correction of a negative remainder in `mktime.c`, each range bound moved by one second, and `difftime` converting each end first. No kernel runs; the gate establishes the Thumb-1 instruction sequences and the symbol bindings of the members, not the a.out archive or a shipped program. |
| `check-qemu`: tests/qemu_aout `check` | the tree's own OMAGIC a.out, linked from `lib/crt0.o`, `lib/libc.a` and `lib/elf32-arm.ld` and converted by `elf2aout`, loaded by `aoutrun` into the 192 KB window at 0x20000000 and run under qemu-arm on `QEMU_ARM_CPU` with `-B` giving the guest address 0 for the boot ROM float tables. The loader rewrites each `svc` site to an undefined instruction and answers the GizmoBSD call from the Linux kernel underneath, so `probe` compares its argument, stdio, heap, float and `lseek`/`fseek` output with `probe.expected`; the errno, `brk()` and oversized-environment probes each fix their own exit status and output. Integer division runs the libc `aeabi_div.S` helpers unchanged against the loader's SIO divider model, a SIGSEGV handler on the unmapped page at 0xd0000000 that serves the unsigned dividend, divisor, quotient and remainder registers; `div.expected` holds independent C99 results for signed and unsigned operands, `INT_MIN` by -1 and a zero divisor. A divider remainder mutant, a quotient mutant and a mutant that drops the word scaling of the register offset each fail the diff, and the loader without the handler dies on the first division with SIGSEGV. `REQUIRE_QEMU=1` makes a missing qemu-arm an error. It executes the shipped libc, crt0 and linker layout as Thumb-1 under the Linux syscall interface; the kernel, the MPU, the divider's eight-cycle timing (owned by `tests/rp2040/divider_helpers`) and the boot ROM's own float arithmetic (libgcc's soft-float answers instead) stay unexecuted. |
| bin/sh/tests `test` | the line editor through a pipe; the exact `pwname.c` passwd lookup behind the prompt's `\u` under `-Wall -Wextra -Werror`: first, later and post-cross-buffer records, a name truncated to its buffer, and `"?"` with no partial name left behind for an absent uid, an unterminated last record or a missing file; empty, overflowing and non-digit uid fields never match. Mutants that drop the uid-digit requirement or the miss-path store each fail it |
| bin/tar/tests/tartest.sh | the exact tar source built as strict C17 under address and undefined-behavior sanitizers with the target's 256-byte path limit, plus a native-`MAXPATHLEN` host build for the 256-byte ustar directory versus 257-byte metadata-stack boundary and a known-bad mutation calibrated to reproduce its sanitizer failure: ustar and v7 interoperability, plus LZW interoperability when the host provides `compress`, including filter drainage after 256 KiB of trailing decompressed output; byte-for-byte reproducible output; full-width names and link fields; valid UTF-8 filename create/list/extract and opaque non-control byte-name round trips where the filesystem permits them (a filesystem returning `EILSEQ` for invalid UTF-8 names reports the limitation explicitly); rejection of raw or UTF-8-encoded controls; rejection of absolute, dot-dot, dot and repeated-empty paths, pre-existing parent and final symlinks, an archive-created symlink followed by a descendant, dot-dot after a named symbolic-link target component, unsafe or pre-existing hard-link sources, existing regular outputs, unsupported types, nonregular data, malformed octal fields, truncated data and empty archives; special mode-bit stripping, noncontiguous restrictive-directory revisits, implicit-parent finalization and owner traversal under `umask 0777`; same-type and regular/symbolic-link last-entry-wins behavior plus regular-to-directory replacement; write-and-search-only extraction roots, nested traversal and explicit directory members plus named creation from a search-only root when the executing UID is non-privileged, with an explicit skip under privileged execution; refusal of absolute, missing, symlink-parent and failed-`-C` archive-creation inputs, with unsafe source rejection retaining a complete archive and status 1, trailing-slash normalization, harmless `.` component normalization before path-bound enforcement including bare and `./`-prefixed 255-byte ustar paths, explicit `-h` source-link traversal and current-directory copies; a confined relative symbolic-link target; 64 distinct multi-linked create identities with one data copy, restored link identity and complete `-l` reporting. The pre-change binary fails the same gate by accepting the dot-dot escape. `tar.c` asserts that a create-list node stays narrower than the header name field. Extraction retains device/inode provenance and directory metadata until completion; target `malloc` consumes 16 bytes per regular-file or symbolic-link record and 24 bytes per directory record. |
| `check-cp-host` | Host build of the shipped cp source with read, write and close calls interposed. Checks byte-for-byte copying across short writes and interrupted I/O, and error status for a zero-byte write, full destination or failed destination close. |
| `check-tar-host`: bin/tar/tests/timestamp_identity_test.sh | The exact tar source compiles under strict C17 warnings with timestamp calls interposed. Immediately before timestamp publication, the fixture renames an extracted regular file or verified directory and creates a same-kind replacement at the original pathname. The moved descriptor-owned object must receive the archive timestamp while the replacement retains its timestamp and file contents. A warning-clean source mutation restores pathname `utimes(2)` and must fail because the moved object did not receive the timestamp. The gate establishes the two scheduled replacement cases; remaining create, link, removal, parent-relocation, persistence, and board behavior retain separate contracts. |
| `check-tar-host`: `tar.hardlink-identity.native` | The exact tar source and host shim compile under strict C17 warnings, address and undefined-behavior sanitizers. After tar opens and validates an extraction-owned regular hard-link source, the fixture renames that source and installs either a foreign regular file or symbolic link at the source pathname. The rooted operation must exit through tar's status-2 `create hard link` diagnostic, preserve the moved descriptor-owned inode and foreign replacement, and leave the target name absent. A pathname-link mutation must instead publish the substituted regular inode and reach its explicit trace. A separate abort immediately after substitution must fail the status-and-diagnostic contract, so a crash cannot satisfy the filesystem oracle. The execution inventory makes the variant mandatory under `check-ilp32-execution-recipes`; `check-host` reaches the same root target through `HOST_PROGRAM_GATES`. The host shim establishes the scheduled comparison rather than production atomicity, which belongs to `kernel.linkat-beneath.ilp32`. Regular-file creation and replacement, symlink publication, conditional removal, directory metadata reacquisition, runtime resources, persistence, and board behavior remain separate contracts. |
| `check-tar-host`: `tar.stored-time.native` | The exact tar source compiles as strict C17 (`-Wall -Wextra -Werror -Wconversion -Wsign-conversion`) for three views of time and one suite runs against each: native (64-bit `time_t` and `long`), `i386-time32` (four-byte signed `time_t` and `long`, the target default, with `tests/stored_times/stat_shim.c` returning a time after January 2038 as the negative number the kernel returns) and `i386-time64` (four-byte `long`, 64-bit `time_t`, the target with `-D_TIME_BITS=64`). A host compiler that cannot build and run a 32-bit view prints a SKIP line for it. The cases read a crafted ustar archive with members dated 2415919104, 4294967294, 4294967295 and a directory dated 3000000000 (listing, `tv` dates in UTC where `time_t` holds them, extraction times and the directory time restored on completion), refuse a header time of 4294967296, create an archive from files dated 2415919104 and 4294967294 and a directory dated 3000000000 and read the stored counts back from the raw headers, refuse a file time of 5000000000 where `time_t` can hold one, and run `u` against an archived entry (a newer file appends, an older one does not, 4294967294 appends). A member dated 4294967295, which the 32-bit kernel reads as "leave this time alone" and the 64-bit libc wrapper refuses, is reported by name and fails the operation (status 1) in every view without a call to `futimes()`; the file keeps the extraction time. Seven source mutants each fail a case: a signed `st_mtime < 0` create test, the `LONG_MAX` header bound, an unbounded header time, an unchecked file-time range, a signed `u` comparison, a directory time never restored and the 4294967295 report removed. Against the tar.c of the parent revision the suite fails 34 of 50 checks (6 native, 14 `i386-time32`, 14 `i386-time64`). Host execution only; the target binary has not run a time past 2038, and the `tv` listing of a four-byte `time_t` build still shows a date before 1970 for a count with bit 31 set, because `ctime()` takes that `time_t` |
| `check-cc-driver` | `distrib/rp2040/cc`, the board's compile driver, run under the host's sh with one stub in place of the compiler, assembler and linker and a PATH that holds a logging `rm` alone. Eighteen cases (`-o`, `-S`, `-S -o`, `-c` over a C and an assembly source, objects only, two sources with `-l`, a compiler failure, no input, `-o` with two inputs under `-c`, an unknown option, an unknown suffix, `-o` without its argument, and six names with a leading dot, two dots in a row or a pattern character beside a file the pattern would match, for which `basename` and `sed` join PATH) compare the exit status and the complete list of processes the driver started, and require every intermediate file removed. A driver that starts `expr`, `basename` or `sed` fails with the command not found; a mutant that restores the `basename` and `sed` pipeline must fail. Host shell only: the board's own sh is exercised by the Renode clock stage and by board runs. |
| `check-archive-stored-times` | `usr.bin/ar`, `usr.bin/ranlib` and `usr.bin/ld` built from their target sources, and the `doname()` of `usr.bin/make` linked unchanged into `tests/stored_times/make_order.c` (the rest of make uses the directory stream of the target libc and lacks a host build), for the same three views of time as `tar.stored-time.native`; the two a.out objects the ranlib and ld cases use are written from their bytes, so a C compiler and `$PYTHON` are the only dependencies. The cases read a crafted archive with member dates 2415919104, 4294967294 and 4294967295 (`ar t`, `ar p`, `ar tv` in UTC where `time_t` holds the date, `ar xo` extraction times), refuse a date of 4294967296 and a minus sign (also behind a tab, carriage return or vertical tab, which `strtoul` skips), report a member dated 4294967295 on `ar xo` without setting its time (it keeps the extraction time, exit status 0 as for a failed `utimes`), make `ld` refuse an archive whose table date is a minus sign behind any white space, 4294967296, 99999999999 or has trailing text, order a file against a member for `ar ru` and `ar xu`, check the date `ar r` writes, the `SOURCE_DATE_EPOCH` bound (4200000000 and 4294967290 cap a later file, 4294967296 leaves the date), the symbol table date `ranlib` writes with the clock at 3000000000, 4294967290, 4294967294 and 4294967295 (three seconds ahead, clamped at 4294967295; `time()` is replaced at link time), a bound by `SOURCE_DATE_EPOCH`, `ranlib -t`, the verdict of `ld` for archives whose file time is one to three seconds after the table date at table dates 1700000000, 2415919104, 4294967292 and 4294967294 and for a file and table date on opposite sides of 2147483648 (which separates an unsigned comparison from a signed one), and whether `make` rebuilds a target against a dependency on either side of January 2038 (targets dated 2000000000, 2415919104, 4294967290 and 4294967294, and a missing one). Fourteen source mutants each fail a case: a signed header read in `ar` and in `ld`, a minus-sign test that skips only spaces, the 4294967295 report removed from `ar xo`, an unchecked `ld` date, the 0x7fffffff `SOURCE_DATE_EPOCH` bound in `ar` and in `ranlib`, signed `ar xu` and `ar ru` comparisons, a signed date format, an unclamped table date, an `ld` test whose `ar_date + 2` wraps, a signed `ld` comparison and a signed `TIMETYPE` in make. Against the `usr.bin/ar`, `usr.bin/ranlib`, `usr.bin/ld` and `usr.bin/make` of the parent revision the suite fails in each of the three views (`ARCHIVE_TOOLS_ROOT` names the tree whose sources it builds). Each suite run, the baseline, a repeat of the unchanged build and every mutant, takes a fresh directory, so a run fails only on what its own build does. The clock cases place `time()` by renaming it to a shim function at compile time (the shim, built with the same definition, defines it under the symbol each view binds `time()` to), so no linker option is involved; the shim's `statx()` file-status half exists only for the `i386-time32` view and only on Linux (the 32-bit views build only there); every other view builds the portable half, which is the half a macOS host takes, so that path runs on Linux in the native and `i386-time64` views. A macOS run has not been made. Host execution only; no target binary of these programs has run a time past 2038 |
| `check-menu-host` | The host termios PTY exercises a configured pipeline, an oversized configuration line, the command prompt, signed file and directory operands containing spaces, terminal reentry and clean exit. Target sgtty behavior requires a separate run. |
| usr.bin/textbox/tests/run.sh | The host suite checks the pager command vector and bounded history through a recording executor, rev records and final fragments, explicit stop exhaustion in expand and unexpand with two mutations, and the sbase text tools against GNU coreutils and sharutils. Seven C17 mutations cover basename suffix equality, dirname parent scanning, comm column selection and false EOF, head byte counts, fold width and blank selection. The suite injects chunk refusals on both comm inputs, checks reuse, compares fold with a whole-record oracle and tests suffix exhaustion. Other cases cover buffered output failures, a bitwise cksum reference, utilbox wc single-byte counts and option order, a length mutation and a field-selection mutation, and getline_test over the tree's own getline.c: buffer ownership after a refused growth, the byte that did not fit pushed back, the bytes before a stream error terminated, and the capacity policy held at SSIZE_MAX + 1 at the host width and at -m32 |
| usr.bin/cpio/tests/cpiotest.sh | the exact cpio source built as strict C17 under the address and undefined-behavior sanitizers with the target's 256-byte path limit: odc archives round-tripped in both directions through host cpio; exact octal fields, one trailing name terminator and the mandatory trailer; the 255-byte maximum input name with newline and EOF delimiters; refusal of 256-byte and NUL-bearing input records; listing from an execute-only current directory; refusal of absolute, `..`, empty and dot path components, control-byte listings, symlinked extraction parents and targets, existing targets, directory data, unsupported types, and final or parent symlinks plus absolute or missing archive-creation inputs; setuid and setgid removal; owner traversal retained under `umask 0777` for a created directory before a later child. The pre-change source fails the same gate by accepting the absolute escape archive; review head `468b2c2327ce2a5a098e139744d7c22030fb728a` fails all four added boundary controls. |
| `check-cpio-host`: usr.bin/cpio/tests/cleanup_identity_test.sh | The exact cpio source compiles under strict C17 warnings, address and undefined-behavior sanitizers, and `_FORTIFY_SOURCE=3`. Post-system-header interposition covers rooted open, directory creation, conditional removal, publication, output write, and close. Truncated input and injected `ENOSPC` remove only the incomplete descriptor-owned stage; a replacement during failed cleanup survives while the write error remains primary. Scheduled ancestor relocation before directory creation, staged creation, and publication cannot move a mutation outside the retained extraction root. Scheduled foreign target and staged-file replacements prevent publication and retain their bytes. A replacement after directory creation retains its own mode, and a preexisting staging-name symbolic link survives while extraction advances to the next candidate. An injected close error preserves the completed target. Explicit traces reject a fortified-wrapper bypass before the filesystem oracle can report success. Seven warning-clean source mutations cover cleanup identity, direct final-name creation, process-current-directory traversal, pathname-based directory chmod, and premature failure on a staging symbolic link; each fails its named filesystem assertion. A separate interposition mutation reproduces false success while its missing trace is detected. `kernel.unlinkat-beneath.ilp32`, `kernel.publishat-beneath.ilp32`, and the rooted open/mkdir fixtures separately establish comparison and mutation under production UFS namespace serialization. The execution inventory records `cpio.archive.native` and `cpio.cleanup.native`; `check-ilp32-execution-recipes` requires their root target, while `check-host` reaches the same target through `HOST_PROGRAM_GATES`. The Linux firmware job owns `check-host`. The host schedules establish the named transitions rather than unscheduled host-filesystem atomicity, crash recovery, persistence, or board behavior. |
| `check-compress-host`: usr.bin/compress/tests/compresscheck.sh | The exact shipped 12-bit LZW encoder and decoder compile as strict C17 with warnings as errors and execute under address and undefined-behavior sanitizers. Codec controls cover strict decimal `-b` grammar, saturating oversized values, round trips, host gzip interoperability, malformed/truncated headers, the bounded CVE-2006-1168 cyclic-prefix reproducer, corruption status, and the calibrated dictionary/stack mutation. Standard-output controls preserve named symbolic-link and multiple-link input behavior without acquiring publication resources. A non-privileged control publishes from a mode-0300 parent and rejects replacement of search access with directory-read access. Named publishing controls retain the parent, input, optional target, and staged output; exercise paths longer than the former diagnostic buffer; preserve the input across write, explicit flush, output-close, input-close, ownership, mode, timestamp, publication, removal, cleanup, descriptor, allocation, and signal-mask failures; reject final symlinks and scheduled input, destination, stage, metadata, publication, cleanup, and removal replacements; and leave foreign entries unchanged. A combined write and cleanup failure retains the write diagnostic first and reports cleanup second. `SIGINT` immediately after stage creation removes the descriptor-identified stage, while an unmasked source mutation leaves it behind. Signal-mask block and restore failures terminate after cleanup. A DEBUG syntax build keeps the complete translation unit under the same strict-C17 warning profile. The shim schedules exact host filesystem events; production kernel atomicity belongs to `kernel.publishat-beneath.ilp32` and `kernel.publishat-beneath-namei.ilp32`. |

The tar creation gate also follows a symlinked parent with `-h` from a
search-only root and verifies that a later operand still resolves from the
captured creation root. The fixture runs under a non-privileged UID and joins
the explicit permission-dependent skip under privileged execution.
Tar fixtures also cover empty extraction-owned directory replacement by a
regular file, preservation of pre-existing and nonempty directories, opaque
non-control filename bytes, a truncated UTF-8 sequence containing a raw C1
byte, and update lookup with a space-bearing name and space-padded timestamp.
A native-host path-width build exercises recursive update names beyond the
temporary index buffer and reaches the archive-format length rejection under
the sanitizers. Update comparison first proves that the requested name fits
the terminated index line before forming its delimiter pointer.

`check-posix-sh` runs bin/sh/tests/posix-sh.sh, the conformance harness
against XCU chapter 2, which builds the shell as a 32-bit host binary;
a case the shell does not yet answer as POSIX does is declared `xfail`
and fails the moment the shell starts producing the POSIX answer. The gate
then relinks five one-object ILP32 mutants against those exact host objects.
The `command` mutant maps the builtin to a no-op and must lose operand
execution. The `getopts` mutant publishes an incremented `OPTIND` and must
produce the calibrated wrong transition. The execution-input mutants select
string mode for eval, replay eval's first argument, or parse a source pathname
instead of its opened descriptor. The positive run and five negative controls
establish the named host compatibility witnesses, not complete Issue 8 utility
conformance or target execution.

`check-posix-sh` then runs bin/sh/tests/board-break.sh through
`tools/test_execution.py` as inventory variant `shell.board-break.ilp32`,
whose receipt names the fixed shell it builds. The harness rebuilds the
shell with `sbrk` routed to bin/sh/tests/board_break.c, a fixed arena that
models the RP2040 break: a store past the break succeeds because the MPU
grants the whole process window, and growth zeroes the range it grants, as
`brk()` in sys/kern/kern_mman.c does. Three cases run: the issue 544 line
after 1 to 150 leading assignments, a 9000-byte expanded word, and an
interactive shell that exhausts the arena and must answer the next command
without `no stack space`. That shell reads its commands from a FIFO named
as its command file, which keeps the host's /etc/profile out of the run. Three mutants calibrate them, one per guard
(addblok()'s growth, `stakroom()` and setbrk()'s refusal path), and each
must fail its own case; the shell from before those guards fails all
three. The model establishes the break semantics it states; MPU behavior,
swap and the board's arena layout remain board evidence.

### Host tier wall time

Until 2026-12-30 the macOS firmware job ran the host tier as two parts under separate deadlines, and the Linux job ran `check-host` whole. `docs/research/macos-host-tier-profile.md` holds the per-gate profile behind that split. The first part finished every gate in 2,243 s and the second in 697 s (dispatch run 44877305151 of 2026-11-21, main 6ce4a86f5; the whole macOS job took 65 minutes). The nightly of the same day (run 44888989971, main 855835db6) was still in the last gate of the first part, the i86 gate alone, when the 300 s idle limit ended it at 2,935 s, so the first part's runs span 2,243 s (113 and 46 i86 mutants) to more than 2,935 s (143 and 47 mutants, the same count as the 2,594 s run of dispatch 44895879561); the i86 mutant stages now print a line per mutant so that no stage is quiet for 300 s. The i86 gate alone, with nothing else on the macOS runner, took 1,136 s once its pseudo-terminal waits drained the output (run 44869346677), against a wall span of about 380 s inside the Linux host tier. Earlier runs had stopped short of the measurement: the second part finished in 748 s under `make -k` (run 44842461207), and run 44852590032 was still running ulisp and lexeme at 1,693 s when i86 failed. The earlier 960 s limits rested on a predicted step median of about 640 s that the measurements did not support.

Hosted CI runs `check-host` as two jobs: `check-host-shared` in the `firmware/rp2040` job and `check-i86-host` in `firmware/i86-host`, whose mutants run one per processor. A local `check-host` runs both.

The host lists keep one order. An ordering that listed the four gates with the longest wall span of the Linux host tier first (`check-libc-host-contracts`, `check-ulisp-host`, `check-lexeme-host`, `check-i86-host`) was tried, since `bmake -j` starts prerequisites in listed order; the Linux dispatch run of main 95e5dfab4 gave them spans of about 1,020 s, 980 s, 540 s and 380 s, with `check-ulisp-host` started 771 s into the tier, and `docs/research/macos-host-tier-profile.md` records `check-libc-host-contracts` at 254 CPU seconds, its wall span being longer because it waits on its own sub-makes. The prediction recorded with it, a Linux host tier of about 1,300 s or less, did not hold: a dispatch run on main with the ordering also reached the 1,620 s limit, with 19 of 168 gates not started, because the four long gates filled all four job slots for the first 630 s and the tier is bound by total CPU work. The ordering was removed because no run showed a benefit. Measured wall times of the Linux host tier on a four-CPU runner: 899 to 1,098 s in early November; 1,104 s (nightly of 2026-11-16, run 43840103681), 960 s (2026-11-17, run 44054760356), 1,434 s (2026-11-19, run 44495576803) and 1,308 s (2026-11-20, run 44709904381) as the ulisp mutants, lexeme and i86 gates came in; the dispatch runs 44827935585 and 44833234482 of 2026-11-20 stopped at 1,620 s. The dispatch run 44844712110 of 2026-11-21 (main with that ordering) finished the tier with every gate passing in 2,182 s, so the ordering did not bring the tier near 1,300 s. The dispatch run 44877305151 of 2026-11-21 (main 6ce4a86f5) finished the tier in 1,939 s. The dispatch run 44895879561 of the same day finished it in 2,490 s, 92% of the former 2,700 s limit; the 1,939 s and 2,182 s runs ran 113 emulator and 46 panel mutants of the i86 gate where this one ran 143 and 47, so the three figures mix workload growth with runner variance; the limit was then 3,600 s. The scheduled run 45006931968 of 2026-11-22 finished the tier in 3,163 s, and dispatch run 45080339746 of the same day (180 emulator and 82 panel mutants of the i86 gate) reached 3,600 s with that gate still running, so the limit is 5,400 s; the idle timeout of 300 s still ends a hung gate.

### Reproducing a nightly-only gate in the runner's image

A gate outside the pull-request set runs first on the hosted Ubuntu 24.04
runner, whose compiler (GCC 13) and C library (Ubuntu's newlib) differ from a
developer host's. Run the gate there before pushing a fix for a nightly
failure, or before merging a new nightly gate:

    sh tools/hosted-runner-container.sh check-qemu
    sh tools/hosted-runner-container.sh --rev REV check-libc-byte-search-instructions

The script builds, once per package list, an `ubuntu:24.04` image from the
apt and pipx lists in the "Install the host toolchain" step of
`.github/workflows/firmware.yml` (read at run time, so the image follows the
workflow), plus `python3-setuptools`, which `python3-unicorn` imports. It
exports a private copy of the tree (`--rev` names the commit; without it, HEAD
plus the tracked changes of the working tree, untracked files excluded) whose
object store borrows the host's read-only, so a gate that reads a baseline
commit with `git show` finds it and the host tree is never written. It runs
`bmake MACHINE=rp2040 build`, then the named targets, under `podman` (else
`docker`), and writes the log to `.build-logs/hosted-runner-STAMP.XXXXXX`. The
exit status is the gate's. `--skip-build` omits the build for a target that runs without objects; neither engine installed reports `not run`. picotool is
absent, so `flash` and `check-uf2-images` are out of scope, and the
workflow's per-step deadlines are not applied. The container establishes
toolchain and package behavior under that image; it does not stand in for the
hosted run's other steps, and `--rev` on the commit before a fix is the known-bad
calibration for a gate that fix repaired.

### Repository instruction safety

`check-agent-instructions` calibrates and checks the two-file instruction
contract. `AGENTS.md` is canonical; the regular `.claude/CLAUDE.md` is its
byte-identical generated compatibility copy. The `.claude` parent is an actual
directory, so a working-tree symlink cannot redirect the compatibility file
outside the checkout. The canonical policy references other documents
literally, including the style proposal, and permits no active import edge.
Extra tracked instruction entries require an explicit policy/gate change;
personal untracked client files remain outside the gate's repository scope.

After editing the canonical policy, run
`sh tools/sync_agent_instructions.sh` to replace the compatibility copy through
a complete same-directory temporary file. The checker rejects either working
tree or staged content when the generated copy differs from `AGENTS.md`.

The checker reads complete Markdown files and masks same-line backtick spans
before finding active import tokens. Fenced, quoted, table, HTML and multiline
examples do not extend that exception; write an import-looking literal in a
same-line backtick span. Every other canonical import rejects the gate,
including missing destinations, cycles, private-home dependencies, repository
escapes and proposal-corpus imports. The checker enforces this repository
grammar rather than reproducing every client's Markdown or instruction parser.
Length and ordinary vocabulary remain outside the gate's verdict.

Run `${PYTHON} tools/check_agent_instructions.py --staged` before committing.
Staged mode reads Git index modes and blob contents for both files, including
the canonical policy used to decide the import graph. Working-tree repairs
cannot hide an invalid index; unstaged damage cannot invalidate a valid index.
Unresolved index stages and unreadable Git objects return infrastructure
`ERROR` (status 2); policy violations return `FAIL` (status 1). A successful
check returns `PASS` (status 0).

The regular generated copy is a compatibility choice. The synchronization
command creates a complete temporary regular file beside the destination, then
renames that entry over the previous entry. Compare the canonical file's hash
immediately before and after the initial replacement of a symlink, then stage
both policy files and inspect their modes. Writing through a symlink would
modify the canonical policy; unlinking first would leave an interval without
Claude instructions.

Client versions, effective discovery limits and actual loaded chains require
separate client observations. The official documentation describes the
[Claude import and native AGENTS behavior](https://code.claude.com/docs/en/memory)
and [Codex instruction discovery](https://learn.chatgpt.com/docs/agent-configuration/agents-md).
The repository gate establishes neither live loading nor a general per-file
instruction-capacity allowance. Personal deployment, telemetry preferences
and updater settings remain separate from repository correctness.

### Changed C comments

`check-comment-hygiene` runs the calibrated fixtures and checks tracked working
files against `HEAD`. `check-changed-comments` requires
`CHANGED_COMMENT_BASE` and `CHANGED_COMMENT_HEAD`; firmware CI resolves both
to complete commit object IDs before invoking the gate. A pull request compares
its recorded base with the tested checkout revision, including the synthetic
merge revision. A push compares its event before and after revisions. An empty
or all-zero before revision uses the tested revision's merge base with the
repository's explicit default-branch remote ref. A non-fast-forward push whose
previous tip is absent from the fetched object store uses the same range. A
fallback merge base equal to the tested revision returns `ERROR` for an
unavailable prior tip; the checkout must fetch that tip instead of accepting
an empty comparison. An all-zero initial-branch event may compare the default
tip with itself because the branch lacks a prior event tip. An
initial or rewritten feature-branch range therefore includes every commit
since the fork instead of only the head commit.

The gate selects lowercase `.c` and `.h` paths stored as regular Git files.
Working mode reads tracked files once and excludes untracked files. Staged mode
reads stage-0 index object IDs and blobs; working repairs cannot hide invalid
staged comments. Revision mode reads both sides by resolved object ID. Raw Git
records remain NUL-delimited and rename-aware, so whitespace and non-UTF-8
pathname bytes do not change the inventory. Deletions and paths that leave the
C suffix set produce exclusion counts. A selected symlink, gitlink, missing
blob, unresolved index stage or malformed record returns `ERROR`.
Diagnostic paths render control bytes, Unicode line separators and invalid
UTF-8 bytes as visible escapes, so
a pathname cannot inject terminal controls or additional diagnostic lines.

Each selected blob is parsed in full before change attribution. The lexer
applies C trigraph replacement and backslash-newline splicing while retaining
physical positions, then distinguishes block comments, line comments, strings,
character literals and escapes. Unterminated selected constructs return
`ERROR`; the lexer does not reset state to obtain a clean verdict. Git's
LF-oriented hunk coordinates remain separate from physical line accounting,
which counts LF, CRLF and standalone CR. Consecutive `//` comments separated by
one line ending and horizontal indentation form one inspection group. Blank
lines, code and block comments terminate a group. Change attribution compares
groups from both complete snapshots, so editing a member or deleting a former
separator selects the resulting group while a nearby code edit does not select
an unchanged group. The rule check strips conventional `///`, `//!` and
`// *` member decorations before joining group bodies, so a phrase split across
decorated lines remains visible. Git's per-character word diff supplies source-position
correspondence. The checker validates every emitted payload and hunk extent
against the captured blobs before trusting that map. Added, edited, split,
joined and newly comment-owned
text is checked. An existing identical comment cannot hide an added copy, and
the optimized Git edit map avoids a quadratic Python comparison. When an added
copy is byte-identical to an existing comment, every indistinguishable after
occurrence is selected instead of inventing one certain source location. A fully deleted comment lacks an after-snapshot diagnostic.

Four stable rules reject explicit development history: `CH001_IN_THIS_PR`,
`CH002_BEFORE_THIS_PATCH`, `CH003_AFTER_THIS_COMMIT` and
`CH004_REVIEWER_REQUEST`. The executable carries the fixed patterns, so no
separate policy file can disagree with the selected snapshot. Words such as
`this`, `now` and `previously`, patch numbers, dates, comment length and
cross-file references leave the verdict unchanged by themselves. A changed comment
longer than 12 physical lines emits `ADVISORY CHL001` and still passes. The
historical backgammon explanation, its one-line replacement and long mechanism
comments calibrate the non-blocking side. A successful empty selection prints
`changed_comments=0`; rule violations return `FAIL` (status 1), and missing or
unreliable evidence returns `ERROR` (status 2).

### Build number outside a git checkout

`check-version-outside-git` is a host gate. `share/mk/sys.mk` counts the
commits of HEAD into `BUILD`, and `sys/conf/newvers.sh` stamps the same
count into the kernel version string. Both take the count only from a
repository rooted at the source tree, so a source export, which lacks one, reports 0 wherever it is unpacked. The gate copies `share/mk`,
`lib/Makefile` and `newvers.sh` from the tested tree into two private
placements: one where no repository answers (`GIT_CEILING_DIRECTORIES`
bounds the search), and one beneath an unrelated repository of one commit.
In each it requires `VERSION` to expand to the release followed by `-0`,
the version string's revision field to be 0, and nothing on standard error
from either reader.

Only the absence of a repository selects 0. A third placement gives the
copy an empty `.git` file, a repository that is present and cannot be
counted: there `VERSION` must not end in `-0`, make must pass git's
diagnostic on, and `newvers.sh` must fail with it. A fourth gives the copy
its own repository of two commits and runs both readers with `GIT_DIR`
naming a one-commit repository elsewhere: the number must be 2. The fixture
repositories are made without the user's templates, hooks or signing
configuration.

Two controls rewrite the count commands in further copies. The unguarded
command in the first placement has to raise at least three defects: an
empty build number and the git diagnostic from each reader. A command that
silences git and falls back to 0 without binding the repository to the
source tree has to raise exactly two in the second placement, the outer
repository's count of 1 in each reader.

The claim is the expansion and the generated string for an export of the
tested files. It stops short of building an exported tree, and the date
readers (`share/mk/source-date.mk` and the `HEAD_EPOCH` lookup of
`newvers.sh`) still search parent directories for a repository; they are
outside this gate.

### Packed release number

`check-osrev-generator` is a host gate. `sys/conf/newvers.sh` generates `kern.osrev`
from `OSR` (MAJOR.MINOR.PATCH with an optional lower-case label) and `OSRANK`
(the label with its stage digit, such as `alpha=1`, empty without a label):
MAJOR * 100000000 + MINOR * 1000000 + PATCH * 10 + STAGE, with a release at stage
9 and a named stage at 1 to 8, so that every stage packs below its release and
the largest value, 20.99.99999, stays inside a signed 32-bit long. The gate runs
a copy of the script with `OSR` and `OSRANK` replaced, in a directory with no
repository, and compiles each `vers.c` with the host compiler under
`-Wall -Wextra -Werror`. It requires seven good versions to pack to the value
of an independent encoder and to decode to their fields, an eleven-step release
cycle to rise strictly, 24 malformed sources (a field out of range, a leading
zero, a missing or extra field, build metadata, a label that is empty, upper
case or numeric, a rank digit of 0, 9 or two digits, a rank for another label,
a label without a rank and a rank without a label) to stop the script with a
message naming `OSR` or `OSRANK`, no output and no change to the compile
counter, nine edits that separate one generated macro from the others to stop
the compile at the `_Static_assert` that names it, and the tree's own `OSR` and
`OSRANK` to generate a `vers.c` that compiles. `--selftest` runs the same
verdict on seven mutants of the script (stage weight, major limit, leading
zeros, release stage, rank against label, minor weight, assertion text), each
of which must fail the check it was built to fail. The claim is the generator
and its compile-time checks on the host compiler; the kernel link and the
value a booted kernel returns are separate evidence.

### Production configuration generation and include ordering

`check-config-generated-sync` builds `tools/config` from the tested source
revision in a private temporary root. The copied closure includes its parser,
lexer, C sources and build fragments, the RP2040 template and file/device
lists, each production `Config`, and a board-specific `files.PICO` or
`files.PICO_UART` when present. The private tree preserves the generator's
`../../conf` topology and production board identities. Each invocation owns
its generator objects, architecture stamp and generated outputs. The generator
build is serial because `lang.l` consumes the parser's `y.tab.h`; independent
gate invocations build in separate directories and may run concurrently.
The root recipes export the caller's `HOST_CC`, including command-line values
containing arguments, across the detached build boundary. Calibration requires
a deliberately failing host compiler to reject generation.

The comparison reads the tracked production Makefiles and compares their
bytes with private regeneration, including comments, ordering barriers,
options, source lists and flags. A differing output names the board and
prints a unified diff. A missing Config, source input, tracked Makefile,
generated Makefile, failed generator, generator stderr or warning diagnostic
rejects the gate. The unknown-template-directive control rejects a generator
that prints an error but exits zero without changing its output.
The checker leaves the compared inputs in place. Its calibration measures
identical input bytes and the same input-file set before and after checking.

The mutation suite changes the template, a production option, a global file
list, a board-specific file list and a tracked output independently. Missing
inputs, a failed generator and a successful empty generator also reject.
The synchronized pair, a synchronized template/output edit and an unrelated
source edit pass. Two concurrent checks require private generator builds.
The fixtures start without a kernel or `include/machine`.

`check-config-makefile` retains its separate role: `mkmakefile_test.sh` uses
the real generator with a synthetic board and generic swap configuration to
check physical CFILES line width. Production synchronization preserves each
board's actual Config instead of adapting that fixture. `dumps_test.sh`
runs the generator on the PICO Config: `dumps on none` writes
`dumpdev = NODEV`, which every RP2040 Config names because the only swap
device is the live flash swap, a Config without a dumps line takes the
swap device, an explicit device is kept, and `dumps on none` beside a
generic swap is refused with exit status 3. The generator counts every
error and exits 3 after a parse that reported one; before that rule it
printed the generic-swap error and exited 0, and the test failed on it.

`check-config-include-order` extracts the actual `SYSTEM_DEP` assignment and
include-link recipes from the template and both production Makefiles. The
generated `unix` prerequisite rule drives a small host compilation through
those same dependency groups. A controller holds configuration completion,
then include creation, and checks that the dependent group stays blocked.
Removing the first barrier must start include creation before configuration
completes; removing the second must start compilation before the include
group completes. The negative-control controller releases the prerequisite
only after the specific premature-execution event arrives. An event deadline
fails the fixture as infrastructure failure, independently of the predicted
ordering defect. The intact graph completes real host compilation.

The delayed fixtures establish the dependency mechanism. They do not
establish the exact scheduling history of the original macOS incident.
A failure on a revision containing both barriers requires investigation of
that revision's dependency paths. These host gates leave ARM execution,
emulator behavior and board observations to their separate tests.

### Check targets declared phony

`check-phony-targets` is a host gate. A check target names an action rather than a file, so an
undeclared one is skipped without a word once a file or directory of the
same name appears in the tree. `tools/check_phony_targets.py` reads the
check-* targets of the root Makefile and of the makefiles it includes
(`share/mk/architecture.mk`, `share/mk/source-date.mk`,
`distrib/rp2040/Makefile.inc` and `sys/arch/stm32/conf/Makefile.inc`), every
name of a rule with several targets included, and every `.PHONY` line in
them, continuation lines joined, and fails on a target no declaration names.
The self-test passes a declared target, a declaration on a continuation line
and one in another file, does not take a `:=` assignment for a target, and
rejects an undeclared target and the undeclared second target of a
two-target rule; a scanned file that is missing and a scan that finds zero check targets are errors (status 2). The tree before this gate had 44 undeclared
check targets.

### Storage sizes restated in build files

`check-storage-geometry` is a host gate. The linker scripts are held to
`sys/arch/rp2040/dev/flash.h` by `check-picocalc-sd-layout`; this gate
covers three restatements outside them. `FS_KBYTES` in
`distrib/rp2040/Makefile.inc` must equal the capacity that a `flashimg`
built from the tested sources reports with `-c` (989 KB), less the
partition table `fsutil` writes in front of the first partition
(`offset = 2` sectors in `create_partition_table()`, 1 KB). `FLASH_FS_ADDR`,
where the flash image's UF2 is placed, must equal
`FLASH_XIP_BASE + FLASH_FS_OFFSET` of the default `flash.h` arm. The size
`etc/rc.rp2040` gives `mkfs` for the PSRAM `/tmp` (`/dev/psram1`) must equal
`(PSRAM_BYTES - PSRAM_SWAP_BYTES) / 1024` of `psram_xfer.h`. The header
values are compared by `_Static_assert` against the real headers, so no
expression is parsed.

The self-test passes the tested tree and rejects four mutations, each with
exactly one defect: `FS_KBYTES` one higher, `FLASH_FS_ADDR` one erase block
up, the `/tmp` size doubled and a partition table two sectors longer. An
input that cannot be read or matched exactly once, a `flashimg` that does
not build or print its capacity, and headers that do not compile are
errors (status 2). The claim is the agreement of the restated numbers; the gate stops short of building an image or running a board.

### Userland layout options

`check-userland-layout-flags` is a host gate. `share/mk/sys.mk` passes
`KERNEL_LAYOUT_CFLAGS` to every target program, and one root image serves
all six kernels, so each definition in it has to be a live `options` line
with the same value in every Config of `MACHINE_KERNEL_CONFIGS`.
`tools/check_userland_layout_flags.py` reads the flags as `lib/` expands
them and parses only live `options` lines, so a comment such as
"SINGLE_UFS_ROOT (which needs NMOUNT=1) is not set" is not read as the
option. It also fails when a C, header, lex or yacc source under the
userland directories (`SUBDIR` of the root Makefile) names `NMOUNT` or
`SINGLE_UFS_ROOT` outside a comment or a string or character literal; a
literal is read before a comment can open, so a `/*` or `//` inside one
hides no code. An empty flag list, a Config without
options lines and an empty source scan are errors (status 2).

The self-test passes the shared options and rejects an option missing from
one Config, a value that differs, a token that is not a definition and a
userland source testing either name, including one after a comment
opener inside a string, and passes a comment or a string that mentions one. Against the six Configs, the flags of 6311a1089
(`-DSINGLE_UFS_ROOT -DNMOUNT=1` beside the shared three) fail with six
defects: the option absent from, and `NMOUNT=3` in, each PicoCalc Config.

The claim is the flag list and the source names. A clean build of the tree
before and after the two flags left the build, with one `SOURCE_DATE_EPOCH`,
changed one of 1,686 installed files: `sbin/mkfs`, whose scratch
`struct inode` grew by `i_dev` and `i_fs` (bss +8 bytes, `bflist` text +4).
Programs that read kernel structures through `/dev/kmem` without naming either option stay outside the gate's claim.

### The kernel's printf, and why it needs a narrower host

`check-kernel-ilp32` is separate from `check-kernel` for selected files
that compile or hold only at the target's width. sys/kern/sys_generic.c
is built again as rwuio_test32: off_t, size_t and u_int are all four
bytes on the target, so the vector sum that wrapped there is reproduced
only at this width, and the gate asserts those widths statically before
it runs. The same tier links `kern_descrip.c` and `sys_generic.c` again as
`file_owner_test32`. Static assertions pin four-byte `int`, `long` and pointer
widths; the 36 cases exercise `F_SETOWN`, `F_GETOWN`, `FIOSETOWN` and
`FIOGETOWN` through production helpers and syscall branches. Three generated
mutants separately restore unchecked negation, publication after driver
failure and direct user-pointer dereferences. The two native assertion mutants
must fail their named assertions with status 1. The unchecked-negation mutant
requires an admitted undefined-behavior sanitizer runtime and must terminate
with process status 1 or `SIGABRT` and emit the signed-negation diagnostic. The
oracle calibration accepts those two runtime forms and rejects success, status
2 and an unrelated diagnostic; the gate records an explicit skip when the
sanitizer runtime is unavailable. The ILP32 tier runs the positive fixture
rather than sanitizer-dependent mutation execution. The fixture establishes
owner conversion, user-copy staging and publication ordering at ILP32.
Conditional INET behavior, kernel-internal and optional-provider ioctl
payloads, runtime resource peaks, MPU enforcement and physical hardware remain
separate evidence classes.

The ILP32 tier also compiles the extracted tty local-mode helpers under strict
C17 and executes all 262,147 assertions with four-byte `uint32_t`, `int`,
`long`, and pointer representations. An admitted ILP32 undefined-behavior
sanitizer must reject the inherited signed-shift mutation; the inventory
records an explicit unrun state when that runtime is unavailable. The mutation
oracle accepts the two supported rejection statuses and exact diagnostic while
rejecting success, status 2, and an unrelated diagnostic. The cross tier's
`check-tty-layout-cross` target compiles a strict-C17 Cortex-M0+ object that
asserts the 100-byte `struct tty` layout, four-byte alignment, four-byte
`t_flags`, two-byte `t_pgrp`, one-byte `t_ospeed`, and the offsets of
`t_flags`, `t_state`, `t_pgrp`, `t_ospeed`, and `t_chars` (the last pins the
absence of padding before the character set). Its generated
dependency file binds later header edits to a fresh compile. The same target
substitutes a 121-byte expected size and requires the compiler to reject the
named structure-size assertion. These checks
establish arithmetic and layout for the target data model; they do not execute
a terminal operation on RP2040 silicon.

The memory-device fixture links the exact `sys/dev/mem.c` and includes the
`badkaddr_span()` and `badkaddr()` definitions extracted from the RP2040
`machdep.c`. Native, ILP32, and sanitizer runs each execute 82 assertions.
The positive cases admit complete spans inside the process window, kernel RAM,
and kernel flash. Negative cases reject a request that crosses from kernel
flash to kernel RAM, an end-byte overrun, an invalid start, and a 32-bit request
whose computed endpoint wraps into another accepted region. The fixture also
pins provider-error preservation, empty-iovec traversal, and the `/dev/null`,
`/dev/zero`, and invalid-minor behavior. A write to `/dev/mem` or `/dev/kmem`
at securelevel 1 or 2 returns EPERM before `uiomove()`, while a read at
those levels and a write at level 0 are admitted: `openi()` refuses only a
new write open, so a descriptor opened at level 0 meets the check on each
write. Five warning-clean mutations restore endpoint admission, reject
valid user or kernel spans, reduce kernel-span admission to one byte, or
drop the securelevel write check. The ILP32 endpoint mutation must fail the assertions for
both the discontiguous crossing and the wrapped request. These gates establish
software admission and exact target compilation. MPU enforcement and physical
memory-device execution require separate deliberate-fault board evidence.

The `check-kernel` ptrace fixture extracts the exact helper, `ptrace()`, and
`procxmt()` definitions from `sys/kern/sys_process.c` and binds the extraction
to a source digest. Native, ILP32, and sanitizer runs each execute 166
assertions over the traced-child handshake, complete instruction and data
words, injected partial
copy failures, aligned complete user-area offsets, every writable saved
register, rejected user-block fields, exception-return stack geometry, Thumb
program counters in the process window and RP2040 Boot ROM, NZCV-only xPSR
updates, signal endpoints, continuation
ordering, deterministic single-step refusal, and successful `-1` return
disambiguation. Seventeen warning-clean mutations each fail the assertion that
names its restored defect. The cross-tier `check-ptrace-libc-abi` gate requires
the Cortex-M0+ libc wrapper to preserve r0-r3 while clearing `errno`, restore
the arguments immediately before `svc`, and reject mutations that remove
preservation or clobber an argument after restoration. The host and cross gates
establish software admission, the ARM calling sequence, and exact target
compilation. Exception return, MPU enforcement, and deliberate-fault behavior
require separate physical-board evidence.

sys/kern/kern_sig.c casts pointers to int in issignal() and
core(); sigauth_test links it with kern_prot2.c and kern_proc.c, including
the production `suser()` definition, and
judges seteuid() by what kill() does afterwards, since cansignal() reads
the effective uid from p_uid in the proc entry rather than from the u
area: a process that drops root with seteuid() is refused a SIGUSR1 to
an unrelated process owned by a third uid, is refused a uid it never
held with every field left as it was, takes root back through its saved
id, and is then allowed the signal; a broadcast from the dropped process
reaches its child and not the stranger, and SIGCONT passes to a
descendant alone. p_uid is a uid_t, as u_uid and the real uid cansignal()
compares it with are, and the gate holds it at uid 40000, above what a
16-bit field represents: a caller whose effective uid is the stranger's
real uid, and one whose real uid is the stranger's effective uid, are
each allowed the signal, and seteuid() to that uid lands in p_uid
whole. A calibrated mutation bypasses the production single-process
`cansignal()` decision and must fail the permission assertion with exit status
1; compilation failure, a crash, or an unrelated assertion cannot satisfy the
control.

The explicit-filesystem-timestamp fixture also links `kern_prot2.c` under
function-section garbage collection beside `ufs_fio.c`. The positive and
known-bad noatime executables therefore exercise the production privilege
predicate after its ownership move. A missing credential object fails the
link instead of being hidden by a test-local predicate.

The same ILP32 tier extracts the externally callable `baduaddr_span`,
`baduaddr`, `copyin` and `copyout` from the exact RP2040 `machdep.c`. The
fixture checks the span service's exact function type and admits the first,
last and full process-window spans, preserves zero-length success, rejects
crossing and wrapped spans before `bcopy`, and exercises the fixed
`USER_TOP` boundary. Restoring the former first/last endpoint checks must
fail the wraparound assertion with status 1.

The tier also extracts the RP2040 syscall argument-admission and dispatch
block from the exact `syscall.c`. The ILP32 fixture preserves the target's
four-byte pointer, `int`, `u_int` and `size_t` widths while real backing
storage and separate logical user bounds distinguish addressability from host
mapping. Five- and six-argument calls, xPSR alignment padding, the four-register
publication convention, zero-argument state clearing and invalid-number routing
exercise successful dispatch. Invalid and truncated stack tails, injected
`copyin` failure, wrapped frame arithmetic and metadata above the six-word ABI
must set their declared error and reach neither `setjmp` nor a handler. A
generated mutant restores dispatch after admission failure and must fail the
same executable with status 1. The fixture executes argument admission and
dispatch selection; it does not exercise longjmp recovery, exception entry,
MPU enforcement or physical hardware.

The same tier extracts the exact RP2040 `sigreturn` validators and syscall
function. The 535 assertions pin the 72-byte, four-byte-aligned signal-context
ABI, selected trapframe offsets, and one complete copy into aligned kernel
storage. They cover invalid and truncated source spans, injected `copyin`
failure, wrapped frame-offset arithmetic, both Boot ROM endpoints, both
process-window endpoints, intervening gaps, odd and wrapped PCs, exact and
incomplete 32-byte frames, exact and incomplete 36-byte padded frames,
misaligned and wrapped SPs, all 16 NZCV combinations with both stacked
alignment states, a missing Thumb bit, and every prohibited xPSR bit. Every
rejection preserves the trapframe, signal mask, and alternate-stack state; a
successful case restores every saved register and filters signals that cannot
be blocked. Eight generated mutants bypass snapshot ownership, reread mutable
user storage, omit PC admission, omit SP alignment, shorten the base frame,
omit alignment padding, bypass xPSR policy, or publish state before validation.
Each must fail its named assertion with status 1. The registered ILP32
sanitizer variant runs the same fixture under address, undefined-behavior, and
alignment sanitizers. These gates establish software admission and
publication ordering. Exception return, runtime stack use, MPU enforcement,
and physical hardware retain separate evidence classes.

The same tier compiles the resource-limit growth checks verbatim:
`rlimit_data_admits()` and `rlimit_stack_admits()` from
`sys/kern/kern_resource.c`, `brk()` from `sys/kern/kern_mman.c` and
`user_entry()` from `sys/arch/rp2040/rp2040/syscall.c`, under a 32-bit
process shim whose window is a host buffer (`tests/kernel/rlimit_growth_test.c`,
`kernel.rlimit-growth.ilp32`). Its 12 checks hold growth to the
`RLIMIT_DATA` boundary above the text, the refusal one byte past it, a shrink
under a lowered limit, a negative limit, and a recorded stack depth at, past
and under `RLIMIT_STACK`. `check-rlimit-growth-mutants` generates six mutants
(data check removed, text counted as data, shrink refused, both limit
boundaries made exclusive, stack check removed); each must exit 1 on its named
check.

`sendsig()` calls the same stack helper, and `kernel.sendsig-stack-limit.ilp32`
(`tests/kernel/sendsig_stack_limit_test.c`) drives that call site. The fixture
compiles `sendsig()` from `sys/arch/rp2040/rp2040/sig_machdep.c` and
`rlimit_stack_admits()` from `sys/kern/kern_resource.c` verbatim over a host
buffer that stands for the window top, with `RLIMIT_STACK` at 4096 bytes. A
frame 2048 bytes deep and a frame exactly 4096 bytes deep are delivered and
grow the recorded stack to their depth; a frame 4104 bytes deep and one 8192
bytes deep end the process with `SIGILL` and leave the trapframe and the
recorded stack unchanged. `check-sendsig-stack-limit-mutants` generates two
mutants, the admission removed (must fail `a frame past the limit ends the
process`) and the depth measured from the data base instead of the stack top
(must fail `a frame at the limit is delivered`). The fixture is host evidence
for the call site; the exception return and the user stack on the board keep
their own evidence classes.

`kernel.exec-clear.ilp32` (`tests/kernel/exec_clear_test.c`) binds
`exec_clear()` to the close-on-exec contract that `kernel.exec-close.ilp32`
leaves open. The fixture compiles `exec_clear()` from `sys/kern/exec_subr.c`
and `exec_finish()` from `sys/kern/kern_exec.c` verbatim, with stubs that
record calls, and runs the real `exec_clear()` before the real
`exec_finish()`, and no flag is set by hand between them. Its 15 checks require
`exec_clear()` to set `EXEC_CLOSE_PENDING` (also for a traced exec) and keep
other flags, to leave `fdcloseexec()` uncalled, to zero the bss, the gap and
the stack without touching bytes outside them, and `exec_finish()` to run the
closes once, after the inode release, with an interrupted close leaving
`u.u_error` as it was. `check-exec-clear-mutants` generates two mutants, a
direct `fdcloseexec()` call inside `exec_clear()` (must fail `exec_clear does
not close descriptors itself`) and the flag omitted (must fail `exec_clear
marks the closes pending`). The fixture stubs the terminal, the swapper and
the inode lock, so it establishes the call order and the flag, and the
swapper deadlock itself stays a board observation.

`kernel.exec-script-lock.ilp32` (`tests/kernel/exec_script_lock_test.c`)
holds a script exec to its inode locks and its credentials. `execve()` enters
`exec_script_check()` (`sys/kern/exec_script.c`) with the script's inode
locked; the interpreter lookup runs with that lock released and
`EXEC_SCRIPT_UNLOCKED` set, and `exec_finish()` (`sys/kern/kern_exec.c`)
then drops the reference with `irele()`. `exec_image_access()`
(`sys/kern/kern_exec.c`) chooses the image's credentials and refuses a noexec
mount; `execve()` calls it for the named file and `exec_script_check()` for
the interpreter, so the set-ID bits of a script grant nothing and those of
its interpreter apply. The fixture compiles the three functions verbatim. Its `namei()` models `igrab()` and `iget()`: a lookup that
reaches a locked inode records the sleep and fails. Its 48 checks cover a
script that names itself (refused with ENOEXEC as a nested script, where the
unmodified lookup sleeps on the lock its own process holds), an ordinary
script, a lock and reference that another process takes on the script during
the lookup and that `exec_finish()` must leave, four exits ahead of the
lookup that keep the script locked, a failed lookup, an interpreter name
longer than its field, a failure after the interpreter's image is committed,
a release whose truncation of an unlinked script fails and must leave
`u.u_error` as it was, the credentials of a plain, a set-user-ID and a
set-group-ID file, a nosuid and a noexec mount, a set-ID script (the caller's
credentials reach the interpreter's exec), a set-ID interpreter reached
through a script, an interpreter on a nosuid and on a noexec mount, a set-ID
script whose interpreter carries one of the two bits, and a set-ID
interpreter reached from a script on a nosuid mount.
`check-exec-script-lock-mutants` generates eleven
mutants, each required to fail first at its named check: the lookup made
with the script locked (`the interpreter lookup runs with the script
unlocked`), the release left unrecorded (`exec_script_check records the
released script lock`), `exec_finish()` unlocking (`exec_finish leaves a
lock another process took on the script`), the release's error kept
(`exec_finish keeps an error of the release out of the exec's result`), the
caller's credentials left unset (`a plain file runs as the caller`), the
noexec test removed (`a file on a noexec mount is refused`), the nosuid test
removed (`a nosuid mount grants no set-ID credentials`), the call for the
interpreter removed (`a set-ID script runs with the caller's credentials`),
the script's credential kept beside the interpreter's one bit and the
interpreter's bits dropped after the script's (both `a set-group-ID
interpreter leaves the user the caller's`), and the script's mount flags
applied to the interpreter (`the script's nosuid mount does not bind its
interpreter`). `execve()` is not compiled in the fixture: the extractor
refuses a `kern_exec.c` whose `execve()` lacks the call to
`exec_image_access()` ahead of `exec_check()`, and a twelfth mutant that
removes the call must be refused with that message. The
fixture models the lock flag and the reference count; the sleep itself, on
Renode or a board, has not been run.

`kernel.hang-claims.ilp32` (`tests/kernel/hang_claims_test.c`) runs `sleep()`,
`wakeup()`, `schedcpu()`, `swtch()`, `setpri()`, `sched()`, the script exec, the
text restore and release of swap, `rwip()` and `pcmwrite()`, extracted together,
against a modeled context switch, block device, `namei()` and swapper copies,
compiled with plain `char` unsigned as on the target. It executes 46 checks: a
script that names itself, by path, link or a two-script cycle, is refused with
ENOEXEC after one interpreter level with no lock held; `sched()` swaps a napping
audio writer out; wakeup order by sleep priority. A failed read of the text
header or body fails that restore and leaves the next one able to read. A
process at `p_nice` -20 has a priority below `PUSER`. Of two swapped-out
candidates the lower `p_nice` comes in, and a runnable `p_nice` 4 process keeps
the smaller share of the window against one at 0. A lone candidate at `p_nice`
16 or 20 comes in against a runnable resident once `p_time` saturates at 127;
behind a higher-ranked candidate it still waits. The case named for a hazard
records a defect that stands: two cross execs that hold their new images sleep
on each other, a schedule that needs a sleep before `exec_text_release()`. A
repair of it changes its case. `check-hang-claims-mutants` rejects twelve mutants
at named checks. The fixture leaves latency and audible behavior to the board.

The tier also extracts the exact `exec_elf_check`, `exec_estab`,
`exec_setupstack`, `exec_text_release`, `swaptext` and `exec_finish` functions.
The ILP32 fixture separates inode length, program-header reads, segment reads,
resource release, termination and publication calls. A valid flat image and a
zero-BSS image each commit and publish once.
The valid case uses seven argument/environment bytes and requires an eight-byte
word-rounded stack contribution.
The fixture rejects multiple program headers, a negative inode size, a
non-load segment, non-flat permissions, a displaced segment, an empty segment,
file bytes larger than memory, a segment beyond the process-window ceiling,
truncated or wrapped segment bytes, wrapped and truncated program-header spans,
an even Thumb entry, an entry outside file-backed bytes and failed or short
program-header reads before commitment. Argument capture and process-window
admission failures also withhold segment reads and publication. A segment error
or residual after commitment marks the private terminal state. The finalizer
releases the argument spool, allocator buffers and executable inode before
calling `exit(SIGKILL)` directly. Traced-process and PID 1 fixtures must enter
that terminal path without queuing a suppressible signal. Generated mutants
remove the segment file-span check, omit the terminal state or replace direct
exit with `psignal`; each must fail the same executable with status 1. A
swap device that holds the argument spool and leaves after commitment, at
each of the four record reads of two arguments, must stop
`exec_setupstack()` at the read that found the loss, publish no entry point
and mark the same terminal state (`exec_spool_gone()`, `SDSWAP_ENABLED`);
the mutant that leaves it unmarked fails with status 1. The
fixture establishes flat-image geometry, cleanup and terminal ordering at
ILP32. It does not execute filesystem reads, full process teardown, MPU
enforcement, runtime resource peaks or physical hardware.

A second ILP32 fixture fills the complete admitted process window with a flat
ELF image and 200 empty arguments. It requires the production stack publisher
to keep the argument vector, saved stack pointer and every stack write inside
the admitted stack extent. The replacement case starts with a file-backed a.out
text owner and requires successful ELF commitment to release that inode, set
`p_tsize` to zero and make the production swap selector restore the complete
ELF image from swap. Pointer-scaled stack and retained-text-owner mutations
must each fail this executable with status 1. The fixture establishes the
shared publisher and swap-selection contracts at ILP32; it does not perform a
live swap, filesystem I/O, runtime peak measurement or physical-board run.

The third file is sys/kern/kern_sysctl.c, whose vm_sysctl() takes the
extent of `vm.swapmap` as a pointer difference held in an int and whose
fill_from_u() reads a process u area through an int-valued p_addr.
sysctl_test links it and holds the CTL_VM branch to the boundary the
node promises. `vm.swapmap` hands out the mapent array
swapmap[0].m_map addresses, so the copy starts there rather than at the
struct map descriptor, whose three words are kernel addresses, and it
stops at m_limit, the last usable slot. The fixture poisons every byte
from m_limit to the end of the object and gives each entry a value no
address can take, so a copy that begins at the descriptor and a copy
that runs past m_limit each land somewhere the gate names: the first
puts the descriptor's own bytes in the output, the second puts poison
there. The size query and the copy derive one length, so a caller that
sizes a buffer from the query reads exactly that many bytes; a write
attempt takes EPERM before any copy; every name at the level is
terminal; and the ids the header leaves unnamed, id 4 among them, are
refused. Two inverted sources calibrate that part: the pre-patch base
pointer fails 15 of 560 checks and a length two entries past m_limit
fails 21.

The same gate carries the length contract sysctl(3) states, which the
eight helpers and __sysctl() share: a buffer shorter than the value
takes the prefix that fits, *oldlenp reports the length the value needs
rather than the length copied, and __sysctl() compares the two to reach
ENOMEM after the node has had its say. Each helper answers all three
questions -- what a size query reports, what a short buffer takes and
reports, and what an exact buffer delivers -- because the four that once
assigned *oldlenp inside `if (oldp)` left a size query's length
untouched, so a caller sizing a buffer from it allocated whatever it had
passed in. The end-to-end cases drive __sysctl() through u_arg: an ample
buffer succeeds, a short one reports ENOMEM with the length the value
needs, a third call sized from that answer succeeds, a size query never
reaches ENOMEM however small the number passed in, and a node's own
refusal stands ahead of the truncation check. Two inverted sources
calibrate this part: the pre-patch helpers fail 43 of 1137 checks, and
helpers that report the length copied rather than the length needed fail
26 -- the syscall's comparison among them, since a reported length that
never exceeds the buffer can never be seen to overflow it. Removing the comparison itself is caught without a gate run, because savelen is then set and
unused and the build refuses it.

The writable `sysctl_struct()` helper requires an exact-sized replacement,
like `sysctl_int()` and `sysctl_long()`. Its cases advertise lengths zero,
one, size minus one, the exact size and size plus one over fully allocated
input storage. A wrong size returns EINVAL before either copy and preserves
the destination and supplied output length. An exact input replaces the
whole value even when the old-value buffer is short, while the output copy
stays bounded and reports the required length. A null input remains a read
or size query regardless of the advertised input length. The copy doubles
record invocation counts and requested extents. The original greater-than
comparison rejects only oversized inputs; the expanded tests reject its
undersized copies through assertions rather than a host memory fault.

A successful call returns 0, as sysctl(3) documents, with the length in
`*oldlenp` alone: the syscall cases check `u_rval` after a read, a
replacement, a `KERN_PROC` read and a `KERN_FILE` size query. The kernel
before that rule, which returned the length as 4.4BSD did, fails 6 of 3985
checks in the compact binary; ps and w, which test for 0, read the clock
rate only under the rule.

Configurable failures exercise helper copyout and copyin, syscall name and
length copyin, value transfers, final length copyout, and node-error
precedence. The authorization double can deny a write with EPERM before
dispatch, copying or mutation; reads and permitted writes have separate
success cases. The failure doubles stop before copying, so their results
cover error propagation and ordering rather than partial-copy atomicity.

The gate also holds proc_uarea(), the reader behind fill_from_u() and
therefore behind `cansignal()` and every process row. It links the real
sys/kern/vm_swp.c against a 16-block ring swap device whose first four
blocks are reserved, so a logical block past the ring end reaches the
device through the kernel's own fold. A resident process is read in
place. A process on flash at a folded block is read from the folded block.
A block whose u_procp names another slot is refused. A process that exits,
loses its slot or comes back into core while the reader sleeps in
geteblk() or in the transfer is noticed after the sleep, and the one that
came back is read in place. A device error and a zombie both report uid
-2. The compact binary is built with SWAPRAM and reads a pooled process
through the pool decoder rather than swap block zero. Every case checks
that the buffer is returned aged exactly once. The reader the gate
replaced, which handed the raw p_addr to the strategy routine, fails 13 of
3543 checks in the compact binary, the folded block among them.

`KERN_PROC` returns a pointer-free `struct kinfo_proc` (sys/sys/sysctl.h)
built through the same reader for every process or one pid, and the gate builds a process table that
holds an image in each place one can live: resident, on flash at a folded
block and at an unfolded one, in the pool in the compact binary, and
exited, beside an embryonic slot. Every live and exited process appears
exactly once, the embryonic one never, and each record's credentials,
times, terminal, sizes, command name and arguments come from its own user
area. No four bytes of the output equal an address of the fixture's
process table, user areas or terminal. Arguments reach root and a caller
whose effective uid is the process's real or effective uid, and nobody
else. A failed read and a slot that changes during the read each leave
the row with its process-table fields and the reason in kp_error. A pid
query reads one user area; a selector other than KERN_PROC_ALL and
KERN_PROC_PID, a record size below the four-byte prefix or above DEV_BSIZE, and a name of
the wrong length are refused. A record size smaller than the kernel's
takes each record's prefix and a larger one leaves each tail untouched; a
size query and a short buffer report room for a full table, and a new
value is refused before the node runs.

`KERN_FILE` returns a pointer-free `struct kinfo_file` for the working
directory and each open descriptor of one pid, through the same reader.
The gate gives the resident caller, the folded and unfolded flash
processes and the pooled one a directory, a regular file, a pipe and a
socket-typed descriptor each, from their own file and inode entries, and
requires every value of every record from that process's entries: the
inode fields for the directory, file and pipe, the flags and offset for
each descriptor, and none of the inode fields for the socket. No four
bytes of the output equal an address of the fixture's file table, inode
table, process table, user areas or terminal. The compact binary is built
with `SINGLE_UFS_ROOT`, as PICO is, so the device comes from the root
mount; the wide binary reads `i_dev`. Root and a caller whose effective
uid is the process's real or effective uid receive the records; a
real-uid match alone and any other caller get EPERM. No such pid and an
embryonic slot give ESRCH, a zombie no record, a failed read EIO, and a
slot that changes during the read or a block another image holds ESRCH.
The stride, size-query and short-buffer rules of `KERN_PROC` hold, and a
new value is refused.

`VM_STATS` returns the event counters as one `struct kinfo_vmstat`, and
`HW_DISKSTATS` one `struct kinfo_disk` per claimed disk-statistics slot.
The gate gives every counter a distinct value derived from its field, so
each record field must hold its own counter: the four processor-state
ticks, the last second's events and their since-boot sums, the fork and
name-cache statistics and the terminal character counts. A size query and
a short buffer report the record's length, the short buffer keeps only its
prefix, and a new value is refused. With no slot claimed the disk node returns an empty value; with two claimed and a named slot after an unnamed one,
it returns the two in slot order, a ten-character name cut to seven and
NUL-ended in the eight-byte field.

The system tables go to root alone. `KERN_INODE` returns a pointer-free
`struct kinfo_inode` per referenced in-core inode: the gate requires each
field of a regular file, the device a character special file names in
place of its size, and zero lock counts for a pipe whose select union
holds a process address; a short buffer and a non-root caller get the
size-query length and EPERM. `KERN_FILE_BYFILE` returns the system file
table with each entry's index, reference and message counts, and
`KERN_TTY` the state of the terminal `cntty()` names, EOPNOTSUPP when the console's driver lacks one. `check-sysctl-proc-mutants` requires a
failure from twelve copies of kern_sysctl.c: one without the u_procp check,
one without the rechecks, one that gives every caller the arguments, one
that leaves out a row whose user area could not be read, one that gives
every caller another user's descriptors, one without the working-directory
record, one that leaves a pipe without its inode fields, one that fills
the since-boot events from the last second's, one that copies a disk name
to the end of its field with no NUL, one that gives every caller the
system tables, one that reads a pipe's lock counts from its select union,
and one that reports a special file's size for its device.

The two actual-source binaries, `sysctl_test_compact` and
`sysctl_test_wide`, execute as `kernel.sysctl-compact.ilp32` and
`kernel.sysctl-wide.ilp32` in the required `firmware/posix-sh` CI job.
The source search `rg -n 'sysctl_struct' sys tests/kernel` locates the
helper definition, declaration and test calls; a production caller must
be established separately before claiming a reachable syscall defect.

The fourth file is sys/kern/ufs_alloc.c. `struct dinode` is an on-disk
layout and INOPB is MAXBSIZE divided by its size, so a block holds
exactly INOPB inodes only where off_t and time_t are four bytes;
ialloc_test asserts both statically before it runs. The gate links
ufs_alloc.c against an i-list it owns and drives it to exhaustion,
which is where the allocator's cache invariant is visible:
fs_inode[0 .. fs_ninode) holds distinct inode numbers, and neither
ifree()'s append nor the allocator's pop tests for membership. The
refill scans the i-list twice, the first pass over [fs_lasti, fs_isize)
and the second over [1, fs_isize), and the second stops as soon as the
cache is full, so an entry appears twice only on a filesystem holding
fewer than NICINOD free inodes in total -- one near exhaustion, which
is when the second pass runs at all. The fixture is nine free inodes
across three blocks with fs_lasti mid-list, and the cost is exact:
nine allocations spend nine iget() calls where the cache is distinct.
A second fixture holds the regime above the cache bound, where no entry
is duplicated because the second pass fills before it reaches fs_lasti:
there the reset changes which inodes are cached, to the NICINOD lowest,
and costs one further block read to reach that many from inode 1. The
gate states both, so the refill's price is recorded rather than
implied.

Two inverted sources calibrate it. Carrying the first pass's count into
the second fails 27 of 220 checks and spends 15 iget() calls for the
same nine inodes, six of them on entries the first pass had already
recorded. A second pass that covers no new ground fails 29 of 149 and
allocates six inodes rather than nine, stranding the three below
fs_lasti, which is what holds the reset to discarding the count rather
than the entries. The gate runs in all three shapes the tree
configures the allocator in: the portable one, PICO's (`SINGLE_UFS_ROOT`
reaches the superblock through mount[0] and `COMPACT_INODE_FIELDS`
packs the in-core flag words) and a DIAGNOSTIC kernel, whose itoo()
assertion holds fs_lasti to the first inode of a block.

The same file carries a second gate, balloc_test, over the block
allocator. `struct fs` is an on-disk layout that fills exactly one
DEV_BSIZE block, so balloc()'s `*fps = *fs` writes one block only where
daddr_t, ino_t, time_t and int are four bytes, and the gate asserts that
size statically before it runs. What it states is the meaning of the
superblock write balloc() makes when the cached free list empties and
the next chunk is read back: the image reaching the disk is clean and
carries the current time, while the in-core superblock stays modified
and keeps the fs_time ufs_sync() last wrote. Both halves are
constrained from outside the allocator. ufs_sync()
(sys/kern/ufs_syscalls2.c) writes the superblock only while fs_fmod is
set, so a refill that cleared the flag in core would leave fs_tfree and
the free list held back until the next allocation or free set it again
-- and on the two paths that reach the allocator's refusal from there,
nothing does. mountfs()
(sys/kern/ufs_mount.c) keeps the on-disk fs_fmod on a read-only mount
and ufs_sync() (sys/kern/ufs_syscalls2.c) answers a set flag on a
read-only filesystem with panic K56 (`PANICS.md`), so the image may not
carry the flag set either. fs_time is the port's clock across a reboot,
since the board lacks time-of-day hardware and main()
(sys/kern/init_main.c) seeds time.tv_sec from the root superblock once
mountfs() returns; ufs_sync() is the write that stamps it, being the one
that flushes the inodes and the data blocks beside the superblock.

The fixture is a three-entry superblock list whose last entry addresses
a chunk of three more, so five blocks are handed out in all and the
refill falls in the middle. The gate takes the refill in both write
modes, reads the image back off its synthetic disk, drives the list to
exhaustion by two routes -- the end-of-list zero and a chunk that comes
back empty on the far side of the superblock write -- and covers the
bad-block skip and free()'s spill of a full cache into the block being
freed. Against sys/kern/ufs_alloc.c with the flag and the stamp applied
to the in-core superblock rather than to the image, 4 of 101 checks
fail in each shape: the in-core fs_time advances at a write that
flushes no inode, and both exhaustion routes that pass through a clean
superblock return with the filesystem marked clean. The gate runs in
the portable shape and in PICO's.

The refusal at exhaustion runs with the caller's inode locked, so the gate
requires `ENOSPC` without a sleep, and one report on the console and one on
the terminal however often the refusal repeats inside a second, with the
next second reporting again. `check-balloc-mutants` rejects a refusal that
sleeps, a report for every refusal and a report that misses the following
second, each at the assertion named for it.

A third gate in the same directory, itrunc_order_test, holds the order of
`itrunc()` in `sys/kern/ufs_inode.c`: the shortened inode is written to
the device before the first block is freed. The kernel source compiles at
the target's width in PICO's shape with `free()` of `ufs_alloc.c` renamed,
so each release lands in an event log beside every buffer write over a RAM
block store. After a reset that falls between the two, the on-disk inode
must name only blocks the truncation keeps, so the gate requires a
synchronous inode-block write ahead of the first free, a dinode in that
write that carries the new size and none of the freed addresses, and
exactly one inode-block write per truncation (the cost of the ordering).
The cases truncate direct and single-indirect files to zero and to a block
boundary, on a synchronous and an `MNT_ASYNC` mount, entering with clean
inode flags, which `iupdat()` answers with an early return. A truncation
that keeps one entry of the indirect block requires that block's cleared
copy written synchronously before the first free, and one that ends inside
a block requires the rest of that block zeroed in the cache. The fixture
keeps the device and the buffer cache as separate images, and three cases
fail a write: when the inode write or the write of a kept indirect block
fails, the truncation reports the error and frees nothing, the device keeps
what it held, and after a failed inode write the inode in core stays
shortened and dirty, so the blocks stay allocated for fsck and none comes
under two owners; after a failed write of a kept indirect block a delayed
copy of the cleared block stays in the cache, so a file that grows again maps only the entries up to its end. Two cases enter with an empty file
whose inode names a single or a double indirect block, the state an
extending write leaves when `bmap()` publishes the indirect block and then
fails to allocate the block below it: the truncation to zero that
`irele()` runs before `ifree()` must free that block after the inode
write, since `ialloc()` clears the addresses of a reused inode. Two more
enter with a character and a block device, whose first address holds the
device number: the truncation frees nothing and keeps the number. Ten
mutants of `itrunc_order_mutate.py` are rejected through the gate's own
verdict: `inode-after-frees` restores the source as
it stood before the change, `flags-not-marked` and `inode-write-delayed`
each remove the synchronous inode write ahead of the frees,
`second-write-kept` repeats the inode write after the frees,
`write-error-ignored` and `indirect-error-ignored` free blocks after a
failed write, `indirect-write-async` writes a kept indirect block behind
the frees, `indirect-not-requeued` drops the cleared copy after the failed write, `empty-returns-early` returns from an empty file before the
release path, and `device-released` frees a device inode's number.
`check-itrunc-order-mutants` runs them.

The fifth file, `sys/kern/subr_prf.c`, uses the compiler's variadic argument
interface. The ILP32 fixture exercises mixed integer, pointer, and long
arguments, field widths, output routing, and panic formatting at the target's
integer and pointer widths. A second executable enables the log buffer and
checks console replay, log-reader suppression and priority formatting. A
mutant that drops console replay must fail the same fixture. `uprintf()` is
called with inode locks and cache buffers held, so over the production
`ttycheckoutq()` of `sys/kern/tty.c` it must return without a sleep from a
queue one character past the admitted length and drop the message, and print
at that length; a mutant that waits for the queue must fail there first. `tprintf()`
with no terminal must write to the terminal `cntty()` names and, with none,
to no terminal; the routine that fell back to the redirector's idle
`cnttys` slot fails the gate.

The binary this builds is ordinary 32-bit userspace. It is not a container,
a virtual machine or a second operating system, and it runs without one: what the
gate wants from the platform is the target's data widths, and an x86-64 kernel
runs an i386 binary directly. That is the same reason bin/sh's conformance
tier builds 32-bit, and the two share a CI job because they share the
`gcc-multilib` requirement.

Two paths that sound equivalent are not. GitHub's own runner ships
`linux-arm` (32-bit Arm) and no `linux-386`, so a genuinely 32-bit x86
worker would have to be driven from a supported controller or run a
different agent altogether; and a 32-bit Arm worker would give ILP32 at the
cost of hardware to maintain, for a property `-m32` already provides
exactly. Neither buys fidelity this gate lacks.

The sixth file is sys/kern/ufs_fio.c. `ufs_explicit_time_test` links
`ufs_setattr()` from that source and proves at the target's width that
`MNT_NOATIME` leaves an explicit atime request, a combined atime and mtime
request, the no-timestamp case, and a read-only refusal distinct. A generated
copy restores the inherited atime guard and must fail the same assertions.
The test also holds the unsigned reading of a stored time: requests of
2415919104 and 4294967294 reach `iupdat()` unchanged, and the count
4294967295, which is `VNOVAL`, leaves its time alone, so it is the one count no
file can be given (`lib/libc/gen/time64.h` refuses it before the call). A
second generated copy reads the unset test as signed, which treats every time
after January 2038 as unset, and must fail those assertions. The kernel of the
parent revision passes the same assertions, so they record the behavior
without a repair.

`readlink_test` compiles the extracted production `readlink()` body at ILP32
against controlled lookup and I/O stubs. It checks missing paths, non-symbolic
inodes, negative lengths, invalid destination spans, successful short reads,
I/O failure, inode release and return-value publication. One mutant publishes
a return value on the non-symbolic-inode error; another removes complete-span
admission. Each must fail at the assertion that names its restored defect.

The seventh file is `sys/kern/subr_capacity.c`. `capacity_test` supplies the
RP2040 compact table shapes and linker-sized `u`/`u0` symbols at ILP32, then
executes all five occupancy predicates, monotonic peaks and minimum-free
values, attributed failure counters, invalid metric kinds, stack paint
boundaries and latched saturation. Seven one-defect source copies substitute a
runnable-only process predicate, inode reference total, clist object-size
divisor, any-buffer-flag predicate, decreasing peak, inverted saturation
condition and an unchecked metric kind. Each mutant must return the fixture's
assertion-failure status. The gate establishes the
counter mechanism and target-width layouts; the capacity corpus and retained
hardware receipts decide whether a compiled limit can change.

`buffer_busy_test` links the production `sys/kern/ufs_bio.c` and
`subr_capacity.c` at ILP32 in the RP2040 shape, four buffers and the linear
cache, over a RAM disk whose strategy routine records every write. Its
`sleep()` records the channel and runs a scripted release in place of the
process that would run meanwhile. With every buffer `B_BUSY`, `getnewbuf()`
counts one buffer capacity failure and one wait per sleep, sets `B_WANTED`
on the free-list head, and completes once `brelse()` wakes that channel; a
wakeup that frees nothing sends it back to sleep with a second failure. With
a delayed write on the free list it counts an eviction write, sends the
block to the device byte for byte, and neither sleeps nor counts a failure.
Delayed data written before the pressure reaches the device through
`bflush()` afterwards, and the occupancy returns to zero with the peak and
failures latched. Four one-defect source copies drop the capacity note on
the all-busy path, add it to the eviction path, drop the free-list wakeup
in `brelse()` and drop the eviction write; each must fail the check named
for it. This is the `buffer-all-busy` case of
tests/rp2040/capacity-corpus.json. `buffer_busy_test_diagnostic` runs the
same scenarios over a DIAGNOSTIC `ufs_bio.c` and one more: a new block, a
cache hit and an evicted buffer each leave the proc slot of the process that
took it in `buf_holder[]`; a `buf_hold()` that omits the record must fail
the first of these checks first.

### Kernel sources on the host

`check-kernel` compiles a file from sys/kern unchanged and links it
against the harness in tests/kernel, so the gate measures the code the
board runs instead of a second copy of its algorithm. `check-swapram-evac`
links kernel sources the same way. Three properties of the tree decide the
shape of the harness, and a new gate that ignores any of them fails in a
way that looks like a bug in the kernel:

- sys/sys/types.h reads `typedef u_int size_t`, so a kernel source sees a
  32-bit size_t where a host source sees a wider one. hostkern.h therefore stays free of system headers and of every type name the kernel uses, and
  hostkern_kern.c is the only translation unit that includes both sides.
  A gate that reached `<stddef.h>` before `<sys/param.h>` would hand
  `malloc3()` an array of one width and get two of its three addresses
  written into the first element.
- A host binary links libc, which owns `printf`, `malloc` and `mfree`. The
  Makefile moves those names aside for the kernel source; hostkern_kern.c
  compiles with the same renames and includes both headers, so a signature
  that drifts from sys/systm.h becomes a conflicting declaration.
- sys/param.h reaches the port's headers as `<machine/*.h>`, a name
  config(8) makes in the kernel build directory. This tier has to run in an
  unconfigured tree, so its Makefile generates one forwarding header per
  port header instead.
- The port's interrupt primitives are ARM inline assembly no host assembler
  accepts. The generated `<machine/intr.h>` includes the port's header for
  its constants and then hostintr.h, which redefines the six spl macros; the
  port's own inline functions survive as static inlines nothing calls, so no
  assembly is emitted. The stand-in counts the level rather than discarding
  it, which turns "this routine lowered priority again" into something a
  gate states rather than a property of the shim.

A kernel source compiles here under `-Wall -Werror`, the set
sys/arch/rp2040/conf builds the kernel with, while the gate's own sources
take `-Wall -Wextra -Werror`. A gate that rejected code the production
build accepts would fail for something that ships, which is also why the
tier carries two suppressions that apply to no other tree: clang rejects
sys/kern's old-style function definitions, which the arm-none-eabi gcc the
kernel is built with accepts, and it checks the operand widths of the
port's PRIMASK inline assembly even where hostintr.h has redefined every
macro that would call it.

`panic()` returns control to the harness inside `HK_EXPECT_PANIC`, which
is what lets a gate assert on the defensive checks rather than only on the
paths that return. Outside one it prints and exits, so an unexpected panic
fails the gate rather than unwinding into unrelated code.

### Storage transfer and persistent-image recovery

`check-storage-recovery` runs in the Linux host tier. It compiles
the production imported v7fs core, formatter and descriptor backend with
`STATIC_BUFFER`, `NDEBUG`, `V7FS_EI`, undefined-behavior instrumentation and
warnings as errors. A test-only bridge replaces the descriptor backend's
read/write/seek system calls with typed transfer callbacks. The exported
image contains the modeled persistent bytes independently of cached v7fs
structures. Every armed injection must activate exactly once. The hook header
loads host declarations before replacing call names, so fortified libc aliases
cannot route a descriptor read around the injection boundary. Backend cases
run with both default host flags and explicit `_FORTIFY_SOURCE=3`. Python-loaded
Clang libraries link the shared sanitizer runtime and record its compiler-selected
library directory as a loader search path; GCC retains its driver-managed linkage.
Runtime-resolution calibration covers target-directory and architecture-suffix
Linux layouts, macOS dynamic libraries, and rejection of a missing runtime.
The compiler resolves the shared library with `-print-file-name`; its reported
`--print-runtime-dir` need not name an installed directory.

The interface records sequence, layer, operation kind, address domain,
offset, length, phase, transferred bytes and result. Calibrations exercise
positive short transfers, errors before and after transfer, a second error
during compensation, and an interrupted prefix whose bytes freeze before
later compensation. Checked unit conversions and one- through four-byte
test codecs cover endpoints and all 512 alignment residues. Those codecs
belong to the test interface; their checks do not establish every production
codec's admitted value range.

The independent reader shares neither allocator helpers nor codec functions
with production. It checks all direct and indirect ownership trees, the
free-list partition, inode counts/cache entries, directory reachability,
parent entries, link counts and bounds for the exercised image range. Seven
corrupted-image controls require their specific invariant failures. Fresh
production images pass in both byte orders. A formatter that caches inode
numbers beyond its inode table fails the positive image check.

Semantic comparisons also include permission bits, owners/groups, all inode
addresses and timestamps. A calibrated attribute-change control distinguishes
valid images whose metadata differs from the required compensated state.

The compensation matrix exercises ordinary write failures before transfer
and after a complete transfer, in both byte orders, for regular-file and
directory creation at full 1-, 10- and 138-block parents. Fresh-image checks
and continued allocation follow compensation. A hard-link matrix requires
reported errors and restored namespace/link counts. The matrix rejects the
helper that ignores its final inode-writeback error. Persistent compensation
failure remains a separate inspection/repair boundary. These host models
establish neither electrical persistence nor crash atomicity; the existing
`check-v7fs-core` independently retains its address/undefined sanitizer and
historical-reversal coverage.

The nonreplacement cross-parent directory rename matrix injects errors at
every control write using all byte prefixes from zero through the complete
transfer in both byte orders. Successful compensation must preserve the old
namespace, inode attributes, sizes, link counts and free totals; a fresh mount
must support continued allocation. Directory-entry ordering is outside this
semantic identity. The same complete prefix set freezes interruption images and
classify them as old, new, other valid or invalid through the independent
reader. Two fresh mounts must leave the frozen bytes unchanged; a successful mount stops short of a repair claim. Every observed compensation write after a
full-transfer error also receives a second fail-before-transfer injection,
which must activate and return an error. The reader classifies these states
for inspection without requiring successful restoration after two failures.

The replacement directory rename test retains the displaced zero-link inode
until the test caller contracts its data and deallocates it. The independent
reader rejects the intermediate unreachable inode and accepts the reclaimed
image, including its free-block and free-inode totals. Both byte orders reject
linked-inode release and repeated release and support continued allocation.
Errors after zero-byte and complete transfers at each rename-helper write
require restored namespace, inode metadata and free totals. Reclamation-write
failures remain outside this test's recovery coverage.

`check-storage-recovery-prefix` enumerates every byte prefix, including zero
and complete transfer, at every selected creation write. The default selects
both byte orders and full 1-, 10- and 138-block parents. The Linux firmware
job explicitly selects `STORAGE_PREFIX_PARENT_BLOCKS=1`; its receipt covers
only that parent size. Ordinary reported errors require restored semantic
state after successful compensation. Interrupted images receive separate
old/new/other/rejected dispositions; expected intermediate images characterize
the format's repair boundary instead of establishing atomic recovery.

`check-storage-recovery-models` runs in both host tiers. Default two-slot undo,
redo and immutable-delta publication models consume transactions generated by
the production V7 core. Complete transaction/recovery byte-prefix cuts,
acknowledged-predecessor preservation, repeated recovery, stale generations,
wrong identities, damaged committed records, capacity exhaustion and premature
publication calibrate their bounded claims. A Dhara replay bridge checks
resumed payloads and unrelated sentinels, rejects wrong expected bytes and
demonstrates lost unsynchronized updates. The comparison records software
program/erase equivalents and checkpoints for one full-map workload. Its
ordered-prefix/publication-byte assumptions, finite capacity, host memory and
unmeasured target/hardware requirements keep production admission open.

The assertion host gate also runs its positive and false-compiler-success
controls with `PYTHONOPTIMIZE=1`. Explicit verdict checks keep diagnostic,
termination and negative-control requirements active under Python optimization.

### Repository review coverage

`check-repository-coverage` runs in the host tier owned by the Linux
firmware job. It validates the fixed Git tree in
`tools/audit/repository-coverage.json`, assigning each tracked path exactly
once to a component and artifact class with its original blob and mode.
The C17 source denominator and test execution inventory retain separate
purposes and pinned input identities. The checkout needs the baseline Git
objects; the host-tier CI job fetches complete history.

Fifteen real-Git fixtures calibrate missing, duplicate and unexpected paths,
changed blobs, stale inputs, unresolved component and witness references,
invalid classes and states, false review closure, incomplete review coverage,
altered witness bytes, missing next actions and attempted baseline overwrite.
A passing ordinary gate establishes classification and witness consistency.
`--require-reviewed` additionally requires a review witness for every
component. Each witness records the exact reviewed paths, method, failure
classes, source references, tests, findings and limitations. The validator
checks identity and structure; the reviewer establishes the analysis itself.
Pending and externally blocked reviews stay visible. A baseline pass
establishes coverage of that baseline; later changes require delta review.

## Cross tier

The declaration census also compiles the installed Issue 8 headers together
under each feature selector and time width. The DPUCP requirements ledger
supplies the header names, and the staged include tree supplies the files.
Each compiler witness records the included spellings, declaration types,
linker names and archive providers. A diagnostic fails this joint check.
Declarations exposed transitively still require review for shared ABI selection.
The census reads the ARM ELF startup object at `lib/crt0.o`, which the
cross-link command includes in each program. It checks four-byte writable
global storage for `environ` and `__progname`, then matches the startup
definitions against compiler linkage names in each joint Issue 8 view.
The receipt records the object digest and matches separately from archive
providers. Process startup and native a.out linkage require their own checks.

`check-libc-declaration-census` calibrates declaration discovery with Clang's
ARM C17 AST and an independently compiled object's undefined alias symbol.
Its fixtures reject invalid C, escaped dependencies, header traversal, missing
header/declaration/profile/archive witnesses, hidden provider gaps and an
automatic promotion of an unreviewed ABI row. It then scans every tracked
root-level header in `include/` separately and together, in default BSD, ISO,
Issue 7 and Issue 8 selector modes with each of the 32-bit and 64-bit time views.
The installed root-header set comes from the expanded include Makefile
selection and also receives its own combined-header parse. The union of those
observations preserves macro-dependent and source-only exposure differences.
Public C names and compiler linkage names remain separate; archive lookup uses
the latter. These selector labels establish the requested compiler inputs,
rather than namespace or standards conformance.

The same gate reads the staged `DESTDIR/usr/include` tree produced by
`logged-build`. It reconciles installed paths, content, and aliases against
the expanded include and readline installer selections. It records standalone
parses for every installed spelling and a combined attempt for the headers
that parse separately. A located header diagnostic records a rejected case
without declaration observations. Root-header rejections, compiler driver
failures, malformed compiler output, and unowned dependencies fail the gate.
Use the same `DESTDIR` for the build and the census.

The eleven ARM ELF archives owned by `lib/Makefile` supply the provider corpus.
The owner query excludes startup and native a.out libraries explicitly and
fails when the declared owner set changes. Matching providers, multiple
archive providers, kind mismatches and unprovided names retain distinct states
and next actions. Provider records retain symbol size, binding and mutable
storage observations; these properties stop short of a complete object layout.
Every shared ABI selection remains unreviewed. The gate
binds compiler/tool/header/dependency/archive hashes and retains compressed
ASTs and a JSON receipt under a unique `.build-logs` directory. Existing
receipts remain intact. Archive source provenance requires its separate clean
build receipt. Macro contracts, kernel/user ownership, exact signatures and
layouts, Smaller C, export selection, PIC size and runtime admission remain
separate obligations. Clang, bmake, ARM GNU binutils and caller-selected Python
with pyelftools are required. The Linux `firmware.yml` cross tier owns execution; the test-only `DECLARATION_CENSUS_NM` selects the symbol reader.

`check-libc-pic-replay` calibrates `tools/libc_pic_replay.py` with real
ARM compiler captures, a writable-state GOT relocation, and generated assembly
supplied through retained standard input. The ARM object check requires the shared
strtod member to import the narrow-string conversion core and the static member
to provide its conversion locally. Replay controls reject stale source,
missing/ambiguous/failed captures, wrong compiler/dependency/snapshot identities,
response operands, escaped source/dependency/output paths, changed retained input,
unknown capture versions, unreviewed options, compiler failure and
capture/snapshot/archive/source/dependency changes during
replay. A failed replay publishes no success receipt. Repeated `-c` options keep
their compiler meaning; one captured output owns each replayed object.
The caller selects `PYTHON`; ARM GCC/binutils, Git and pyelftools are required.
The root gate derives `LIBC_PIC_CC`, `LIBC_PIC_AR` and `LIBC_PIC_READELF`
from the target prefix. Both firmware cross tiers own the calibration.

The full replay accepts `--root`, `--records`, `--snapshot`, `--archive`,
`--output`, and optional `--compiler`/`--ar`. Captures come from the opt-in
command recorder and one unchanged tracked-source snapshot. Each actual archive
member matches a successful compile by name and byte identity. Source operands,
dependencies, tool bytes and retained standard input validate before execution;
unclassified compiler options reject. Output occupies a fresh directory below
the selected root's `.build-logs`; static products remain unchanged. Replay adds
the shared-library define and r9 PIC flags, checks every resulting ARM object,
and retains member hashes plus the PIC archive and receipt. Source, verifier,
capture, tool and archive identities remain unchanged across the operation.
This evidence establishes compiler acceptance and member identity. Final linking,
ABI root selection, flash admission, state relocation and execution require
their separate witnesses. The research envelope retains revision-specific sizes.

`check-libc-shared-closure` calibrates `tools/libc_shared_closure.py` against
compiler-produced ARM ELF32 archives. Its controls cover explicit dormant API
roots, transitive and cyclic dependencies, weak imports, strong/weak provider
ownership, function/object kinds, COMMON storage, invalid member names, duplicate
and case-alias members, thin archives and duplicate contract fields. COMDAT
controls verify whole-group contents and relocation identities, exclusive
ownership in both directions, rejection of incoming local and section-index
references, and distinct code/state targets. GNU `ld -r` supplies the independent
coalesced-size oracle; production shared syscall wrappers supply a caller
witness. Ordinary duplicate providers remain rejected. Gross member-section
sums and coalesced group-section sums are reported separately. The gate
requires the caller-selected `PYTHON` with `pyelftools` and ARM GNU GCC/binutils;
`SHARED_CLOSURE_CC` and `SHARED_CLOSURE_AR` select direct test invocations, while
the root gate derives both from the target compiler prefix. The Linux `firmware.yml` cross tier owns execution. The checker emits JSON on success and
a nonzero status with a diagnostic on rejection. Input-section sums establish
archive costs; final PIC size, signatures, ABI eligibility and runtime behavior
remain separate checks. The [closure record](../../../../docs/research/xip-shared-libc/export-closure/README.md)
defines the contract, replay commands and screening evidence.

`check-hsx-decoder` also routes stream-loop calls through a test adapter that
checks the contiguous history-ring suffix before the production decoder writes.
Eight deterministic streams of 513 through 520 literals exercise this boundary
before image-dependent cases. The ring-overrun mutant requires exit 1 and the
named caller-contract diagnostic; output and CRC agreement alone can preserve
an invalid write into consumed staging bytes. The
[ring-call record](../../../../docs/research/hsx-ring-call-contract.md) owns the
counterexample and replay. Production decoder code remains unchanged.

`check-warning-policy-cross` checks shared target warning enforcement and
both kernels' `-Wall -Wextra -Werror` behavior as described above.

| gate | proves |
| --- | --- |
| `check-sh-heap-boundary` | the linked target shell's disassembly `bin/sh/sh.dis` stays free of `malloc`, `calloc`, `realloc`, `free`, `getwd`, `getcwd`, `opendir`, `readdir` or `closedir`, so libc never establishes a second heap over the break that `alloc()` and the stack arena own; a self-test rejects a fixture holding `malloc` and `getwd` and accepts one holding only shell allocator symbols. It establishes the link closure, not runtime heap behavior |
| `check-control-char-contracts` | Cribbage and tip compile their exact control-character consumers for Cortex-M0+; source assertions bind redraw, bell, exit, both suspend modes, literal-next and raise to distinct bytes, rejecting the inherited macros that collapsed the Cribbage actions to control-X and every tip action to control-C |
| `check-divider` | no linked kernel reaches the SIO divider registers outside `divider_save` and `divider_restore` (syscall.c), the process-state save and restore that `--admit-function` names, and each admitted function makes a divider access in every kernel or the gate fails (the `divider_admitted` fixture of tests/rp2040/divider_ownership holds both directions); the ELF and the dependency files are scanned, the source scan skipping the admitted definitions and nothing else (`source_admitted.c`), whose comments are stripped before the scan so a file may say which registers the boot ROM writes without being read as writing them |
| `check-core1-image` | `tools/verify_rp2040_core1_image.py` on linked fixtures and then on every built kernel. From core 1's three entry functions the verifier follows each direct call and requires every function reached, every branch target and every call target to lie in SRAM, no literal-pool word to be an address in the execute-in-place window, no `svc`, `bkpt` or `udf`, and the ring consumer's handler call to be the only indirect one. The clean fixture passes; fixtures with a call into flash, a flash literal, a second indirect call and a trap each fail with exit 1 naming that defect, and an image with no entry symbol is reported, and refused under `--require-image`. At least one built kernel must carry a core 1 image. A source check then requires every `exit_xip()` call under `sys/arch/rp2040` to lie between a `watchdog_site()` declaration and its clearing call, and a copy of `flash.c` with one declaration removed has to fail it. It establishes placement in the linked image without executing code |
| `check-xip-off-image` | `tools/verify_rp2040_xip_off_image.py` on linked fixtures and then on the six `MACHINE_KERNEL_CONFIGS` kernels, `PICOCALC_SD`, `PICOCALC_SD_DIAG` and `PICO_UART_XIP`. The entries are the `.ramfunc` function symbols, keyed by address, with linker veneers, known by their instructions, judged at the calls that reach them. An entry that takes execute-in-place down, by its own `flrom` call or a callee's, starts with it on and has to return with it on along every path; a function reached from another takes that caller's state, registers and outgoing stack words; an entry that does not take it down is walked with it off as well. The walk interprets Thumb-1 code, holding for each register and stack word the set of what it may be; paths join by union, arithmetic on a flash address with an unknown operand stays flash-derived, and a recursive call is taken to return either way. It rejects, each under its own name: a branch or call into `0x10000000-0x1fffffff` with execute-in-place off; a load, store or `flash_range_program` argument that may reach that window then, outside the register blocks at `0x14000000` and `0x18000000`; a return to flash with it off; a write to `pc` that no named rule resolves (`flrom` slot, copied second stage, flash reset hook, core 1 ring handler; `--sites` prints each with its source line); a store into `flrom`; a `__gnu_thumb1_case_*` call; `svc`, `bkpt` and `udf` in the window; an operation on constants it does not compute; code no function symbol covers; a call to an address where a function does not start, or one outside SRAM, ROM and flash; and execution past a function's end. The clean fixture passes and 35 defect fixtures each fail with one finding of the expected name; images without a `.ramfunc` function, with a stack depth that differs between paths or with an unknown stack pointer exit 2. An access through a pointer whose value the walk cannot compute is admitted and enumerated. `tests/rp2040/xip_off_image/sites.tsv` pins the `--sites` list of each kernel, as function and instruction text for gcc 13 and gcc 16; a site that appears or disappears fails the gate, as does a kernel or compiler without rows, and three fixture comparisons check those verdicts. The unjudged accesses listed today: in `PICO`, `PICO_DIAG`, `PICO_UART` and `PICO_UART_XIP`, two copies in `cring_put`, three loads in `core1_op`, one load in `core1_main` and two byte accesses through the frame pointer in `flash_cmd`; in the five PicoCalc kernels, three buffer accesses in `psram_frame` and the two in `flash_cmd`. When the list changes, check by hand that every value the pointer can take is in SRAM or is a peripheral register, then rewrite the rows with `--update-pin`. Also unchecked: values carried through memory other than the stack, registers r4 to r11 across a call and the words `push` saved, a write through an unknown pointer into a frame whose address has not been in a register, interrupts and faults taken while XIP is off, what the boot ROM routines do, and the copied second stage, reset hook and ring handler rules, which admit a call by the name of the calling function. It does not execute code, so emulation with the window unmapped and a board run stay separate evidence. The tree does not build an LTO image for it to read |
| `check-kernel-flash-ftl` | `tools/check_kernel_flash_ftl.py` reads the `nm` listing of the six `MACHINE_KERNEL_CONFIGS` kernels, `PICOCALC_SD` and `PICOCALC_SD_DIAG`: a kernel whose Config has `options FLASH_ROOT_FTL` defines `dhara_map_init`, and one without it has zero symbols that name `dhara_`; an empty listing exits 2. Its self-test covers both directions on synthetic listings, and the gate presents the linked PICO kernel under the PICOCALC_SD Config and requires exit 1. It reads symbols and does not execute the kernel; `check-cross-kernel` runs it |
| `check-rp2040-shutdown-cross` | the source control binds `rp2040_shutdown_sync()` to the no-sync, reentry and initialized-buffer guards before final reset handling. In each production Cortex-M0+ object, the control-flow verifier finds a reachable helper call before the unique final interrupt mask, requires every route from that call's return edge to reach the mask before an exit or cycle, and rejects helper reachability after the mask. The helper object requires every route to mask interrupts before `sync()` and every post-delay route to reach the final recount. Forward, backward, guard-exit, return, direct-program-counter-write, loop, invalid-target, post-mask-call, missing-call, duplicate-call, mask-after-sync, mask-bypass, missing-recount, recount-bypass and unparsed gaps after each ordered event calibrate the verdict. The verifier models each call as returning to its next contiguous decoded instruction. The gate proves source and compiled ordering on those returning paths, not device completion or physical persistence. |
| `check-swapram` | vm_swap.o, exec_hsaout.o and kern_sysctl.o agree with each kernel's Config on the SwapRAM tier and pool size |
| `check-cache-footprint` | the name, buffer and inode caches' ABI and chain invariants, the exec argument spool over modeled SwapRAM, raw swap and buffers (including the swap cursor's rotation, publication and wrap), and the evacuation model; the linked symbol sizes of each kernel against its mount layout (`tools/verify_rp2040_cache_footprint.sh --layout`): `single` for the PICO kernels (`NMOUNT=1` with `SINGLE_UFS_ROOT`, mount 0x410 and inode 0x7e0 bytes) and `multi --mounts 3` for the PICOCALC, PICOCALC_LEAN and PICOCALC_LEAN_DIAG kernels (`NMOUNT=3` without it, mount 0xe58 and inode 0x8a0 bytes; `--mounts 2` is mount 0x990 bytes and no production kernel carries it now), where each layout must also reject the other family's kernel (PICO as `multi`, with either mount count, and each PicoCalc kernel as `single`) and each PicoCalc kernel the two-mount count, and `--layout single` with any `--mounts` value exits 2 (the gate requires 2 for `--mounts 1` and `--mounts 3`) |
| `check-exec-spool` | `exec_save_args` reads argument and environment vectors and strings through `copyin`, returns `EFAULT` for rejected vectors or strings and for a replay-time copy failure, and releases any spool reservation after that failure. Valid raw and interpreted argument ordering, `NCARGS`, the real `sys/kern/subr_rmap.c` reservation, modeled SwapRAM, flash buffers and cleanup remain covered. The host `copyin` seam models rejected addresses; the RP2040 kernel build compiles the production caller against the target `copyin`. |
| `check-ufs-prototypes` | every UFS function the kernel links has a prototype |
| `check-c17-kernel-inventory` | `tools/c17/kernel-ledger.txt` equals the union of two K&R oracles over `sys/kern/*.c` and `sys/sys/*.h`: `kr_scan.py`, which reads every conditional branch, and the cross compiler's `-Wold-style-definition`/`-Wstrict-prototypes` diagnostics with the evaluated PICO and PICO_UART flags, which see active code only. A compiler finding the scan lacks fails as a calibration gap. `kr_scan_test.py` first requires the scan to report exactly the marked lines of `tools/c17/fixtures/kr_shapes.c` (identifier lists, empty lists, `__unused` and `__attribute__` in declaration lists, pointer returns, a definition after `#endif`, an inactive branch, unprototyped function pointers), keeps the host compiler inside those marks, and rejects an attribute-blind scan, a scan without declaration lists and a reconciliation handed a finding the scan lacks. Rows marked `scan` are inactive code or files neither configuration compiles; the ledger counts interfaces, not defects |
| `check-c17-source-denominator` | The canonical JSON ledger and Git contain identical sorted sets of tracked `.c` and `.h` paths. Each excluded archive or guest row has an exact SHA-256 entry in the quarantine manifest. Nine synthetic mutations reject a missing or duplicate row, unknown class, missing field, path traversal, accepted row without evidence, accepted state with an unreviewed class or scope, changed quarantine bytes and a closure claim with an unreviewed row. The ordinary pass establishes finite source accounting only; `--closure` separately rejects unreviewed and migration-open rows |
| `check-capacity-corpus` | The 24-case capacity registry binds each active value to the RP2040 production header; requires unique identifiers, existing fixtures, identified retained receipts, valid execution classes, acyclic dependencies and board plus Renode declarations for every admission obligation; and keeps allocator exhaustion separate from counter attribution. Twelve mutations reject an omitted row, duplicate key, stale fixture, invalid execution class, unadmitted reduction, production-value drift, omitted allocator exhaustion, a missing receipt, an open deciding dependency, a hardware dependency without a retained receipt, a dependency cycle and a Renode clist case without its bound. The Renode class declares a bound in place of exhaustion for `NCLIST` and `NBUF` (`CLASS_OBLIGATIONS`): the emulated image has one live terminal, which `sys/kern/tty.c` asserts fits the pool, and its workload never makes `getblk()` wait. A `reduce-approved` row requires retained board and Renode receipts for every resource obligation and completed transitive dependencies. A pass establishes the declared corpus and retained decisions, not completion of open hardware cases |
| `check-user-window-contract` | `USER_DATA_SIZE` in `machparam.h` is the one source of the user-window bound: `MAXMEM` and `USER_DATA_START` there, `USER_TOP` and `USER_WINDOW_MAX` in `sys/sys/systm.h`, the `USERRAM` and `RAM` regions of `conf/RP2040.ld`, the two user regions of `mpu.c`, and the window each host fixture models (the exec admission and surrounding-contract tests, the user-copy and rwuio tests, the qemu a.out loader and the user-copy model) must state the same bound. Twelve mutations reject a production macro or `MAXMEM` that grants bytes past the window, a short linker or MPU window, a kernel RAM origin off the window end, and each fixture keeping the 144 KiB bound. A pass establishes source agreement, not run-time behavior |
| `check-swapram-link-verifier` | `tools/verify_rp2040_swapram_link.sh` runs over synthetic `nm -S` and `objdump -r` listings. A 16-KiB SwapRAM kernel and a kernel without SwapRAM pass; thirteen mutations fail, each with the diagnostic naming its defect: an unaligned pool, a pool before `_ebss`, above or below kernel RAM or of the wrong size, an absent `_ebss` or kernel RAM bound, an unlinked tier entry, a missing `vm_swap.o` relocation, a moved codec workspace, an oversized compact table, a retired epoch symbol, and tier symbols in a kernel without SwapRAM. A pass establishes the verifier's verdicts, not any linked kernel's layout |
| `check-kernel-printf-formats` | every literal format passed to `printf()`, `uprintf()`, `tprintf()`, `log()` or the `DEBUG`/`DEBUG1`..`DEBUG9` wrappers (which expand to `printf()` under `GLOBAL_DEBUG`) in the sources of the PICO, PICO_DIAG, PICO_UART, PICOCALC, PICOCALC_LEAN and PICOCALC_LEAN_DIAG kernels uses only `%[-+#0]*(digits\|*)?(.(digits\|*))?(l?[douxX]\|[cps])` or `%%` after escape decoding, the conversions where `prf()` and GCC's `format(printf)` checking agree, and every such call's format is a literal. The `sys/sys/systm.h` attributes make GCC and Clang reject type mismatches and `prf()`'s `%D` in the kernel build; this check closes the conversions they accept but `prf()` lacks or reads differently (`%i`, floating, `hh`/`h`/`ll`/`j`/`z`/`t`, `%n`, and `%b`, which they read as C23's one-argument binary conversion). `kernel_format_check_test.py` requires exactly the marked calls of `tools/c17/fixtures/kernel_formats.c` to be reported and rejects a checker accepting every conversion and one accepting non-literal formats |
| `check-hsaout` | the packed a.out container against header and stream corruption, truncation and forged lengths, over every image in the distribution tree |
| `check-hsx-decoder` | the port's heatshrink decoder (`rp2040/hsx_decoder.c` with the loop in `hsx_stream.c`) against the vendored `heatshrink_decoder.c` built with dynamic allocation, on a 9-bit window and lookahead 3 through 8. Two interfaces are compared with the loops that ran on the vendored decoder: `hsx_expand` (exec: every byte consumed, exactly the promised length, no token past it, into a buffer and into the discard path) on status, bytes and CRC-32, and `hsx_dec_run` (swap: decode up to a length) on the byte count and bytes, in one call and with the input cut and the output taken in random pieces through the linear and the ring conventions. Inputs are the three streams of every OMAGIC a.out under the distribution tree, random data of 34 sizes and 11 compressibility classes packed by the vendored encoder, every truncation point of six streams, every single-bit flip of five streams plus random multi-byte damage and noise, and hand-assembled streams with back-references at every distance and length including distances before the first byte; each damaged stream is tried at the length the vendored decoder yields and at that length minus one, plus one and halved. The stream and the destination sit against protected pages on alternating sides, so a read past the input or a write outside the destination faults. `hsx_decoder_mutants.py` then rewrites 35 fragments of the decoder and stream loop (bit-reader refill, token fields, distance and length, window wrap, history before the first byte, end-of-input boundaries, chunk and ring handling) and requires the comparison to fail on each; the unmodified build must pass first. Host execution only; the Thumb-1 cost is read from the emulation harness in `docs/research/rp2040-second-core-emulation/` when that branch lands, and is emulation, not a board measurement |
| `check-elf2aout` | tools/elf2aout over the layouts the ARM linker produces: seven section combinations, four rejection controls, an overwrite shorter than the file it replaces, symbol conversion, the multicall BSS overlay with its object rejection, and the overlay's rebuild freshness. It assembles and links its own fixtures with the cross toolchain and reads lib/elf32-arm.ld, so `tools` and the toolchain are the whole prerequisite and it passes on a bare checkout |
| `check-libc-assert` | host C17 compilation and execution of the tree's assertion header and failure routine: expression contexts, enabled and disabled side effects, both `NDEBUG` reinclusion orders, a diagnostic followed by `SIGABRT`, and `static_assert` at file and block scope in both `NDEBUG` states. A mutant that evaluates a disabled assertion must fail the side-effect check, a false `static_assert` must fail translation with its message, and a header without the macro must leave the contract test unbuildable. The host execution does not establish target or board behavior |
| `check-libc-err` | Strict C17 host subprocess tests compile production `lib/libc/gen/err.c` against the owning `include/err.h`, run all eight entries (`err`, `errx`, `warn`, `warnx`, `verr`, `verrx`, `vwarn`, `vwarnx`) with a formatted and a null message, and compare stderr text, saved `errno` text, exit status and return status, with integer, string and double arguments forwarded through a `va_list`. Six calibrating mutants must fail (an ignored exit status in `verr` and in `verrx`, a lost saved `errno`, a dropped `: ` separator, a dropped newline, and an old-style `vwarnx` definition), and the compiler must reject an old-style definition and a `verr` pointer with an incompatible `va_list` parameter. `check-libc-host-contracts` runs the same test through the `check-host` owner of `tests/libc_contracts`, so the nightly host tier covers it. The host test exercises the host ABI; `lib/libc/gen/Makefile` compiles `err.o` with `-Wstrict-prototypes -Wold-style-definition` in the target build, and target execution is a separate gate |
| `check-asprintf` (tests/libc_contracts) | `lib/libc/stdio/asprintf.c`, `vasprintf.c`, `dprintf.c` and `vdprintf.c` compiled from the tree under `db_` names with their `malloc`, `free`, `vsnprintf` and `write` calls routed to shims, at host width and, where the compiler runs ILP32 binaries, at `-m32`. It pins the formatted result and the `length + 1` request; `*strp` set to NULL and the errno on allocation failure, on a negative counted length (the report of a length above `INT_MAX`) and on a second pass that disagrees; a length of exactly `INT_MAX` reaching the allocation; freed buffers on every failure and after each write; short writes continued, a `write` error or `EINTR` returned at once with its errno, and a zero-byte write ended with `EIO`. Nine mutants of `vasprintf.c` and `vdprintf.c` must each fail first at a named check. The formatter is the host's `vsnprintf`, so the tree's `doprnt.c`, the target a.out libc and board execution stay outside this gate. `check-libc-host-contracts` runs it through the `check-host` owner of `tests/libc_contracts`. |
| `check-c17-headers` | host execution of the tree's `strtoull.c`, `strtoll.c` and `atoll.c` against the hosting C library as oracle (58,550 comparisons of value, end pointer and `errno` over every base, the values around each limit and each 16-bit limb carry, a generated corpus and fixed edge cases; two shapes are held to the tree's contract instead of the oracle, because hosting libraries differ where C17 gives one answer or none: `0x` without a hex digit and a `0b` prefix keep the zero alone under C17 7.22.1.4, where newlib leaves every byte unconsumed and a C23 library converts binary digits, and input without digits leaves `errno` untouched, where the BSD-derived libraries report `EINVAL`), of `aligned_alloc.c` over the tree's `malloc.c` on an arena the test owns (alignment, placement with every block live, `realloc`, a break that holds once settled, and whole-arena coalescence after the last `free`), of `imaxdiv.c` against the compiler's `/` and `%` over 41,763 operand pairs with `imaxabs.c`, `strtoimax.c` and `strtoumax.c`, of the tree's `<ctype.h>` with `ctype_.c`, `isctype.c`, `isblank.c`, `tolower.c`, `toupper.c` and `isascii.c` under `db_` link names against the C locale written as byte ranges (14,971 checks: macro, parenthesized function and pointer for `EOF` and every `unsigned char` value, and one evaluation of an argument with a side effect over nine arguments per name), of `mblen.c`, `mbtowc.c`, `wctomb.c`, `mbstowcs.c` and `wcstombs.c` against the C-locale encoding derived from C17 7.22.7 and 7.22.8 (every byte value both ways, the limits, the terminating null and guard elements, the null-destination counts), of `wcstoimax.c` and `wcstoumax.c` against the tree's `strtoll` and `strtoull` on each narrow subject widened, over fixed edge cases and 20,000 generated subjects, with elements above 0xff whose low byte is a digit, sign, space or `x` held to ending the subject (122,554 checks in `wide_test.c`), and of `_Exit.c` in a process with a registered handler and a buffered stream. Sixteen mutants must fail: an overflow that is never reported, a negative limit without `LLONG_MIN`, a leaked lead-in block, an address rounded to half the alignment, a remainder that takes the denominator's sign, a division one quotient bit short, a `toupper` that subtracts the case offset from every value, an `isblank` without the tab, a table whose space is not printable, an `isalnum` macro that tests its argument twice, an `mbtowc` that widens the byte without `unsigned char`, a `wctomb` limited to `SCHAR_MAX`, a `wcstombs` without the range test, a wide scan that reads each element as `unsigned char`, a `wcstoimax` without `INTMAX_MIN`, and an `_Exit` that calls `exit`. The host run establishes the exercised source contracts at the host's width; `check-qemu` repeats the five tests on ARMv6-M |
| `check-libc-contracts` | the focused libc contract gates together, followed by the board libc's a.out contracts after a rebuild from clean |
| `check-libc-malloc` | lib/libc/gen/malloc.c, calloc.c and lib/libc/arm/sys/sbrk.c compiled from the tree over an sbrk() and _brk() the test owns, so exhaustion is a ceiling the test sets: a refused realloc() leaves the block allocated, shown by allocating again and requiring the result outside it; an oversized malloc(), calloc() or realloc() is ENOMEM before any arena call; calloc() rejects a product that wraps; growth into free neighbors and shrinking stay in place; a moved block frees its origin; 4000 mixed operations keep every live pattern; sbrk() returns -1 with brk's errno on refusal. The same binary runs at -m32 where the host can build it, which is the target's width. Against the allocator before the change the preservation phase fails and the oversized resize hangs, and sbrk.c before the change returns the old break on refusal |
| `check-libc-qsort` | lib/libc/gen/qsort.c compiled from the tree under another name: a sort of 48-byte records whose comparator sorts an array of ints before answering, which an implementation with file-scope record size and comparator finishes with the inner call's values; ordering against a reference at record sizes 1, 2, 4, 7 and 48 for counts from 0 to 300 around the insertion threshold; equal, sorted, reversed and three-key inputs; and size 0 or n under 2 as a no-op. Host width and -m32 |
| `check-libc-qsort-context` | Strict C17 context-last sorting across exhaustive small arrays, large patterns, record multiplicities and byte integrity, unaligned records, null context and nested context/ordinary calls. The 708,596-case matrix crosses the eight-record partition cutoff and runs against both the static members and the shared sorting core. Dropping the shared comparator context must produce the callback diagnostic. Five mutations reject lost context, reversed order, skipped sorting, shared state and record corruption. A separate 64-pattern work-count matrix rejects disabled partition budgets, omitted heap fallback and disabled counting. ARM execution also checks the real ls/directory-diff/uuq, atc/boggle/robots/wump and libtcl comparators and rejects unsigned ls reverse state. The host tier and required ILP32 inventory own native, available ILP32 and sanitizer execution; the libc QEMU tier executes the same production mechanism and controls as ARMv6-M. |
| `check-libc-qsort-context-cross` | Eight selector modes, standalone/repeated/reordered stdlib inclusion, exact Issue 8 callback types, opposite-visibility and incompatible-signature controls, strict C17 target objects and Smaller C declaration/assembly with a rejected syntax control. The cross tier owns execution. `check-libc-aout-contracts` separately rejects all twelve individually removed magnitude/string/lifecycle/sort/divider members from both native archives. |
| `check-libc-dbm-open` | The guarded ndbm header survives repeated strict-C17 inclusion, supplies `mode_t`, exposes the exact three-argument `dbm_open` type and rejects a two-argument caller. Production `dbm_open` executes 3,180 pathname, access-mode, allocation, descriptor, stat and extent cases at native and available ILP32 widths. Seven source mutations and a removed-guard mutation each fail at their named boundary. The host tier and required ILP32 inventory own those executions; the libc QEMU tier repeats the same production mechanism and controls as ARMv6-M. The gate establishes constructor admission and ownership, not record parsing, locking or physical-board behavior. See `docs/research/libc-dbm-open-admission.md`. |
| `check-libc-strtox` | strtol and strtoul compiled as strict C17 at host and ILP32 widths: unsigned-byte ctype arguments, invalid bases, incomplete hexadecimal prefixes, end pointers, overflow, deterministic portable-character-set cases and a host-libc differential for inputs that perform a conversion. Against the pre-change sources, 7 of 51 focused checks fail; the corrected sources pass all 51 checks at each width |
| `check-libc-printf` | the bounded string formatter contract at host and ILP32 widths; the host-width compile also rejects pointer narrowing in `%p` |
| `check-libc-absolute-value` | Strict C17 native, ILP32 and sanitizer execution of callable abs/labs providers: 131,088 defined-domain checks and two named sign-preservation mutants. Volatile function pointers and disabled built-ins prevent compiler substitution. The host tier and required execution inventory own these variants; the QEMU tier replays Thumb-1 code. The a.out gate rejects removal of either member from each archive; Smaller C runs t21_absolute.c. Cross header imports remain empty. Physical-board execution remains separate. See docs/research/libc-absolute-value-contracts.md. |
| `check-libc-integer-division` | Strict C17 native, ILP32 and sanitizer execution of callable div/ldiv/lldiv/llabs providers: 402,471 checks through volatile function pointers with built-ins disabled. The operand grid checks the three conditions that define truncating division (identity, remainder bound, remainder sign) without applying `/` or `%`; width limits and operands across the 32-bit word boundary carry literal results. Five named mutants (numerator as remainder in div and ldiv, floored div, quotient as remainder in lldiv, sign-preserving llabs) must each exit with their function's status and reason. The host tier and required execution inventory own these variants; the QEMU tier replays Thumb-1 code. The providers are in the cross ELF archive only, so no a.out omission control or Smaller C fixture applies. Physical-board execution remains separate. See docs/research/c17-library-closure.md. |
| `check-libc-c17-locale` | Strict C17 native, ILP32 and sanitizer execution of setlocale/localeconv/strcoll/strxfrm through volatile pointers: setlocale accepts exactly "C", "POSIX" and "" for every category and refuses six near-miss names and an unknown category; localeconv reports "." and the C17 7.11.2.1p3 empty strings and CHAR_MAX members; strcoll orders like strcmp over 256 byte-string pairs, high bytes included; strxfrm is a bounded identity that keeps every write within its size. Seven named mutants must each fail. The QEMU tier replays Thumb-1 code. See docs/research/c17-library-closure.md. |
| `check-libc-c17-strtof` | strtof over the correctly rounding core lib/libc/stdlib/strtofp.c: 23 stated inputs whose encoding is known from their binary value (infinities, NaNs with and without a character sequence, hexadecimal forms, ties and sticky bits, the float overflow threshold, and a decimal midpoint followed by 820 zeros with and without a final 1), then 200,000 inputs compared bit for bit, end pointer included, with the oracle's strtof: random decimal strings and decimal expansions of float midpoints cut to 9 to 25 digits. Results also enter a digest pinned from the glibc run; the QEMU Thumb-1 variant, whose newlib strtof rounds through double, is held to that digest unless the NetBSD oracle replaces newlib. Five mutants (no range error, decimal ties rounded down, digits past the kept 800 dropped, hexadecimal ties rounded up, INFINITY cut short) must each fail. Native, ILP32, sanitizer, clang and QEMU. |
| `check-libc-c17-time` | clock and timespec_get over the hosting getrusage and gettimeofday: clock advances under load within a bound, timespec_get refuses every base but TIME_UTC without writing, returns a tv_nsec that is a multiple of 1000 in range and a tv_sec within two seconds of time(). The fixture supplies getrusage readings (the driver renames the member's getrusage call to a function the fixture defines) and holds clock to its exact total, one tick below ULONG_MAX, (clock_t)-1 at ULONG_MAX, a product and a sum that overflow, and a failed getrusage. Five mutants must fail. Native, ILP32 and sanitizer only: the members reach system calls newlib's qemu support does not serve, so no target execution is claimed. |
| `check-libc-c17-math` | The C17 7.12 members of lib/libm (89 sources) renamed in their objects and compared with the hosting libm: rounding, ordering, scaling, nextafter, remainder/remquo and fma/fmaf bit-exactly over special values, all their pairs and xorshift-drawn encodings (5,256,483 checks in all); every double and float member over a table of infinities, NaNs, signed zeros, the smallest subnormal, domain boundaries and overflowing values, bit-exactly for the exact members and in class and to a relative bound for the others, with the C17 7.12.1 errno rule (NaN from non-NaN arguments is EDOM, infinity from finite arguments is ERANGE) checked on the tree's own results independently of the oracle; sinf, cosf and tanf over 20,000 magnitudes from 2**16 to 2**127; a link-level check that the fixture references every member (calibrated on a reference set missing one); exp2/expm1/log1p/log2/asinh/acosh/atanh/cbrt/tgamma within 32 ulps (4 for cbrt) and the float wrappers within 1 ulp of the hosting double function narrowed. Each oracle-dependent member's results also enter a digest that tests/libc_contracts/c17_math_digests.h pins from the glibc run; the QEMU Thumb-1 variant, whose newlib rounds fma twice and misses tgamma by tens of units, is held to those digests in place of newlib. Thirty-six mutants (tie rounding, truncation, sign stepping, subnormal scaling, quotient parity, fma sticky bits, limb placement, zero sign, fmaf double rounding, log1p, tgamma recurrence, cbrt iteration, acos sign, sqrt and log domain values, fmod and fmaf domain errors, powf, hypotf, tanf, atan2f, acosf and asinf stubs, expf, fdimf and nextafter overflow, lgamma of a subnormal, the large-argument reduction, sinf sign, powf and atan2f special cases) must each fail. Native, ILP32, sanitizer, clang and QEMU. Error bounds are measurements of this fixture's draws, not proofs. |
| `check-libc-c17-wide` | The 57 members of lib/libc/wchar: wide string functions against the hosting library over 20,000 generated string pairs, buffers compared whole with sentinels; conversions, mbsrtowcs/wcsrtombs stop rules and EILSEQ held to the one-byte encoding's stated values; wcstol/wcstoul/wcstoll/wcstoull against the hosting library across six bases and limit strings, with the bare 0x prefix held to C17 7.22.1.4; classification and case mapping against <ctype.h>; char16_t/char32_t conversions (585,969 checks). Twelve mutants must each fail. Native, ILP32, sanitizer, clang and QEMU, the last with a <uchar.h> stand-in for newlib. |
| `check-libc-c17-netbsd` | With `NETBSD_SRC` naming a src-netbsd checkout: NetBSD's libm, wide-string, gdtoa `strtof` and division members compiled against NetBSD's own headers for x86-64, i386 (SSE2) and Cortex-M0+ become the oracle of the math, wide and strtof families, and NetBSD's division members must pass the tree's integer-division fixture. Natively, ILP32 and under QEMU Thumb-1. Five NetBSD members that are wrong (`s_rint.c`, `s_rintf.c`, `s_logb.c`, `s_logbf.c`, `s_fma.c`) are withheld; each has a witness that fails once the defect stops reproducing, and each is substituted for the tree's member and must be rejected by name. The run prints the NetBSD revision. Outside every aggregate because no checkout travels with the tree; an unset `NETBSD_SRC` fails. NetBSD's locale-dependent members lack an oracle here. See docs/research/c17-library-closure.md. |
| `check-libc-byte-search` | Strict C17 production memmem/memchr execution under renamed symbols and disabled built-ins. Host, ILP32 and sanitizer variants execute 4,239,266 earliest-match/work cases and 263,427 byte-conversion/extent cases with protected pages. ARMv6-M QEMU excludes protected pages and executes 4,206,113/263,170 cases. Twelve controls cover the core, single/pair paths, filter extent, initial probe, next candidate, int conversion, signed reads, counting and the work bound. Forced filter omission passes the complete search matrix. The per-input budget is 2n+7m byte-comparison units, including preprocessing; the reported maximum is a measurement. Native archives reject omitted memmem/memchr; Smaller C executes t24_byte_search.c. Firmware/posix-sh owns host/inventory execution; check-qemu owns ARM execution. |
| `check-libc-byte-search-instructions` | The Linux qemu-tier owner separately runs Unicorn M-class functional instruction counting. Thirteen cases check the scalar result, read-only input and callee state, with at most baseline+96 instructions for the common corpus and one quarter of baseline for adversarial patterns. Four controls reject bypassed fast paths, the quadratic reference scan, wrong results and disabled counting. The reference sources come from cfe41205235bfc677e6fdf1a53a395aae2f6cb71; a full Git history is required. Dependencies are the production ARM GCC, Unicorn 2.0 or newer and pyelftools 0.29 or newer (Ubuntu packages python3-unicorn/python3-pyelftools, or install into the selected PYTHON environment). Compiler/module versions and source/image hashes enter fresh retained receipts. Instruction counts stop short of cycle, process-admission and physical-board timing claims. |
| `check-libc-printf-float` | the same formatter with `doprnt_float` linked: `%a` and `%A` exact digits, precision rounding to even with a carry into the exponent, the sign of a negative zero, and `%f` and `%e` |
| `check-libc-scanf` | the formatted input scanner's directive, boundary and malformed-input contract at host and ILP32 widths, plus an address-sanitizer run that is the only tier able to see a scratch overrun inside the scanner's own frame; the 64-bit integer member against the host C library's conversions at the same tiers, and the scanner linked without that member |
| `check-libc-rwmode` | the C17 7.21.5.3p7 mode switch on an r+ stream at host and ILP32 widths |
| `check-libc-syslog` | the bounded logfile and stderr record contract over the tree's string formatter |
| `check-libc-vis` | the legacy and bounded visual encoders compiled as strict C17 with signed input bytes: all 65,536 byte, flag and octal-lookahead combinations preserve the historical encoding; exact and short capacities, destination guards, an unchanged destination on ENOSPC, embedded NUL input and high-bit bytes pin the bounded contract |
| `check-libc-getgrent`, `check-libc-getgrent-cross` | the group-file record allocated on the first getgrent call (the `-cross` target adds the Cortex-M0+ bss bound, which needs the cross compiler and so runs in the cross tier): no allocation before it, one for every later call, NULL with ENOMEM on failure, an entry valid after endgrent, four rejected mutants and a Cortex-M0+ bss bound |
| `check-libc-string-security-cross` | Cortex-M0+ disassembly of timingsafe_bcmp has two volatile byte loads, one length-controlled conditional branch and no delegation to bcmp or memcmp; an early-return comparator calibrates the rejection path |
| `check-ptrace-libc-abi` | Cortex-M0+ disassembly requires the ptrace wrapper to save r0-r3 on an aligned stack, clear `errno`, restore all four syscall arguments immediately before `svc 26`, and retain both success and error return sequences. Mutations that remove argument preservation or insert a post-restore argument clobber calibrate the two rejection paths. The cross gate establishes the emitted ARM calling sequence; it does not execute ptrace or board hardware. |
| `check-scandir-contracts-cross` | The exact scanner compiles as strict C17 for Cortex-M0+. Import inspection rejects qsort and signed/unsigned compiler integer-division helpers. Allowed imports, every forbidden helper and an inspector returning failure calibrate the check before the target object is inspected. The cross gate establishes compilation and imports; host fixtures establish their exercised behavior. |
| `check-dirent-contracts-cross` | The five exact stream members compile as strict C17 for Cortex-M0+. The layout fixture pins the 1,040-byte DIR and intact 1 KiB block. Import inspection requires fstat/fcntl in opendir and rejects lseek in telldir. Good imports, either missing admission import, a forbidden seek import and a failed inspector calibrate the check before real objects are inspected. |
| `check-getwd-lifetime-cross` | Exact getwd implementation compiles as C17 for Cortex-M0+ with warnings as errors; host lifetime behavior remains a separate receipt. |
| `check-libc-casefold-cross` | Strict C17 Cortex-M0+ compilation exports exactly strcasecmp and strncasecmp. Calibrated nm/size inspection rejects imports, permanent storage and malformed tool output. Compilation and object inspection establish a target object contract; board execution remains separate. |
| `check-c17-headers-cross` | Strict C17 Cortex-M0+ translation (`-std=c17 -pedantic-errors -Wall -Wextra -Werror`, headers on `-I` so the headers themselves are judged) of the contracts under `tests/c17_headers`. `stddef_contract.c` pins `max_align_t` at the compiler's greatest fundamental alignment and above every scalar class. `stdalign_contract.c` pins `alignas` and `alignof` to the keywords through member offset, structure alignment and the type-name form, and both feature macros at 1. `stdnoreturn_contract.c` omits the return after a call to a `noreturn` function, which `-Wreturn-type` accepts only while the specifier reaches the declaration. `limits_contract.c` pins the three `long long` limits by value in `#if`, by type through `_Generic` and against the 64-bit width. `stdint_contract.c` pins every C17 7.20 limit as an `#if` constant, as the true extreme of its type and at the type its integer type promotes to, with the least, fast, pointer and greatest-width types ordered by width and `intmax_t` equal to the compiler's. `inttypes_contract.c` passes every `PRI` and `SCN` macro with an object of its type to prototypes carrying the format attribute, so `-Wformat` compares each macro with its type, the 64-bit `SCN` macros that `doscan_llong.c` serves included. `stddef_contract.c`, `stdlib_wide_contract.c` and `inttypes_contract.c` require a wide literal's type to be each header's `wchar_t`; `stdlib_wide_contract.c` pins `MB_CUR_MAX` as a `size_t` within `MB_LEN_MAX` and the five multibyte prototypes, `inttypes_contract.c` the `wcstoimax` and `wcstoumax` prototypes, and `limits_contract.c` `MB_LEN_MAX` as an `#if` constant. `errno_contract.c` requires `EDOM`, `EILSEQ` and `ERANGE` as distinct positive `#if` constants of type `int`. `ctype_contract.c` includes `<ctype.h>` twice, takes every function as a pointer, calls each through a parenthesized name and again after `#undef`, and requires the table to be `const`. A header tree whose `max_align_t` loses both doubleword members, one whose `alignas` expands to nothing, one whose `noreturn` expands to nothing, one whose `LLONG_MIN` is the negated `LLONG_MAX`, one whose `UINT16_MAX` is unsigned, one whose `intmax_t` is `long`, one whose `PRId64`, `SCNd16` or `SCNu64` names the wrong length modifier, one without the `isblank` prototype, one whose `wchar_t` is `int`, one without `MB_LEN_MAX`, one without the `mbtowc` prototype, one without the `wcstoimax` prototype and an `<errno.h>` without `EILSEQ` must each fail translation. `check-imports` compiles `strtoull.c`, `strtoll.c`, `atoll.c`, `_Exit.c`, `imaxdiv.c`, `imaxabs.c`, `strtoimax.c`, `strtoumax.c`, the five multibyte members, `wcstoimax.c`, `wcstoumax.c`, `aligned_alloc.c`, `isctype.c`, `isblank.c`, `tolower.c`, `toupper.c`, `isascii.c` and `doscan_llong.c` as libc members and requires each object's undefined symbols to equal its listed set, so a 64-bit multiply or divide routine, which libc does not carry, cannot enter unseen; `divide_import_bad.c` calibrates the checker on an object that imports `__aeabi_uldivmod`. `check-null-contract` compiles `null_contract.c` once per header that defines `NULL` (`stddef.h`, `stdio.h`, `stdlib.h`, `string.h`, `time.h`, `unistd.h`, `sys/param.h`, `sys/dir.h`), each included alone because the definitions sit under `#ifndef`, and requires the type `void *`; a `string.h` and a `sys/param.h` that define it as `0` must each fail. `iso646_contract.c` pins each of the eleven C17 7.9 spellings on operands where neighboring operators disagree, and `stdlib_div_contract.c` pins the `div_t`, `ldiv_t` and `lldiv_t` member types, their two-member layout and the exact prototypes of `div`, `ldiv`, `lldiv` and `llabs`; an `<iso646.h>` whose `xor` is `|`, one without `compl`, a `<stdlib.h>` without the `lldiv` prototype and one whose `ldiv_t.quot` is `int` must each fail. `check-imports` also holds `div.c` and `ldiv.c` to `__aeabi_idivmod` alone, `lldiv.c` to `imaxdiv` alone and `llabs.c` to no import. `c17_library_contract.c` pins the added `<float.h>` macros against the compiler's own values, `float_t`/`double_t`, the `<math.h>` classification constants, `<tgmath.h>` selection under the usual arithmetic conversions with integer arguments taken as double, `FE_ALL_EXCEPT` and a constant `FE_DFL_ENV`, the locale, time and Unicode constants, and 37 exact prototypes; a `<tgmath.h>` that selects float for `pow(float, int)`, a `float_t` of double, a `wcstok` without the const delimiter pointee, a `<locale.h>` without `setlocale` and an int `CLOCKS_PER_SEC` must each fail. `check-library-providers` requires every symbol that contract imports to be defined in the built `libc.a` or `libm.a`, calibrated by running the same check against `libc.a` alone, which must leave `fma` unprovided, and folds the `*_TRUE_MIN` comparisons into a reference that a ten-times-too-large `DBL_TRUE_MIN` must leave behind. Translation and object inspection establish the declarations and imports for the selected ABI without executing code |
| `check-string-header-contracts` | Compiler acceptance for string declarations, including strnlen/strndup/stpcpy/stpncpy at the POSIX 2008 boundary, under 18 explicit/default selector combinations, exact signatures, standalone/repeated/reordered inclusion, seven calibrated header mutations per profile, real host cdefs mixing and expanded Smaller C input plus Thumb-1 assembly. Five required modern compiler profiles and two optional ILP32 profiles retain their individual states. Firmware CI owns the gate through check-cross on Linux. See research/string-header-visibility.md for namespace boundaries and replay; peer inclusion is compatibility evidence, and runtime/board behavior remains separate. |
| `check-libc-bounded-string` | Strict C17 native, ILP32 and sanitizer execution of strnlen, strndup, stpcpy and stpncpy; 91,035 byte/length/bound cases, allocation failures and extent, exact end pointers and padding, protected source/destination pages, and synthetic overflow rejection before allocation. Seven compiled behavioral mutants calibrate the runner. The root host tier and required ILP32 inventory own these lanes; check-qemu executes the matrix and controls as Cortex-M0+ code using newlib fixture support. The a.out link gate checks all four members in both target archives. Physical-board execution remains separate. See docs/research/libc-bounded-string-contracts.md. |
| `check-network-header-contracts` | ARM compiler acceptance for netinet/in.h and arpa/inet.h: 144 valid cases cover twelve standalone, repeated and reordered inclusion forms, production GNU17, GNU strict C17 and Clang strict C17, and default, ISO, Issue 7 and Issue 8 selectors. Assertions preserve in_addr and sockaddr_in sizes, alignments, offsets and field types, ten legacy function signatures with byte-order macros bypassed for address-taking, and byte-order constant values and variable-call compilation. Each profile rejects two removed guards, two removed prerequisites, an address signedness change and a socket layout change by expected diagnostics; synthetic malformed-diagnostic controls calibrate the rejection matcher. Forty-eight cross-preprocessed Smaller C consumers compile and assemble for Cortex-M0+; those consumers check sizes, function-pointer assignments and variable byte-order calls. The gate requires explicit PYTHON, bmake, the production ARM GCC toolchain, Clang and a host C compiler; it builds the tracked Smaller C source and records tool/source identities in .build-logs/network-header-contracts.json. Replay with PYTHON selected through check-network-header-contracts or the verifier's --root and --output options. Firmware CI owns the gate through check-cross. Compilation and assembly cover these inputs; host ABI, native preprocessing, linking, runtime and physical-board behavior remain separate. |
| `check-character-io-headers` | Firmware CI owns the cross-tier callable-stdio matrix: 120 valid GNU17/strict C17 cases, 24 exact six-name import checks, 24 declaration/type rejection cases, 40 Smaller C compilation/assembly inputs and unchanged ARM FILE size/alignment. Macro suppression and address-taking retain separate witnesses from runtime behavior. |
| `check-libc-character-io` | Firmware CI owns native/ILP32/sanitizer execution through the host libc tier and required inventory; the QEMU libc tier runs the same real character providers and byte backends on Cortex-M0. Every accepted executable performs 3,963 character operations; six mutated providers reject with their named failure status, including removal of the repeated-EOF counter normalization. Native a.out checks link all six callable names through four existing members in both archives and reject each removed provider member. Controlled dependencies bound byte conversion, EOF/error and stream identity claims; full errno/timestamp/signal/concurrency, runtime peaks and physical execution remain separate. |
| `check-public-header-inclusion` | Tracked root headers compile alone, twice, and in combined forward/reverse orders under four namespace modes with ARM GCC and Clang C17. Curses integer storage and C17 boolean conversion have separate type/layout witnesses; guard, storage, and macro mutants must fail. Twelve legacy Smaller C inputs compile and assemble. Three stdbool inputs report the known unsupported `_Bool` parser boundary separately. Firmware CI owns this compiler-acceptance gate through check-cross; nested headers, native boolean semantics, and runtime remain separate. |
| `check-record-header-contracts` | Group, device, login and accounting-record (utmp, mtab, ttyent, tzfile) header acceptance on ARM: 672 cases across production GNU17, GNU strict C17 and Clang strict C17, four namespace selectors, two time views and four inclusion orders. The accounting headers add ARM size, alignment, field offset and field type witnesses. Each profile rejects fourteen header mutations and an extra kmemdev argument. Fifty-six cross-preprocessed Smaller C inputs compile and assemble with unchanged native layouts. Firmware CI owns the gate through check-cross; host-native layouts, on-device preprocessing and runtime behavior remain separate. |
| `check-passwd-header-contracts` | Compiler acceptance for the password public header: standalone/repeated inclusion, sys/types and stddef include orders, seven field types/offsets, structure size/alignment, seven function-pointer signatures and both database keys. Five mandatory profiles cover the host compiler, native Clang, Clang ARM32 and production GNU ARM GNU17/strict C17. Two host ILP32 profiles probe availability and retain explicit unrun states. Every executed profile accepts four valid forms and rejects a removed guard, unsigned UID and incompatible lookup callback. Four profile-policy controls include a synthetic driver diagnostic; real compiler probes decide actual availability and source errors stay failures. Firmware CI runs the gate through check-cross on Linux; compilation establishes header/ABI acceptance rather than runtime password behavior. |
| `check-libc-output-cross` | Exact fprintf, vfprintf, fputs, printf, vprintf, sprintf, vsprintf and doprnt implementations compile as C17 for Cortex-M0+ with warnings and old-style definitions treated as errors. Host semantics and target compilation retain separate receipts. |
| `check-board-libc-output` | The cross compiler emits a fprintf consumer, the tree assembler produces a.out, and the tree linker resolves the consumer with the selected shipped libc archive and startup object. A temporary archive copy with vfprintf.o removed must fail the named dependency. A second consumer, compiled at the 32-bit time view the archive's members are built at, calls time, tzset, ctime, gmtime, localtime, asctime and timezone and must link; a copy with tzset.o removed must fail naming tzset. The reference program `distrib/rp2040/libc-sink.c`, which calls every entry point the archive is meant to serve, must link against the archive with no undefined symbol, and a copy with toupper.o removed must fail naming toupper. The real-header signal-set fixture links all five callable providers using native startup errno; removing sigsetops.o must fail naming sigismember. The gate builds the selected archive when stale; it executes neither the consumer nor board hardware. |
| `check-cat-contracts-cross` | the exact cat source compiled as strict C17 for Cortex-M0+ with full warnings; its static assertions bind the transfer buffer to the target's BUFSIZ, MAXBSIZE and DEV_BSIZE |
| `check-rmdir-contracts-cross` | the exact rmdir source compiled as strict C17 for Cortex-M0+ with full warnings |
| `check-tee-contracts-cross` | the exact tee source compiled as strict C17 for Cortex-M0+ with full warnings |
| `check-archive-identity` | the host `ar` and `ranlib` (`tools/bin/<machine>`) under `SOURCE_DATE_EPOCH`: two files archived under umask 022 and 007, with two modification times and, where the host grants `unshare -r`, under a second user id, give identical archive bytes; every header records user 0, group 0, mode 644 or 755 and a date bounded by the variable (the symbol table three seconds later, the lead `ld` requires). The same two umasks without the variable must give different bytes, which shows the comparison reads the header. Against `ar` and `ranlib` before the owner fields were normalized the check fails on the umask, the user id and the header fields. A host without `unshare -r` prints a SKIP line for the second user id. The check covers the archive format; two physical hosts were not compared |
| `check-time-contracts-cross` | the exact time source compiled as gnu17 for Cortex-M0+ with full warnings and -Werror |
| `check-du-contracts-cross` | the exact du source compiled as strict C17 for Cortex-M0+ with full warnings |
| `check-find-contracts-cross` | the exact bigram and code sources compiled as strict C17 for Cortex-M0+ with full warnings, which usr.bin/find's own `WARNLEVEL=legacy` leaves to this gate |
| `check-backgammon-contracts-cross` | the exact subs.c compiled as strict C17 for Cortex-M0+ with full warnings, which `games/backgammon` itself now builds under after the 14 sites the directory carried were repaired |
| `check-resize-contracts-cross` | the exact resize source compiled as strict C17 for Cortex-M0+; the linked utilbox stays free of a ctype table, a formatted-input scanner and a scanf entry point, and a fixture containing every forbidden symbol calibrates the rejection path |
| `check-flash-swap` | the raw flash swap driver's arithmetic on the host and the kernels' link map, including the 512-byte partial-sector buffer address on kernels with USB and SD |
| `check-flash-sparse` | Host tier (`HOST_GATES`, after `tools`). `tools/flashimg/flashimg.c` and `tests/rp2040/flash_sparse/readback.c` built as strict C17 under address and undefined-behavior sanitizers with the vendored Dhara, over a 600 KiB filesystem the tree's fsutil writes (twelve small files and one file with an indirect block, so the free list runs through chain blocks). The region flashimg writes is resumed and read back through the Dhara map, and `compare.py` walks the image's free list on its own: every block outside the free list and every chain block reads back unchanged, every other free block reads 0xff, the map's live count (`dhara_map_size()`) equals the units that are not free blocks, and `fsutil --check` reports the readback exactly as it reports the image (it exits 0 whatever it finds, so its whole report is compared). A flashimg that leaves chain blocks out as well must fail the chain comparison and the checker; a flashimg that writes every block, the earlier behavior, must fail the live-share and unwritten-block checks. It establishes the image format for the exercised filesystem, not boot behavior; `check-renode` and `check-renode-capacity` boot the built image |
| `check-libc-export-namespace` | Cross tier, read-only over a built tree: `tools/verify_libc_export_namespace.sh` intersects the defined global symbols (arm-none-eabi-nm, COMMON included) of every shipped program's objects with the defined globals of `lib/libc.a`, and fails on any common name. The program set comes from the `pack` entries of `distrib/rp2040/mi.rp2040`, plus a `file` entry that has objects, resolved to the first of bin, sbin, usr.bin, usr.sbin, libexec, games and benchmarks holding `NAME/Makefile` (usr.bin/find contributes `find.o` alone); an unbuilt base-system program fails, an unbuilt program inside a `#closure` block is named in the output and skipped, and a directory object that `arm-none-eabi-nm` cannot read (the host-format objects of native test builds, as in usr.bin/calc) is counted in a note and left out. A program global that libc also exports binds to the libc address without a diagnostic under `ld --just-symbols` against a shared libc image, so the gate establishes the export-namespace precondition of the shared-libc layout and nothing about the layout itself, the link or runtime behavior. An optional `-a` allow-list holds `PROGRAM SYMBOL # reason` lines; none ships, a line without a reason fails, and a line that no longer matches a collision fails. `--selftest` compiles a clean object and an object defining a symbol read from the archive and requires the verdicts accept and reject, with and without each allow-list defect. It also resolves a benchmark fixture through the public manifest interface, requires its checked-program count, rejects a collision in that fixture, and rejects a missing required source through its named diagnostic. Calibration: built from the unfixed sources the gate prints `FAIL init: defines libc export shutdown`, `FAIL ps: defines libc export uname`, `FAIL sh: defines libc export rename` and `FAIL sh: defines libc export tmpnam` and exits 1; after those four became `static`, removed (the unused ps global) or program-prefixed (`sh_rename`, `sh_tmpnam`, which three sh files share) it prints `36 programs, no program global collides with libc.a` and exits 0. |
| `check-dhara-metadata` | the production Dhara `journal.c` metadata reader and flash driver's shared page-range predicate compiled as strict C17 under address and undefined-behavior sanitizers: valid buffered and NAND-backed user-page metadata reads; rejection of checkpoint and out-of-range page indexes, invalid shift geometry and metadata slices larger than the configured NAND page before buffer access or NAND calls; valid first/last NOR pages, rejected out-of-range page indexes and overflow-safe sub-page byte ranges; and a validator-bypass mutation calibrated to reproduce the checkpoint-slot stack-buffer-overread |
| `check-dhara-amplification` | the vendored Dhara map and journal linked as strict C17 under address and undefined-behavior sanitizers against a counting NOR model with the `dev/flash.h` geometry and garbage-collection ratio: the derived geometry equals `sys/arch/rp2040/doc/dhara-geometry.txt`; from an empty journal, twenty isolated write+sync requests program eight Dhara pages each, and N writes followed by one sync program `8 * ceil(N / 7)` pages for every N from 1 to 21; every trace reads back. Traces at the `auto_gc()` threshold and at 100 to 50 percent live occupancy are printed, not asserted. A geometry table disagreeing with `flash.h`, a journal forced to two-page checkpoint groups and a `dhara_map_sync()` without its padding loop must each be rejected, the mutants by assertion status rather than a crash. It establishes the host model's page-program and erase counts, not chip command counts, timing or wear. `check-recovery.sh` in the same directory adds an interrupted-operation oracle (`recovery_test.c`) over the production journal and map: a 989-sector map takes sixteen overwrite-and-sync requests, the transaction is cut at each of its 464 program, erase and acknowledgement boundaries, and each cut discards the map and page buffer, resumes and compares every logical sector (an acknowledged request reads back new, an unacknowledged one old or new, an untouched sentinel old). Three controls must fail (early acknowledgement, one programmed byte flipped, a metadata page not programmed, the last by its dhara error 7 status). A second run cuts half a 1 KiB page program or half an 8 KiB block erase. That run must pass all 464 partial-prefix cuts after the checkpoint repair. A fourth control bypasses the checkpoint tree check and must fail the partial-prefix run at a cut with a mixed-sector diagnostic. The oracle exercises the NOR model, not the production adapter's electrical behavior or a board power cut |
| `check-flash-checkpoint` | Host tier (`HOST_GATES`). The root-device text of `sys/arch/rp2040/dev/flash.c` above the boot ROM layer (`flstrategy`, `flioctl`, `flclose`, `fl_checkpoint`, `fl_setup` and the `dhara_nand_*` callbacks, cut out by `tests/rp2040/flash_checkpoint/extract.py` at unique anchors) and the vendored Dhara map and journal, linked as strict C17 under address and undefined-behavior sanitizers over a NOR model of the 2 MiB part: erase sets 4 KiB sectors to 0xff, a program takes whole 256-byte pages and clears bits only, and a program over unerased flash or an erase or program outside `splbio` counts as a fault. A power cycle keeps the model's bytes and discards the driver's and Dhara's RAM state, then reopens the device through `fl_setup()` and `dhara_map_resume()`. Write requests go through `flstrategy()` and checkpoints through `flioctl(DIOCCHECKPOINT)`, as `ufs_sync()` issues them. Asserted: a write after the last checkpoint reads back its old contents after a reset and the resumed map writes, checkpoints and resumes again; a write followed by a checkpoint, or by `flclose()`, survives; from a checkpointed state ten writes make the seven of the filled checkpoint group durable without a forced checkpoint (and without a counted checkpoint attempt) while the three of the open group revert; a completed write with no further data write is pending until the checkpoint alone makes it durable, and reads never program or erase (the A04 case of `docs/research/rp2040-memory-wear-engineering-program.md`); from an empty journal, N writes and one checkpoint program `32 * ceil(N / 7)` 256-byte pages and erase `2 * ceil(N / 7)` sectors for every N from 1 to 21, against 640 pages and 40 sectors for twenty writes each followed by a checkpoint; an idle checkpoint programs and erases nothing and counts one attempt and one success; with `TRIM_ON_FREE`, the flash-root option, `DIOCTRIM` unmaps a block, a reset undoes a trim the last checkpoint does not cover and keeps a checkpointed one, a trimmed block written again reads back, a trim of an unmapped block programs and erases nothing at the collector's threshold, and `ioctl(2)` (`EPERM`), the swap unit and a block past the partition (`EINVAL`) are refused; a trim through a partition that starts at block 32 drops the block at that offset and leaves the device block of the same number alone; a swap write takes the raw path and touches neither Dhara nor a checkpoint, and `DIOCCHECKPOINT` on the swap unit answers `EINVAL`; a descriptor opened read-only (the open flags `ioctl(2)` passes) gets `EBADF` and a writable one checkpoints. A trace at full occupancy (every sector live, a state the shipped image, whose free blocks stay unmapped, starts below) is printed, not asserted. Six mutations of `flash.c` must each exit with the assertion status 1 and name their scenarios: a checkpoint after every write request (wear, reset-before-checkpoint, group-fill), `flioctl` without `DIOCCHECKPOINT` and a `fl_checkpoint()` that never reaches `dhara_map_sync()` (checkpoint-then-reset, flush-without-write); a fourth drops the read-only-descriptor refusal (idle-checkpoint), a fifth makes `flclose()` checkpoint whatever the unit and open history, and a sixth makes `flopen()` skip the writer record; the scenarios require that a read-only close and a swap close force none and that the last close after a writable open forces one, including when the writer closed first and a reader makes the last close (idle-checkpoint, checkpoint-then-reset). Three more must fail a trim scenario, each first at the expectation it names: `flioctl` without the flag test ("ioctl(2) cannot trim"), `fl_trim()` without its lookup ("a trim of an unmapped block programs nothing") and `fl_trim()` without the partition's offset ("the trim lands at the partition's offset"). The NOR model refuses an erase or a program whose offset lies at or past the end of the root region, comparing it before the length subtraction that would wrap; the `model-range` scenario aims both at the swap region and the chip's last sector and requires model faults and an untouched chip, and two mutations of the model that drop the offset comparison (erase, program) must fail it. That the filesystem's sync paths reach the checkpoint is `check-kernel-ilp32`'s (`kernel.ufs-disk.ilp32`). A torn first checkpoint with a recognizable header must return EIO on open without publishing capacity, issuing a program or erase, or disabling raw swap. Restoring the checkpoint bytes allows a retry to read the original block. Ignoring the corruption result must fail the same assertions. These modeled traces include a torn checkpoint program. Electrical power loss, chip command counts and board persistence require separate evidence. |
| `check-trim-order` | Host tier (`HOST_GATES`, after `tools`), executed at the target's ILP32 width; a host without ILP32 execution records a skip receipt, and `check-ilp32-execution` requires the run (`kernel.trim-order.ilp32`). The production `ufs_inode.c`, `ufs_alloc.c`, `ufs_bmap.c`, `ufs_bio.c`, `ufs_subr.c` and `ufs_syscalls2.c` in the PICO configuration with `TRIM_ON_FREE` run over the production `flstrategy()`, `flioctl()` and `fl_trim()` of `dev/flash.c`, the vendored Dhara map and the NOR model of `check-flash-checkpoint` (`tests/kernel/trim_flash.c`), on a 988 KiB image the tree's fsutil makes, loaded with free blocks other than chain blocks unmapped, as `flashimg` writes it. The test records every request between the two halves. Asserted: at each trim the block is absent from the in-core free list, and after it the Dhara map no longer holds the sector; a truncate to zero and to a partial length submits the inode write before the first trim, a cleared indirect block, kept or freed, before a trim of a block it named, and each freed block's trim before any other write of it; every prefix of those requests, made durable and restored by a reset, leaves each block the restored inode references reading its data; the same holds on an `MNT_ASYNC` mount; on that mount a file takes the chain block that empties the in-core free list and two truncates free it and enough blocks to write a new chain node, and one truncate writes two chain nodes before an allocation takes the younger and writes a superblock that names the older; and a small truncate, which does not trim, makes a trimmed and reallocated block a chain node that a later superblock names; after a reset at every cut of each sequence the device's free list walks to its end; a truncate that releases one block less than `TRIM_RELEASE_MIN` does not trim, and one at that size trims every block it frees; a truncate that fills the in-core free list makes a chain node that survives a checkpoint and reset; a trimmed block allocated again and written reads back across a reset; ten create-and-delete rounds return the map's live count to its start; an unlinked file held open is truncated at its last reference, in the same order; a failed initialization write latches in the mount and its block goes back untrimmed; a trim whose flash commands are refused latches `EIO` in the mount, and the next free of the same truncate does not trim; a trim the driver refuses with `EINVAL` leaves the latch clear, and the next free asks again. Eleven mutants must exit with the gate's own verdict and fail first at a named check: `inode-after-frees` and `inode-write-delayed` (the edits of `itrunc_order_mutate.py`; inode write before the first trim, then the every-cut check), `trim-after-chain` (free-list absence, then the chain walk), `trim-skipped`, which removes the `bdev_trim()` call (each freed block trimmed, then the live count), `trim-error-dropped`, which drops its `EIO` (the latched error, then the trim count), `trim-refusal-latched`, which latches `EINVAL` too (the clear latch, then the trim count), `refill-delayed`, which delays the superblock write of `balloc()` on an async mount (the walk at every cut), `node-delayed`, which delays the chain block write of `free()` there (the older node written before the refill, then the walk), `small-node-delayed`, which delays it for a small truncate alone (the same pair of checks), `small-trimmed`, which drops the size limit (the absent trims), and `map-trim-skipped`, which removes the `dhara_map_trim()` call from `fl_trim()` (sector unmapped, then the live count). It establishes request order and prefix restore over the model for the exercised paths; torn programs, wear and board persistence require separate evidence. |
| `check-flash-reset-cells` | Host tier (`HOST_GATES`). The processor-reset half of W03 (`docs/research/flash-reset-recovery-cells.md` holds the cell table, the chip facts and the board-run requirements). `tests/rp2040/flash_reset_cells` includes the NOR model and extracted driver of `check-flash-checkpoint` and cuts every operation at each chip command (one 4 KiB sector erase, one 256-byte page program) and, inside each page program, after a byte prefix of the page, because a closed chip command completes inside the part at a processor reset and /CS rising on a byte boundary programs the bytes clocked; bits partly cleared or set belong to power loss and are not modeled. After each cut it remounts through `fl_setup()` and Dhara recovery and judges the map (resume, then writes, a checkpoint and a further reset without a NOR fault) apart from the content (the blocks equal the state after some prefix of the write history, inside the bounds `tests/rp2040/flash_reset_cells/cells.tsv` gives for the acknowledgment history, and equal to the prefix the last finished checkpoint page covers). Rows: a root page program, a block erase (fresh and over a wrapped journal), a forced checkpoint, a group-fill checkpoint, a garbage-collection copy alone and with its checkpoint, a repair following a reset (and its rerun), and raw swap append and rewrite (the root bytes and every other swap sector stay put, and a rewrite keeps each page it leaves alone in the destination or the spare), each under five acknowledgment histories, plus a checkpoint in block 0 of a wrapped journal (`Kw-H2`) and a one-sector map (`K1-H2`). `check.sh` holds a literal manifest of the table's row ids (each `run` for a row the oracle executes, `skip` for the rest) and the oracle, which requires it, refuses a table that lost, repeated, gained or reclassified a row, ends mid-row, has a row of the wrong width or a line over 2047 bytes, before any row runs. The shipped driver passes every row, the checkpoint-tear rows included: a reset between or inside the four chip commands of one checkpoint page leaves a page whose magic and epoch are written and whose root metadata is erased, and `find_root()` in the vendored `journal.c` accepts a checkpoint only when the sector tree it roots is whole and otherwise falls back to the previous one (`docs/research/dhara-torn-checkpoint.md`); the unchanged journal fails those rows with a blank root. The status `defect` records a failure the shipped driver is known to have, and a defect row passes only while the set of failing cuts, each cut's failure class (blank root, resumed-map failure, refused resume, NOR fault) and the cut kinds equal the recorded checkpoint-tear signature; no row carries it now. Calibration: with every checkpoint page programmed as one command all rows pass, and five mutations (a checkpoint that never reaches Dhara, a checkpoint that reports success without programming its page, a block erase over one sector, a page copy one chip page short, a swap rewrite that skips the spare copy) each fail the named rows, and three mutations of the journal (a journal that skips the sector-tree test, a journal that takes a page with an erased tail for a checkpoint, a one-sector root whose id has erased high bytes accepted) each fail the named rows. Ten bad tables (empty, header only, cut at a row boundary, cut mid-row, a short row, a dropped row, a repeated row, an extra row, a row moved from run to skip, an over-long line), a manifest missing a row and a run without a manifest each fail before a row runs, a repeat count of nothing, zero, an overflow or a letter in a step script panics, a `const`-discarding `strtoul` end pointer fails the build under `-Wcast-qual`. The defect-row machinery is calibrated on the journal before the fix (the shipped source with the page-header test and the sector-tree test dropped): `Kf-min` marked `defect` reproduces the signature there, fails on the shipped journal, and fails on the unfixed journal under a recovery that skips a half-written checkpoint header, a failure class change inside the tear window that a verdict of no failure outside the window would accept. It establishes behavior over the model for the exercised cuts under datasheet-derived chip semantics, not the boot ROM's command sequence, the byte-prefix inference at /CS, power loss, UFS consistency after a cut or any board behavior |
| `check-flash-reset-hook` | Host tier (`HOST_GATES`). The production `sys/arch/rp2040/dev/flash_reset_hook.h`, the per-command loop behind the `STORAGE_STATS` reset at the Nth flash chip command (`machdep.flash_reset_program` and `machdep.flash_reset_erase`), built as strict C17 under address and undefined-behavior sanitizers over a model of the boot ROM's erase and program loops and the 2 MiB NOR part (a program is one command per 256-byte page; an erase is one command per 4096-byte sector, or one 65536-byte block command where the range holds an aligned whole block). Asserted: unarmed, each request makes one ROM call; armed with a count the requests never reach, one ROM call per chip command, and the command log, the chip bytes and the erase block size and command match the unarmed run's over a mix of Dhara blocks, 1 KiB checkpoint-sized program requests, sector runs and aligned blocks; armed for N, the reset routine runs once, after exactly the Nth command of that kind, with that command's offset, with N-1 or fewer or more commands on the chip as the failure cases (N = 1, a request's last command, a count carried across two requests, and the erase kind including a whole block as one command); a request of the other kind neither counts nor fires; arming restarts the count and 0 disarms. Eight mutations of the header must each exit with the assertion status 1 and name their scenarios: an off-by-one in the count for program and for erase (`>` for `==`), a reset requested before the Nth command is issued for each kind, an unarmed program request split into commands, an erase split that ignores the block command, an erase counted against the program arm, and an arming that keeps the old count. It establishes the hook's counting and splitting over the model; the model's decomposition of an erase range into block and sector commands is the ROM's as the repository understands it (the ROM source is not in the tree), the kernel wiring in `flash.c` and the reset sequence run only on the board, and the cut positions' effect on recovery is the board procedure of `STORAGE.md` |
| `check-flash-wear` | Host tier (`HOST_GATES`). The production `sys/arch/rp2040/dev/flash_wear.h`, the per-sector erase counter behind `machdep.flash_swap_wear` on `STORAGE_STATS` kernels, built as strict C17 under address and undefined-behavior sanitizers over an integer model of the counters held between guard halfwords. Asserted: one counter per `FLASH_SECTOR_BYTES` of `FLASH_SWAP_BYTES`; a one-sector erase counts that sector alone; a 64 KiB block erase counts each of its sixteen sectors once; erases below `FLASH_SWAP_OFFSET` count nothing; a request crossing the swap start or the last counter counts the part inside and keeps every store inside the array; a counter at 65535 stays there while its neighbors count; and 400000 pseudo-random requests leave every counter equal to the model's, with saturation reached. Six mutations of the header must each exit with the assertion status 1 and name their scenarios: a wrapping increment (65535 returns to 0), a saturation limit of 65534, a loop without the array bound, no test against the swap start, a crossing request that drops its swap part, and a block erase counted as one sector. It establishes the counting rules over the model; the `flash_erase()` wiring and the sysctl copy-out run only in the kernel, and `check-sysctl-status` holds the `sysctl(8)` formatting of the node. |
| `check-dhara-gc-trigger` | Host tier (`HOST_GATES`). The production `sys/arch/rp2040/dhara/map.c`, compiled unmodified with the vendored journal as strict C17 under address and undefined-behavior sanitizers, over a NOR model with the `dev/flash.h` geometry (`tests/rp2040/dhara_trigger`). Asserted: after every logical sector is written in order, 30,000 rewrites of the last sector (which keep the journal tail live as long as possible) complete without a write or checkpoint error and leave at least the 64-page safety margin free; 2,000 such rewrites, each followed by a checkpoint and a reset with resume, keep every sector's checkpointed contents; uniform random rewrites at 912 live sectors program at most 5.20 Dhara pages per write (the live/4 trigger measures 4.67). The `high` run writes 24 sectors at ids from 0 to 7 and from 0xfe000000 to 0xfffffffe, checkpoints, resumes and requires every sector and the live count, then repeats that for 40 rewrites of rotating sectors, so the checkpoint root is a high id for some and a low id for others; it holds the checkpoint-tear test of `journal.c` to accept every id with two or more live sectors. Mutated copies must exit with status 1 and the named failure: the upstream trigger (`dhara_map_capacity()`, 5.85 pages per write) fails the ceiling, a fixed trigger of 1,150 pages fills the journal, and a `journal.c` that rejects any id with a high byte of 0xff loses the high-id map on resume (`FAIL resume`). It establishes the collector's journal bound and cost for the model's traces, not board wear |
| `check-swap-tier-model` | Host tier (`HOST_GATES`). `sys/arch/rp2040/rp2040/swapram_pool.c`, `swapram.c`, `sys/arch/rp2040/dev/flash_swap.c` and `sys/kern/subr_rmap.c`, compiled unmodified into one host shared object that cffi loads (`tests/rp2040/swap_tier_model`). Asserted: hypothesis state machines hold the pool's free list to the exact complement of the allocated grains under first fit, with free plus used bytes conserved and every overlapping free refused, and hold `flash_swap_append()` and `flash_swap_rewrite()` to a NOR model that rejects 0-to-1 programs, erasing each reached sector exactly once and preserving every byte outside a rewrite; `swapram.c` admits an image exactly when the pool has `roundgrain(cdata + cstack + SR_WORST(USIZE))` contiguous bytes and keeps the compressed total; a compile trace replayed through the pool and the swap-map ring reproduces the `fixed-sh.txt` admission counters within the tolerances `calibrate.py` fixes except the one recorded miss (the 6 KiB shortfall bin), and the `main-sh.txt` capture out of sample; the NOR writer's per-sector erases equal the span count; document-stated values (endurance, pool size, codec window, layout) match the code, a disagreement reporting as an expected failure. Malformed UINT_MAX sizes, wrapping offsets, and out-of-range or unaligned trim requests must fail without changing the free segments or allocation bytes. Eight mutants of the pool and the flash writer must fail the properties, including reinstating the wrapping free check and removing the trim range check. A host without cffi, hypothesis or pytest prints a SKIP. It establishes the model's agreement with the board counters for the compile workload, not board behavior under a variant |
| `check-namei-user-path` | The production `ufs_namei.c` pathname-copy helper compiles as strict C17 under address and undefined-behavior sanitizers. User paths use `copyin`; invalid pointers and a missing NUL at the process-window boundary return `EFAULT`; an in-range terminator at the boundary succeeds; a path without a terminator in `MAXPATHLEN` returns `ENAMETOOLONG`; and kernel-owned paths retain `copystr`. The fixture includes `sys/namei.h` twice and checks user origin, kernel origin, and operation resets that retain origin and pathname. A finite checker accounts for the exact operation, modifiers, pathname expression, and `publishat_beneath()` ownership at 33 call sites covering 35 kernel transitions and rejects old initializers plus direct plain or compound origin-field writes. Nine inventory mutations change an origin, change a pathname expression, restore a direct plain write, add a compound origin-clearing write, add an unexpected caller, and remove, change, duplicate, or relocate a publication initializer. Compiled mutations route a user pointer through `copystr` and drop origin during an operation reset. All eleven mutations must be rejected. |
| `check-rp2040-usercopy-span` | Detached make queries remove parent job-control flags. The make-query regression passes sorting-caller and user-copy queries with MAKEFLAGS, MFLAGS and both injected; its direct-make control emits the named closed-descriptor warning. The portable RP2040 span predicate compiles with warnings as errors under host GCC, host Clang, Arm GCC and Arm Clang strict C17 profiles; host GCC also executes the fixture under address, undefined-behavior and alignment sanitizers, and exact PICO and PICO_UART GNU17 commands compile `machdep.c`. The fixture pins repeated inclusion, the exact function type, ordered bounds, empty and full spans, the last byte, a crossing span, the reproduced 32-bit wraparound and malformed bounds. A wrapped-end predicate and a removed include guard calibrate rejection. The companion `check-kernel-ilp32` execution extracts the production copy functions, including `baduaddr_rspan`, and proves that rejected spans publish zero `bcopy` calls, that `copyin` admits a fixture boot ROM and a read-only fixture region across its enabled subregions while `copyout` refuses both, and that `rp2040_user_region_span_contains` rejects disabled subregions, crossing spans, sizes outside 2^8 to 2^31 and regions ending at 2^32; a `copyout` admitting read-only memory fails it, and the rwuio fixture fails when a read target admits it. These host and compiler gates establish the exercised arithmetic and publication contract; MPU enforcement, runtime resource peaks and board behavior remain separate. |
| `check-rp2040-break-guard` | Host tier. `sys/arch/rp2040/include/breakguard.h`, the break guard's region 7 encoding that `mpu.c` programs, compiles as strict C17 with warnings as errors under the host compiler, which executes it, and Arm GCC (syntax only; reported `SKIP` when absent). For every 32-byte guard base in the 192 KB window, breaks 31, 1 and 0 bytes below it, and stacks at the base, 1,055 and 1,056 bytes above it and at the window top, each taken from `p_saddr`, from the stack pointer and from both, an independent PMSAv6 match model (ARMv6-M ARM B3.5: SIZE at least 7, base aligned, SRD subregions) decodes RBAR and RASR and requires: covered bytes exactly [b, b+32) when armed and none otherwise, none below the exact break, none within 1,024 bytes below the stack, none outside the window, AP 010, XN, RBAR region 7 with VALID, the floor the systick retraction compares, and the fault-frame overlap test at 36 and 35 bytes below and 31 and 32 bytes above the base. Seven mutants must be rejected: subregion index from bit 8, inverted SRD, arming threshold one byte low, AP 000, a stack bound that ignores `p_saddr`, an overlap test one byte wide, and a 512-byte SIZE field. Writes `.build-logs/break-guard-contracts.json`. It establishes the arithmetic; the register writes, the exit-path hooks and silicon behavior rest on `mputest guard`, which lacks a board run so far. |
| `check-tty-layout-cross` | Arm GCC compiles the target `struct tty` layout assertions under strict C17 for Cortex-M0+. The object pins the 100-byte structure, four-byte alignment, the `t_flags`, `t_pgrp` and `t_ospeed` widths, plus the `t_flags`, `t_state`, `t_pgrp`, `t_ospeed` and `t_chars` offsets. A generated dependency file makes every consumed header part of incremental freshness. A 121-byte expected-size control must fail at the named structure-size assertion. The gate establishes target compilation and layout; tty runtime behavior and physical-board execution remain separate. |
| `check-console-c17-cross` | Arm GCC compiles `sys/arch/rp2040/dev/picokbd.c` and `lcdcons.c` as strict C17 (`-std=c17 -pedantic-errors`, `-Wall -Wextra -Werror`, `-O`) under the PICOCALC kernel's `PARAM` definitions and through a forwarding `machine/` directory (`tests/kernel/c17-machine`) that reaches the port's own headers, so `spltty()`, `splhigh()` and `splx()` are the PRIMASK operations of `sys/arch/rp2040/include/intr.h` and not the host tier's `hostintr.h` shims; a preprocessor probe asserts that definition and a second probe through the host tier's include setup must report the shim. The gate also compiles `tests/kernel/exec_layout_contract.c`, which pins the 284-byte `struct exec_params`, its four-byte alignment and sixteen member offsets, as strict C17. A 283-byte expected-size control must fail at the named size assertion, and an empty-struct fixture must fail with the compiler's `struct has no members` diagnostic. The gate establishes target compilation under the pedantic profile and the layout without executing code, and the production objects keep the GNU17 profile. |
| usr.bin/as/tests `test` | the a.out assembler, archiver and linker: Thumb encodings against GNU as, archive names and rewrites, a linked program |
| tests/rp2040/divider_ownership | the divider verifier's positive and negative fixtures, and the `--user-helper` check of `lib/libc/arm/gen/aeabi_div.S` assembled for Cortex-M0+: each of the two helper bodies must store the dividend (SIO offset 0x60) and then the divisor (0x64), spend at least eight modeled Cortex-M0+ cycles in ALU instructions or taken branches to the next instruction, load the remainder (0x74) and then the quotient (0x70), and keep every other divider or memory access, system call, call, breakpoint, push and pop out of that window. Nine mutants of the real source (one branch removed from the wait, result loads swapped, a CSR poll in place of a wait slot, `svc`, `bl`, `push` and `bkpt` inside the window, a wrong base constant, a helper symbol removed) must each exit 1 with the finding named for it. The four Thumb function symbols also require exact positive extents derived from distinct entries and the text boundary, with common ownership inside each alias pair. Six symbol-table-only controls reject a missing size, a short size, overlap, escape past text, a redirected alias and a cleared Thumb bit. The production fixture excludes literal pools; the separate arithmetic model keeps its literal pools outside each declared function extent. The cycle table is a model of the Cortex-M0+ Technical Reference Manual, so the check establishes the window's structure, not the divider's timing on silicon |

## qemu tier

`check-native-call-veneer` uses the production native assembler and linker to
build eight SRAM-to-flash call fixtures. Unicorn execution checks r0-r12,
stack arguments, return address, flags, and an eight-byte temporary stack
extent. Three controls clobber an argument, overwrite the wrong saved stack
word, or branch to an even address. ARM GNU assembler encoding must match the
native veneer bytes and reject a Thumb-2 MOVW control for Cortex-M0+.
Unicorn's selected Cortex-M0 model accepts that control in the measured version;
its execution therefore establishes behavior for the exercised sequence, while
GNU assembler supplies the separate instruction-legality check. Linux
`firmware.yml` owns this gate through `check-qemu` and installs `python3-unicorn`.
The gate requires Unicorn 2 or later, ARM GNU binutils, and built native tools.
The [native veneer record](../../../../docs/research/native-call-veneers.md)
owns the mechanism, replay command, and remaining shared-link integration work.

The object ABI gate reads the RP2040 syscall Makefile's expanded `SYSOBJS`
and assembles each generated wrapper in static and shared modes. It checks
each generated Thumb entry against its public syscall number in the master
and checks the errno relocation in each object. A control that encodes the
close number at the getpgrp entry must fail. The shared
objects enter one relocatable link with the specialized error-return wrappers
to check that the linker coalesces their error helper.

`check-libc-xip-object-abi` compiles production libc data owners into an
experimental PIC library and links five application layouts with executable-tail
state. ELF inspection and actual a.out conversion check BSS containment and final
end symbols; Cortex-M0 QEMU execution checks public object identity, initialized
pointers, callbacks, syscall error-state writes and null weak/absolute imports.
The syscall assembly checks cover a generated wrapper and the specialized
`pipe`, `_brk`, `ptrace` and `sigaction` wrappers in static and shared modes.
`DISCOBSD_SHARED_LIBC=1` selects GOT-based `errno` addressing through `r9`;
other defined values fail preprocessing, and an undefined selector retains
absolute addressing. Shared wrappers tail-branch through a literal Thumb pointer
to one hidden `__libc_shared_error` COMDAT group. The helper preserves LR, SP
and r9 and stores r0 through the process-local GOT before returning minus one.
Ptrace retains a separate errno GOT literal for its pre-call clearing path.
The gate verifies helper ownership and coalescing across five assembly inputs;
two calibrated controls reject public visibility and missing COMDAT flags.
Static objects stay free of the helper. QEMU invokes the shared error-return mechanism with an
error value; it does not execute the GizmoBSD supervisor call or establish
kernel error delivery. A static syscall error-path control also rejects an
absolute state reference. Eleven existing controls reject
incorrect addresses, GOT base, relocation, segment/end bounds, non-PIC
references, interposition, relocated fixed GOT entries, missing or conflicting
GOT ownership and unresolved strong imports. Linux
`firmware.yml` owns the gate through `check-qemu`; Python `pyelftools`, ARM GNU
tools, QEMU user mode and the built `elf2aout` converter are required. The
[experiment record](../../../../docs/research/xip-shared-libc/object-abi/README.md)
owns replay commands and evidence limits. Its runtime-only RWX process envelope
establishes neither MPU protection nor a production shared executable ABI.

`check-libc-xip-slots` compiles C17 and ARMv6-M assembly providers and gives
public callable slots ownership of their function symbols. The provider's
private alias retains its implementation entry; checked ELF32 symbol separation
changes its public definition into an import while preserving section contents
and relocation indexes. A weak function alias shares its owning slot. An
unlowered LTO input rejects; GCC lowers LTO to native relocatable ELF before
separation. Eight images cover both slot widths and ordinary and LTO compilation, each with and
without `-fno-semantic-interposition`.

The gate also compiles the libc signal wrapper and the two stdio providers in
static and shared modes. Static members retain their public owners. In shared
mode the three stdio implementations have separable aliases and the two signal
return instructions occupy their own four-byte section.

ELF inspection checks exact public Thumb addresses, eight- and twelve-byte function extents,
hidden implementation owners, complete GOT classification and state relocation
containment. A separately linked SRAM application imports only the public
symbols through `--just-symbols`. Unicorn executes 1,776 calls across two
independent state areas, three stack placements and three unsigned input
families. Calls cover six arguments, aliases, initialized and returned pointers,
cross-object calls and a flash-to-SRAM callback that calls the flash library.
Each call checks SP, r4-r11, stack arguments and inactive process state.

Eighteen controls reject missing implementation aliases, executable or raw LTO
inputs, mismatched implementation owners, non-function providers, omitted
separation, conflicting public definitions, inherited or incorrect symbol
extents, split alias slots, bypassed returned/initialized pointers, corrupted
argument registers and wrong slot targets in both encodings. Alias-group checks require a common
implementation section, address and extent. All application imports retain
their corresponding library addresses. Three controls also reject an alias
group whose individual pairs remain consistent, an unrelated private collision
as evidence of public interposition, and an incorrect application import address.
Each linker collision requires the named public symbol under the C locale.
Each rejection requires its named
diagnostic; an emulator setup failure fails the gate. Linux `firmware.yml`
owns this gate through `check-qemu`, with Python `pyelftools`/Unicorn 2 or later
and the ARM GNU toolchain. Sources and fresh receipts live in
`tests/libc_xip_slots` and `.build-logs/xip-callable-identity-*` respectively.
The [callable identity record](../../../../docs/research/xip-shared-libc/slot-identity.md)
owns the mechanism and residuals. The fixture supplies functional instruction
evidence; production ABI generation, flash fit, native imports, kernel admission,
lifecycle and physical-board qualification remain separate.

`check-libc-xip-rom` compiles every member in `rom_float_members` with GNU
Cortex-M0+ assembly and executes shared dispatch with Unicorn. The simulated
ROM lookup and CLZ service establish resolver and conversion behavior; they stop short of evidence for ROM floating-point arithmetic and silicon timing. Twelve
single/double and wide-integer dispatch layouts check cold publication, a second hot call,
argument registers, saved registers, return addresses and stack arguments.
The model makes flash read-only and clobbers caller-saved registers across its
lookup and CLZ services. Eighteen integer-conversion cases exercise all four CLZ consumers and both
narrow 64-bit integer paths. Ten malformed
or mixed-mode cases reject before ROM lookup. A compiled mutation removes the
GOT limit check; a memory-read hook rejects the resulting out-of-range load,
even when later pointer validation also rejects the descriptor.

`DISCOBSD_SHARED_LIBC=1` selects the shared ROM assembly. Descriptor byte 7
uses bit 7 for function-table selection, bit 6 for shared mode, and bits 0--5
for the minimum ROM version. Its first word holds a GOT displacement with an
`R_ARM_GOT_BREL` relocation. Static descriptors keep their absolute cell word
and existing version interpretation; a static resolver rejects the shared
marker as an unsupported version floor. A shared resolver requires the marker,
checks offset alignment and the linker-defined `__libc_got_size` bound, checks
the resulting slot address before loading, and applies the existing aligned
user-window check to the cell before publication. The linker defines
`__libc_got_size` as `SIZEOF(.got)`, with word-aligned GOT entries. Startup must
establish `r9` and relocate each state-owned GOT cell before any hot dispatch.
The hot path trusts that initialized state. The experimental selector lacks production shared-mode wiring and a kernel admission claim.

The gate uses Python `pyelftools` and `unicorn`, ARM GNU tools, and the linked
fixture in `tests/libc_xip_rom`. Linux `firmware.yml` owns it through
`check-qemu`. Receipts and ELF files remain under `.build-logs/shared-rom-*`.
Physical ROM behavior, shared signal/fork/swap execution and performance remain
separate qualifications.

The QEMU checks in this tier run **user-mode** qemu, which is not an emulated machine.
qemu-arm loads one Arm program and translates its instructions on the host
processor, turning each Linux system call the program makes into the host
kernel's. It never boots this kernel and cannot: the guest's kernel is the
one already running the runner. What the tier therefore proves is that a
piece of Arm code computes what it should, which is exactly the right tool
for an instruction sequence and the wrong tool for a system call.

Full-system emulation is the other thing, and for this port it means
Renode: a modelled RP2040 that resets into the real boot ROM and runs this
kernel. `check-renode` uses it. See the Renode tier below for how far it
gets and why.

`tools/qemu-arm.mk` holds the resources every qemu-user gate shares. Its
`QEMU_ARM_CPU` selects the CPU model: `cortex-m0` is ARMv6-M, so a Thumb-2
instruction raises SIGILL and an unaligned load raises SIGBUS, as on the
RP2040's Cortex-M0+, where qemu-arm's default model accepts both.
tests/qemu_cpu_model keeps that claim measured. Every gate that runs a
program under qemu-arm runs it on that model: tests/libc_contracts,
tests/libbn, tests/libcalc and usr.bin/calc through `QEMU_ARM_RUN`
(`qemu-arm -cpu ${QEMU_ARM_CPU}`), tests/rp2040/uarea_exchange through the
same variable, usr.bin/smlrc through `QEMU_ARM_CPU` in `tests/run.sh` and
`tests/fuzz.sh`, and tests/qemu_aout through `QEMU_ARM_CPU`. A different model
is chosen with `QEMU_ARM_CPU=<model>` on the make command line; the emulator path stays in `QEMU_ARM`, which holds the path alone.
`docs/research/qemu-thumb1-test-tier.md` records the survey of further gates,
the GizmoBSD a.out loader prototype and the whole-kernel emulator options.

tests/rp2040/uarea_exchange assembles the u-area exchange loop cut from
locore.S between its markers and runs it under qemu-arm, checking every
exchanged byte. The same gate also links each port's complete locore
with a context fixture. Cortex-M0 and Cortex-M4 runs check the zero
return, registers r4--r11, saved SP and LR, and the return of one after
both an in-place resume and a u-area exchange. The exchange checks both
process owners, both `p_addr` updates, and the last word of each area.
A changed resume result must exit with the return-value assertion
status. The tests exercise ARM instructions in qemu-user. Interrupt
masking and live scheduler interaction belong to the kernel boot evidence.

tests/rp2040/divider_helpers assembles `lib/libc/arm/gen/aeabi_div.S`
with `DIVIDER_MODEL` and runs the four AEABI division helpers under
`qemu-arm -cpu cortex-m0` over every pair of 210 edge operands (zero, one,
all-ones, `INT_MIN`, `INT_MAX`, every power of two with its neighbors and
negations) and 16,000 seeded random pairs, comparing quotient and remainder
with the software helpers the library used before the hardware divider
(`reference_div.S`) and with a restoring division written from C99 6.5.5.
The same pairs exercise the public `div` and `ldiv` structures for every
defined C division, excluding zero divisors and the minimum divided by minus
one. The Cortex-M0 remainder-offset control must exit with status one and
report a mismatch for each public function. The Cortex-M4 build also checks
the returned structures using the code generated for its instruction set.
qemu-user lacks the SIO block, so the model replaces only the base address and
the eight-cycle wait: the helper still stores to offsets 0x60 and 0x64, loads
0x74 and then 0x70 from a RAM block, and a model step computes the unsigned
quotient and remainder between them. The harness poisons the block before each
call, counts a zero divisor that reaches the divider as a failure, requires
r4 through r11 unchanged and every other word of the block untouched. Eleven
mutants (remainder sign, either zero guard, swapped result offsets, the signed
alias, quotient sign, the zero-divisor remainder, a clobbered callee-saved
register, a missing wait, a wrong magnitude mask) must each fail. The run
establishes the helpers' sign, zero-divisor, `INT_MIN`, register-preservation
and operand/result-order behavior against the divider contract of datasheet
2.3.1.5; it does not establish the eight-cycle wait, the divider's arithmetic
or overflow behavior, or the user MPU grant, which only a board run shows
(tests/rp2040/divtest). `check-m4` in the same directory runs the machine's
selected source for STM32 (`DIV_SRC` of lib/libc/arm/gen/Makefile, the
SDIV/UDIV helpers in `aeabi_div_idiv.S`) as a Cortex-M4 program under
`qemu-arm -cpu cortex-m4` with no divider model, against the same oracles,
and requires the RP2040 SIO helper built for that CPU (which faults at
0xd0000000) and a helper with a wrong remainder to fail. usr.bin/smlrc's suite compiles each test with the
Thumb-1 back end, links it against a copy of the tree's libc with the
Boot ROM float members and `aeabi_div.o` removed (qemu-arm leaves address 0x10 and the SIO block at 0xd0000000 unmapped, so libgcc's soft-float and
software division stand in) and the Linux syscall layer in
tests/qemusys.c, and compares the output; `REQUIRE_QEMU=1` refuses the
link-only run the tier would otherwise silently accept. `t18_stdio` consumes
the expanded public stdio and directory headers, checks their target layouts
and stdio behavior, and links under the evaluated production policy. A copied
archive whose `filbuf.o` changes each successful refill byte must fail the
fixture's first input assertion; the restored archive must pass, and the link
map must name `filbuf.o`, `ungetc.o`, `scanf.o`, `doscan.o` `closedir.o`, `fprintf.o`, `vfprintf.o` and `fputs.o`.
The directory consumer checks the int return and EBADF through the Linux
close-error translation seam. `t22_timewidth` reads the tier's fixed
clock, 0x90000000, through the 32-bit names from the Smaller C object and
through a cross-compiled companion's 64-bit wrappers, and requires both to
read it as the same time after 2038. `t23_timeconvert` converts the counts
0, 2147483647, 2147483648, 2415919104, 4294967294 and 4294967295 with the
tree's `gmtime`, `asctime` and `timegm` at the 32-bit view, where `time_t`
is the kernel's unsigned count, against `asctime` lines CPython's
`datetime` gives, and orders each after the one before; linked against the
libc.a of the parent revision, whose `time_t` was signed, it prints 1901,
1910 and 1969 for the last four. The test proves
native parser/code-generator acceptance after host preprocessing and qemu-user
execution above the Linux syscall seam. It does not prove on-device
preprocessing or board loading and execution, and it links the ELF
`lib/libc.a`, built from the sources and flags of the board's a.out archive,
which GNU ld cannot read.

`usr.bin/i86` `check-qemu` compiles `cpu.c` and `mem.c` of the PC emulator for
ARMv6-M at `-O2`, the optimization the target build gives `cpu.c`, links them with
`tests/sstrun.c` against newlib and `tests/libbn/qemu_support.c`, and executes
the 4,485 sampled 8088 vectors and the 3,047 sampled 80286 vectors under
`qemu-arm -cpu cortex-m0`. It establishes
the Thumb-1 code of the interpreter against the hardware-captured states; every
page is resident, so the page store and the GizmoBSD a.out are outside the run.

## flash-id tier

`check-flash-id` runs tools/pico-sdk/check-flash-id.sh, which builds the
two SRAM-resident board probes, flash-id in tools/flash-id and
flash-semantics in tools/flash-semantics, against a Pico SDK and asserts
that each no_flash image still links and still fits SRAM. It stands
outside `check` for the reason the Renode tier does: it wants cmake and an
SDK this tree does not carry.

flash-id reads the flash chip's JEDEC identity and unique id.
flash-semantics measures what a model of that chip has to reproduce: the
status register's WEL after 0x06 and 0x04, WIP and its duration across a
sector erase and a page program, the erased state, that a program only
clears bits, page wrap at 256 bytes, and the JEDEC and SFDP answers. It
erases and programs a fixed 4 KiB sector at flash offset `0x1f000` and
leaves it erased. The probe build checks SRAM placement. The board runner
`tools/flash-semantics/run-on-board.sh` refuses before accessing a device.
Board execution requires an explicit one-run arming token, a bound target
board, and verification that its installed image leaves the sector available
for destructive testing. The historical report for the measured board is
recorded in the notes repository's DEVICE.md and cited by
docs/research/renode-rp2040-upstream-reports.md.

tools/pico-sdk/sdk-path.sh resolves the SDK from `PICO_SDK_PATH`, then
tools/pico-sdk/vendor/pico-sdk, then a pico-sdk beside this tree in the
same workspace, then /usr/share/pico-sdk, /usr/local/share/pico-sdk and
/opt/pico-sdk, and names every candidate it checked when none is usable.
The packaged paths are named because a package that installs the SDK also
exports `PICO_SDK_PATH` from a profile snippet, and a profile snippet
reaches a login shell alone: a systemd unit, a cron job or a container
would otherwise be told to fetch an SDK the disk already holds.
It tests for `lib/tinyusb/src/tusb.h` rather than for the directory,
because a clone whose submodule is not initialized otherwise passes the
guard and fails inside CMake. tools/pico-sdk/fetch-pico-sdk.sh writes that
vendor copy, pinned by commit rather than by the 2.3.1 tag, and initializes
only lib/tinyusb.

The probe sources are tools/flash-id and tools/flash-semantics, or the
directories `PROBE_DIRS` lists; each CMake project is named after its
directory with `-` replaced by `_`. A missing SDK or a missing probe is
`not run` rather than a failure, so the gate reports a broken workspace instead
of a broken build. `SRAM_BYTES` and `STACK_MARGIN_BYTES` override the
budget so the size branch can be calibrated against an image known to be
too large.

tools/bench-flash-id-build.sh measures this route against two others and
uses the same resolver, so the benchmark and the gate cannot disagree about
which SDK they mean; docs/research/flash-id-build-routes.md carries the
numbers.

## Renode tier

`check-renode` runs tools/renode/check-boot.sh, which boots the UART0
console kernel from the real RP2040 boot ROM, asserts the console through
the device probe, logs in, runs `uname`, reads a file through a symbolic
link used as a directory (`cat l/file` with `l` naming `ab`, a path namei
shifts one byte inside its own buffer), runs five ps listings as operator, tries to
open the kernel memory devices as operator, runs fstat on the shell and on init, `sysctl kern.capacity`, `mputest` and `mputest residue`, reads core 1's
state, then holds the Renode log to a fixed set of warning classes.

The process-list stage runs `ps -A -o pid= -o comm=` and requires exactly
one row each for pid 0 (`swapper`), init, `update`, the operator's shell and
ps itself, and no pid twice. While ps runs, ps and pid 0 are resident and
init, `update` and the shell are swapped out, on the swap device in the
PICO_UART kernel and in the SwapRAM pool in the union kernel of
`check-renode-union`, so a reader that loses any residency state loses a
row. The BSD listing of `ps ax` must then hold init with a processor time
and `[init]`: init belongs to root, so the kernel withholds its arguments
from operator. The image built before ps read the kernel's process records
was run as the known-bad input, and the stage failed with no row for pid 0;
that ps read user areas through /dev/mem and /dev/swap and dropped the
resident pid 0 and ps rows on every boot and a folded-swap row on some.
With no selection, `ps` and `ps -o pid= -o comm=` must each list ps
itself: the shell's terminal is the console, whose sessions carry the
device the redirector substitutes, so ps must match the caller's terminal
by that device rather than by `/dev/console`'s own number. An image whose
ps compared `/dev/console`'s number failed the stage, printing only the
header line. `ps -o pid= -o stime= -o etime= -p 0` must then print `-` for
both times, since only fork sets the start time and the swapper's record lacks one; a ps that formats a start of 0 failed the stage, printing
`0 Dec31 20770-04:55:49`.

The kernel memory device stage follows from the same operator shell. The
image ships `/dev/mem`, `/dev/kmem` and `/dev/swap` mode 0640 root:kmem and
no set-group-id program, and the stage requires a direct open of each
device from the shell to fail while the process-list stage has listed
every process without them. An image with the devices mode 0664 in group 0 (wheel, which
holds operator) was run once as the known-bad input: all three opens
succeeded and the stage failed. The typed loop stays within the 126-byte
`ED_MAX` line of `bin/sh/edit.c`.

The fstat stage follows from the same shell. `fstat -p $$` must list the
shell's working directory as a `dir` row and its standard input, the
console, as a `chr` row, under the operator's name and the shell's pid.
While fstat runs the shell is swapped out, to the swap device in
PICO_UART and to the SwapRAM pool in the union kernel, so the kernel reads
its descriptor table through the user-area reader. `fstat -v -p 1` must
then name the refusal of init's descriptors and omit the row for pid 1.
An image whose fstat read `/dev/kmem` was run as the known-bad input: it
printed `/dev/kmem: Permission denied` and the stage failed with no `wd`
row.

After the residue probe the shell catches the SIGTERM it sends itself
(`trap` takes numbers below 26 only, `bin/sh/defs.h`), so the kernel builds a signal frame on the
user stack and returns through `sigreturn`; `sig-caught` must print. The
u-area row of a final `kern.capacity`, read after the faults, exec, swaps
and signal of the whole run, must then show a nonzero kernel-stack peak,
free bytes left and `saturated 0`.

The core 1 stage waits five seconds and requires `machdep.core1=1` with
zero restarts, zero faults and zero stalls. The model has a second CPU that
runs the same boot ROM and an inter-core FIFO, so a pass means the ROM's
launch protocol completed against `core1_launch()`, core 1 reached its loop
in SRAM, and the rings carried each ping and its answer; two unanswered
pings would have shown as a restart. A PICO_UART kernel whose core 1 never
answers was run once as the known-bad input and failed the stage with
`machdep.core1=3` and three restarts. The stage then becomes root and
writes 300 to `machdep.core1_stall_ms`, which masks core 0's interrupts for
300 ms with no section declared, and requires `machdep.core1_stalls=1` with
still no restart: core 1 saw the tick record stand still against the
model's timer and counted it once. The model's power-on state machine
stores `FRCE_OFF` with no effect on the second CPU, and its `SYSCFG` decodes
`PROC0_NMI_MASK` with no behavior, so a restart, the probe and the hang
reset are outside what this tier exercises; `check-core1-emulation` covers
them at its own class. It stands outside `check` because it wants three things this tree
does not carry, and reports whichever is missing by name: the models
`tools/renode/fetch-renode-rp2040.sh` clones and builds, a PICO_UART
kernel, and a flash image. The root Makefile passes the selected board's
`${FLASHBIN}` (`flash.bin` for `BOARD=PICO`, `flash-${BOARD}.bin`
otherwise); every kernel boots every board's root.

The third-party models are built against whichever Renode is installed, so
the gate names both before it runs anything: the emulator build it found and
the commit the models are pinned at. On a developer host a build other than
the one it was last verified against is a note rather than a refusal,
because a newer emulator is the ordinary case; what matters is that a gate
which starts failing after a package upgrade says so instead of sending the
reader into the kernel. It was last verified against Renode
1.17.0+20260907gitf1dd1b4af, recorded as `VERIFIED_RENODE` in check-boot.sh
and check-picocalc.sh.

Firmware CI pins that release. The `firmware/renode` job downloads the
`renode-1.17.0.linux.tar.gz` asset of release v1.17.0 (`RENODE_VERSION` and
`RENODE_SHA256` in .github/workflows/firmware.yml), checks its SHA-256,
unpacks it under /opt/renode, where the models' Peripherals.csproj expects
`bin/`, and installs the 9.0 dotnet SDK the fetch script retargets the models
to. `tools/renode/check-renode-pin.sh` then fails the job when the unpacked
build differs from `VERIFIED_RENODE`, when the two gate scripts name different
builds, or when the build is not one of `RENODE_VERSION`, so the pin and the
verified build move together. The models are fetched at the commit
`fetch-renode-rp2040.sh` pins. The models' platform file applies Renode's
RP2040 register description by URL, which makes every emulator start depend on
that server; the fetch script downloads the archive once, requires its pinned
SHA-256, and rewrites the platform file to the unpacked local copy, and the
job caches the archive under a key derived from the script. The four Renode gates run in that job after
the board-build tier, reuse its PICO_UART, PICO_DIAG, PICOCALC and
PICOCALC_LEAN kernels and flash image, and upload the Renode logs and UART0 transcripts as
the `renode-results` artifact. The gates still stand outside `check`: a
local run names the missing emulator or models instead of failing.

tools/renode/machine.resc builds the machine and stops there. boot.resc
includes it and adds a socket console and a GDB server for a person;
check-boot.py includes the same file, so the machine someone debugs is the
machine the gate asserts on.

check-boot.py and check-picocalc.py drive Renode through its console
monitor on stdin (tools/renode/renode_monitor.py): each monitor command is
followed by an `echo` of a numbered marker, and virtual time advances in
half-second `RunFor` slices between checks. The UART0 gate captures the
console through the UART model's file backend and types through its
`WriteChar`, and matches each expected line after the previous match, so
the lines must arrive in order. No process listens on a socket, which
lets both gates run on a host that refuses listening sockets and runs without Robot Framework or a virtual environment.

The run writes its Renode log and the UART0 transcript under
tools/renode/vendor/results/boot, and check-boot.sh runs
tools/renode/check-warnings.py over the log when the driver finishes. The models warn wherever they fall short of the silicon, and a
boot that reaches a shell still produces some thirty-six thousand of them,
so the gate cannot forbid warnings; tools/renode/warning-classes.txt names
every class the boot is known to produce, says what the model is missing
and what the kernel sees because of it, and caps how many times each may
appear. tools/renode/boot-warning-classes.txt, read first by check-boot.sh
alone, carries the ceilings of the eleven flash re-entry classes for a run
whose clock stage compiles a program on the target: about 7,840 re-entries
against a ceiling of 12,000. An unlisted class fails, and so does a listed one over its ceiling,
and any line the models log at error level fails on its own, because a clean boot to a shell logs zero such lines.
Three classes mark state the kernel reads and gets wrong -- RESETS is
absent so RESET_DONE reads back all-ones, XIP_CTRL:FLUSH is decoded with no
behavior, and SYSINFO:CHIP_ID answers from the SVD reset value, which is
why the banner reports manufacturer 0x000 where silicon reports 0x493. The
rest are pins and bits nothing reads back. Ceilings ratchet down as the
models improve.

The PL011 model follows datasheet 4.2.6.3 for the transmit interrupt (patch
0009): a 32-entry level counter drains one character per character time, and
the Transmit raw status is set only when the level falls through the TXIFLSEL
trigger, so a driver that writes one byte per call and waits for the interrupt
stalls under Renode as it does on the board. A write to a full FIFO is
discarded before it reaches the UART backend and leaves the level unchanged. A model that differs from the
datasheet hides the defect it differs on, so the known divergences are named
with the host test that covers each:

- The SD card model never sets CCS; `tests/picocalc/sdspi_test.c` (sdhc)
  covers the high-capacity card path.
- The ST7365P model reads zeros, since it lacks an SDO model; a panel read command returns only zeros under Renode.
- The I2C keyboard model queues 16 characters, so TypeLine of a longer line
  drops the rest; split a longer line across calls.
- The PL011 receive FIFO holds one entry (the model's `fifoSize` default)
  where silicon holds 32, so the receive interrupt asserts on the first byte
  rather than at the RXIFLSEL level. The model never sets the receive-timeout
  status (`Interrupts.ReceiveTimeout` is declared and never raised), so at
  depth 32 a lone keystroke below the level would leave the interrupt unraised; the
  depth stays 1 until the model times out a partial FIFO. No host test
  covers the receive path: `tests/picocalc/uart_test.c` models transmit
  only.

The login test reads `kern.capacity` first (a kernel without `CAPACITY_STATS`
must refuse it) and asserts the versioned ABI size,
all five retained fixed-table limits, and the 3,072-byte u-area geometry. The
dynamic occupancy and watermark values remain observations from one emulator
workload rather than evidence for smaller limits. The login test then ends
with the MPU's deliberate fault test. The probe test
asserts the `mpu:` banner line, which is MPU_TYPE and MPU_CTRL read back
after sys/arch/rp2040/rp2040/mpu.c programmed its three regions; the login
test then runs usr.bin/mputest, which forks children that read kernel RAM,
kernel text, SIO CPUID, four words of the unstriped SRAM aliases at
0x21000000 and the XIP cache-as-SRAM window at 0x15000000 from unprivileged
code and expects SIGSEGV for each while the divider beside that CPUID reads
and divides, and asserts
`MPUTEST OK (mpu on)`. `mputest residue` follows: it fills the span
between the image and its stack, execs, and asserts `RESIDUE OK`, which
holds only when exec_clear has zeroed that span. Renode's Cortex-M0+ implements the
region registers, so the emulator decides the register-level claim and the
fault path; the board run decides the silicon. MPU.md has the map.

The clock stage sets the clock to 2046-07-23 as root, a count with bit 31
set, and requires `date -u` to read 2046, `touch -t` and `ls -l` to show a
2045 file time and a 2046 creation time, and `sysctl -n kern.boottime` to
print a number. It then writes a two-line C source with `echo`, compiles
it with the image's `/usr/bin/cc` (Smaller C, the tree assembler and
linker, `/usr/lib/libc.a`) and requires the program's `ctime()` line to
read 2046, which executes the board archive's `ctime.o`, `tzset.o`,
`timezone.o` and `asctime.o` on the emulated CPU.

What `check-renode` does not decide is SSI concurrency. `Create Terminal
Tester` pauses the emulation at every wait, which serializes the two CPU
threads enough that a race between them rarely fires: the suite passed
against a model whose BUSY flag latched and hung every free-running boot.
The measurement that decides it is a free-running `RunFor` with no tester
attached, recorded in emulation.md.

## Renode union kernel tier

`check-renode-union` runs tools/renode/check-boot.sh with `PICOCALC` as the
kernel configuration. That kernel is the union image
`docs/research/rp2040-single-kernel.md` proposes: it links every PicoCalc
driver and takes its board and console from the descriptor in its `.board`
section (`sys/arch/rp2040/rp2040/board.c`). The compiled descriptor names
the PicoCalc with its panel console, which the UART0 machine does not
model, so the gate boots a copy whose descriptor
`distrib/rp2040/mkboarduf2.py --flat --board=PICO_UART` rewrote to a bare
Pico with the UART0 console. The patcher accepts a flat image with exactly
one 256-byte block that starts with the descriptor magic, so a union kernel
without its `.board` section stops there by name.

The stages are `check-renode`'s through the exec residue probe, with the
banner naming `PICOCALC`, which carries `CAPACITY_STATS`: its
capacity stages assert the record as `check-renode` reads it for PICO_UART,
and a mutant of the gate that expects the refusal there fails.
`check-renode-union-lean` boots `PICOCALC_LEAN`, which omits both options,
through the same descriptor patch: its capacity stages read the refusal
instead of the record (`sysctl kern.capacity` must print `kern.capacity:
value is not available` and the u-area row must be absent), and a mutant
that expects the record there fails. `check-renode-union-diag` boots
`PICOCALC_LEAN_DIAG`, PICOCALC_LEAN plus the two options, and asserts the
record; the hosted firmware job runs it under full gates, after the lean
tier. The core 1 stages run for
`PICO_UART` alone: the PicoCalc configurations link no `core1.c`, so they lack the `machdep.core1` node, and a union image that replaces the PICO
kernel needs the `core1` option first
(`docs/research/rp2040-single-kernel.md`).
The probe stage adds what the descriptor decides: `uart0: pins tx=GP0/rx=GP1,
console` and then `uartusb: CDC-ACM on the USB device controller, interrupt
5` between the watchdog line and `fl0`, and no console line that starts with
`lcd0:`, `kbd0:`, `psram0:` or `sd0:` before the swap size. Two inputs
calibrate those assertions. The kernel with its compiled USB console
descriptor fails the probe stage with no banner on UART0. A copy whose
descriptor names the PicoCalc board with the UART0 console prints all four
PicoCalc device lines and fails on `lcd0:`.

The log is held to tools/renode/warning-classes.txt plus
union-warning-classes.txt. The models lack a USB device controller, so
`usbinit()` writes five `USBCTRL_REGS` registers and the `SIE_CTRL` set
alias into nothing, once each. The attach still returns because its one
wait reads `RESETS:RESET_DONE`, which the platform answers all-ones from the
SVD tag.

The gate establishes that the descriptor selects the console and the device
set at run time in the image that would ship, under Renode's peripheral
models. USB enumeration, the PicoCalc path of the same image (the PicoCalc tier boots the PICOCALC kernel) and either board's silicon stay outside its claim; those are board runs. The transcript and log
land in tools/renode/vendor/results/boot-union.

## Core 1 emulation tier

`check-core1-emulation` runs tests/core1/check-emulation.sh on the built
PICO_UART kernel (`CORE1_EMULATION_BOARD` selects another). It stands
outside `check` because it needs Unicorn under `${PYTHON}`, which the
portable tiers do not.

tests/core1/emulate.py loads the kernel ELF and runs its machine code
unchanged on two Unicorn Cortex-M0 instances that share one SRAM buffer.
The core 0 instance maps the kernel's flash and executes `core1_init()`,
`core1_poll()`, `core1_park()`, `watchdog_site()` and `NMI_Handler()` as
the scenario calls for them, with `timeout()` and `untimeout()` replaced by
a model of one pending callout. The core 1 instance leaves flash unmapped, so one
fetch or load from the execute-in-place window ends the run. A register
model stands in for the SIO FIFOs, the boot ROM's half of the launch
protocol, `PSM.FRCE_OFF`, `TIMERAWL` and `TIMER.INTF`, `SYSCFG`'s NMI mask,
`RESETS`, the watchdog, and each core's SysTick and `WFI`. Structure
offsets come from the ELF's debug information.

Eleven scenarios must pass: launch and thirty answered pings with core 1
waking once per 10 ms; two 300 ms stalls probed once each, with the stacked
PC and LR taken from an MSP frame and a PSP frame; twenty declared 400 ms
sections with no probe; a hang reset at 4 s carrying the answered PC and
LR; a hang whose probe goes unanswered recorded as zeros; a declared
section that never returns reset with its own record intact; a silent core
1 restarted with backoff and then left parked; a park from the running
state; a boot ROM that never answers; one that echoes wrongly; and a
completed handshake behind which core 1 never runs. Core 1's stack is
painted at each launch, and the run fails when fewer than 64 bytes of it
stay untouched across all scenarios.

The gate then calibrates itself. It builds a scratch tree of symbolic links
around a copy of the board's build directory, changes one source line
there, rebuilds the kernel with the board's own Makefile, and requires the
emulation to fail with exit 1. Seventeen such kernels must be rejected, and
the unmutated scratch kernel must pass first. The run prints each
rejection's reason. Writing the gate found one defect: a launch whose
echoes were always wrong never consulted its deadline.

This is emulation of the linked instructions against registers modeled
from the datasheet. Silicon timing, the real boot ROM, NMI delivery through `PROC0_NMI_MASK` and SRAM write ordering between two real cores stay outside its claim. `sys/arch/rp2040/doc/CORE1.md` lists the board
procedure that would.

## Kernel functions under Unicorn

`check-unicorn-kernel` runs tools/unicorn/check_kernel_functions.py on
`sys/arch/rp2040/compile/${KERNEL_CONFIGURATION}/unix.elf` (PICO when
`KERNEL_CONFIGURATION` is unset). It stands outside `check` and every
aggregate because it imports Hypothesis, which `firmware.yml` does not
install; Unicorn, capstone and pyelftools are the other modules. The
measured versions are Python 3.14.4, Hypothesis 6.151.5 (apt package
`python3-hypothesis`), Unicorn 2.1.4 (`python3-unicorn`), capstone 5.0.7
(`python3-capstone`) and pyelftools 0.32 (`python3-pyelftools`).

tools/unicorn/kernel_emulator.py loads every `PT_LOAD` segment of the
linked image at its address, flash read and execute only, SRAM read and
write only, and calls one function by the AAPCS: four register arguments,
the rest on an 8-byte aligned stack, and a return trap outside the RP2040
map. Each call starts with fresh values in r1-r3 beyond its arguments,
r12 and the NZCV flags, so code cannot borrow a previous call's register.
A modeled callback returns the same way an AAPCS callee may: r1-r3, r12 and
the flags hold fresh varied values afterward, so code that keeps live state
in one of them across the call fails. Before the properties run, the gate
calls six synthetic Thumb functions that call back (one saving its arguments
in r5-r7, five returning r1, r2, r3, r12 or the Z flag after the callback) and
requires the model to pass the first and expose each of the others.
A call fails on a fault, an instruction budget overrun, a stop away
from the trap, a changed stack pointer or r4-r11, an unaligned halfword
or word access (ARMv6-M faults one; Unicorn performs it) or any data
access outside the
byte-exact spans its property allows (the input, the structure fields,
the bytes already produced, the output span, the stack and flash reads),
both checked only in a call that installs a policy: the helper that builds
a test input (the heatshrink encoder run) runs with no access hook;
every scratch buffer also sits between unmapped guard pages. Unicorn
2.1.4 executes Thumb-2 instructions (RBIT, MLA, ADD.W, UDIV) under its
`UC_CPU_ARM_CORTEX_M0` model, so the model alone does not confine
execution to ARMv6-M: a block hook disassembles each translated block
through capstone and fails the call on a 32-bit encoding outside BL, MSR,
MRS, DMB, DSB and ISB, on an MRS or MSR naming a special register ARMv6-M
lacks (only APSR, IAPSR, EAPSR, XPSR, IPSR, EPSR, IEPSR, MSP, PSP, PRIMASK
and CONTROL pass; BASEPRI, BASEPRI_MAX, FAULTMASK and the DSP APSR masks
fail), and on the 16-bit ARMv7-M encodings CBZ, CBNZ and IT. The gate first
shows that hook refusing RBIT, then sorts a probe of nine accepted and
seven refused encodings.
A function pointer argument names a `bx lr` stub whose code hook runs a
Python model of the callback.

| property | function | reference |
| --- | --- | --- |
| differential | `hsx_dec_run` | tools/unicorn/heatshrink_model.py, written from the stream layout in `machine/hsx_decoder.h`; lookahead 1 to 8, input in chunks, linear and ring output, a second call after a stall producing nothing |
| memory | `hsx_dec_run` | arbitrary bytes under the same calls; only the access policy, the fault and budget checks and `n <= room` apply |
| round trip | `hsx_dec_run` | the linked `heatshrink_encoder_*` stream decodes to its input through the model and the kernel |
| contract | `hsx_expand` | `machine/hsx_decoder.h`: 0 exactly when the stream yields `rlen` bytes, `*crc` equal to `zlib.crc32`, `fill()` asked only for `[off, off + clen)` into the stage, -1 when `fill()` fails; the work buffer is read only where the kernel or `fill()` defined it (the structure fields, the window slots written so far, the current chunk of the stage, none of an earlier chunk) |
| CRC-32 | `crc32_update`, `board_crc32_run` | `zlib.crc32` from any start value, and the check value 0xcbf43926 of "123456789" |
| bstring | `bzero`, `bcopy`, `bcmp` | `share/man/man3/bstring.3`; `bcopy` on disjoint spans, as the machdep.c comment limits it |

The model also checks itself: a token list Hypothesis draws, serialized
and decoded, equals the bytes the tokens stand for. Hypothesis runs with a
fixed seed (`--seed`, 20261115 by default), no example database and no
deadline; a failure prints the seed and the `--only` command that repeats
it. Each property runs on a fresh emulator, so its call count, which varies
the caller-saved registers, and its whole call sequence are the same in a
full run and under `--only`; the PASS line prints the call count and a
digest of every call and callback (name, arguments, result).
`check-unicorn-kernel` runs `bcmp` after `bzero` and alone and requires one
digest (a shared emulator made the two differ: 600 calls against 300). Every
`--only` name must match a property name in the table; an
unknown name exits 2 before the kernel is read, so a filter never selects
zero properties and passes. `check-unicorn-kernel` first runs two filters
(one unknown name, one valid name beside an unknown one) and requires exit
2 from each.

Calibration follows each property. Every conditional branch of the
function under test is inverted, and every other instruction except push,
pop and the return replaced by NOP, one mutant kernel at a time; for the
CRC properties the one `crc32_nibble` table both functions' literal pools name
is corrupted too, and an image with another count of tables is a setup
failure. A property calibrates only when it kills a mutant in the
failure class of its obligation: a wrong result for the differential, round
trip, CRC and bstring properties, an access violation, fault or misaligned
access for the memory property, and both a wrong result and an access or
contract breach for `hsx_expand`. A kill by an instruction budget, a
callee-saved register or an exception of another class does not count toward
those, and the run prints each property's kills by class. Each CRC property
must also be killed by the corrupted table.
With 300 examples per property and 150 per mutant, the PICO and
PICOCALC_PSRAM kernels took about ten minutes each (run together on a host
under load, GCC 14.2.1), almost all of it in calibration, and killed the
same mutants. Kills per property (killed of generated, then by class: a
wrong result, an access violation, alignment refusal or fault, and the
rest): `hsx_dec_run` differential 143/145 (79, 62, 2 budget); memory 93/145
(17, 73, 3 budget); round trip 123/145 (75, 47, 1 budget); `hsx_expand` 103/109
(42, 37, 24 contract); `crc32_update` 20/21 (10, 9, 1 budget) and
`board_crc32_run` 20/21 (10, 9, 1 budget on PICO; 10, 8, 2 budget on
PICOCALC_PSRAM), the survivor a `mov r8, r8` padding instruction; `bzero`
51/55 (19, 27, 4 budget, 1 flaky); `bcopy` 54/56 (18, 33, 1 budget, 2 flaky);
`bcmp` 23/28 (10, 11, 2 flaky). A flaky kill is a mutant whose result
differs between Hypothesis replays; it counts toward no class. The memory
property kills 17 mutants by its own result checks (`n <= room` and `d->pos`)
besides the 73 through the access policy, so a mutant that changes values
alone can still survive it. Inference from the disassembly, not a run:
the two differential survivors are equivalent mutants, since without
`cmp r7, #0` the entry takes the copy path with a zero count, and without
`cmp r2, #6` the refill runs early, which the `sh >= 0` bound keeps exact.
The run prints every survivor by function offset and instruction. The
inputs are bounded: streams of up to 500 bytes (1500 for `hsx_expand`), a
linear destination of up to 3000 bytes, in-contract parameters only. The
room of the first 48 calls on a stream is drawn; every later call asks for
all the space left, so each stream runs to its stall or a full destination,
and a decode past 1000 calls fails. Before that change a stream still
running after 48 calls ended the example with no further check; the default
seed reached that path in none of the 710 decodes of the two properties
that draw them (one run, Hypothesis 6.170.12 on the build host). Within the bounds no drawn stream made `hsx_dec_run` or
`hsx_expand` read or write a byte outside its contract, with one by-design
exception that the byte-exact work-buffer policy of `hsx_expand` makes
visible: once `dst` holds `rlen` bytes the loop decodes on through the
window to find a token past the promised length, and that decode reads
window slots no output has filled; any byte it produces fails the stream,
so the value read cannot reach a result, and the policy allows undefined
window reads only in that phase. Not drawn: `hsx_check()`
(sys/sys/exec_hsaout.h) admits any non-wrapping stream whose packed length
matches the file, so a hostile image can carry streams up to the 192 KiB
user window and a decoded length up to the window limit; the generator
stops near four stages, so stage counts past five, decoded lengths near the
window limit and 32-bit sums near wrap are covered by reading `hsx_check()`
(it refuses wrapping stream-length sums with `HSX_SIZEWRAP`; the cap on the
decoded length is not re-read here), not by a run. A
`fill()` failure is drawn (the first to fourth call, expecting -1).
`bcopy` is tested on disjoint spans only, since machdep.c leaves the
behavior on overlap undefined.

This is emulation of the linked instructions with no peripheral: it
establishes the functions' results and memory footprint for the drawn
inputs on the ARMv6-M instruction semantics Unicorn implements, nothing
about cycle counts, flash wait states or the board.

## Renode image identity tier

`check-renode-identity` runs tools/renode/check-identity.sh, which boots
the PICO_UART kernel four times on the selected board's root flash image
through the machine, console and virtual-time slicing of the UART0 tier.
tools/renode/check-identity.py derives the four kernels from `unix.bin`:
the file as built; a copy with one bit of the stamped CRC32 word (vector
entry 13) inverted; a copy with the first of the four padding bytes after
the board address word (0x100001C4) set; and a copy with the PicoCalc UF2
loader's stamp written over bytes 0x110-0x12B. The padding byte is covered
by the sum, zero in the link and read by nothing but the sum, so the kernel
boots unchanged while the sum moves; vector entry 12 holds the length and
is not a free byte. The checker
computes each copy's sum the way `tools/kernsum` does and requires
the exact console line of `image_identify()`: `image: N bytes, crc32 X` for
the built kernel and for the stamped copy, and the same line ending
`stored Y differs` for the two altered copies, with the stored value moved
in the first and the computed sum moved in the second. Each boot continues
through the storage probe. The built kernel is read and never written; the
copies live under tools/renode/vendor/results/identity.

`check-renode-identity` is the gate for the runtime `image_identify()` sum;
`check-rp2040-vectors` holds the build-time and host implementations of the
same function. The four boots calibrate one another: a kernel that prints `differs` for
every image fails the first and the fourth, and one that never prints it
fails the second and third. The built kernel holds zero in the stamp span,
so the fourth boot alone shows that `image_identify()` skips it; the second
stage is zeroed in the sum on both sides, so a kernel that covered it would
disagree with the host sum in the first boot. The claim is the emulated kernel's comparison over the flash model's
bytes; a board that reports `differs` is a separate evidence class and lacks a receipt.

## Renode table exhaustion tier

`check-renode-capacity` builds tests/rp2040/capacity_exhaustion and runs
tools/renode/check-capacity.sh, which adds `filetab`, `inotab` and `proctab`
under /tmp to a copy of the root disk image (`fsutil --add`), checks the copy,
wraps it with `flashimg` and boots the PICO_DIAG kernel on it through the
machine, console and virtual-time slicing of the UART0 tier. PICO_DIAG is the
lean PICO kernel plus `CAPACITY_STATS` and `SYSTRACE`; it boots from a copy
whose descriptor `distrib/rp2040/mkboarduf2.py --flat --board=PICO_UART`
rewrote to the UART0 console, as the union tier does, so its probe stage
expects `uartusb` and then `uart0` as the console. The target then boots the lean PICO
kernel (`sh tools/renode/check-capacity.sh ${FSIMG} PICO refuse`), which
omits `CAPACITY_STATS`: the gate must exit 1 at its first `kern.capacity`
read with the transcript line `FAIL kern.capacity rows before the runs: []`,
and `refuse` turns any other exit status or failure line into a failure of
the target, so the missing-record case is calibrated on every run (one extra
boot of about 11 virtual seconds). The shipped
images are read and never written, and the programs stay outside the root
manifest. tools/renode/check-capacity.py reaches a root shell, reads
`kern.capacity`, runs the three programs and reads `kern.capacity` again.
It requires `FILETABTEST OK`, `INOTABTEST OK` and `PROCTABTEST OK`, exit
status 0 and no `FAIL` line from any, a process, an inode and a file row
that each record a peak equal to the limit, a minimum free count of zero
and a failure count above the starting one, and a process occupancy equal
to its starting value. A `PROCTABTEST INCONCLUSIVE` verdict, swap exhausted
before the table, fails the gate, as does `INOTABTEST INCONCLUSIVE`, too
few free process or file slots for the holders.

`clistbound` runs after `proctab`. It stops its terminal's output
(`TIOCSTOP`), forks a writer of 60 numbered 20-byte lines that blocks at
the high-water mark, and sleeps while the driver types a `#` and 600 more
bytes into the stopped terminal, past `TTYHOG`, so the input is echoed
onto the stopped output queue and answered with a bell there once the
input queues are full. It then restarts output, reaps the writer and
discards the typed input the terminal still holds (`TIOCFLUSH` of
`FREAD`). The gate requires `CLISTBOUND OK`, no clist refusal across the
run, all 60 lines once each in order, and no echo of the typed input from
the shell in the slice after the exit. Input left in the terminal reaches
the shell's line editor, which redraws its whole line per byte, about
38 KB and 3.3 seconds of 115200-baud output for `TTYHOG` bytes; a command
typed meanwhile overflows `TTYHOG`, and `ttyinput()` drops the excess,
carriage return included (`docs/research/swapram-uart-echo-stall.md`).
The clist and buffer rows of the final
`kern.capacity` must show their failure counters unchanged across the run,
so no clist refusal and no `getblk()` wait for a buffer under the heaviest
file-system and swap load of any tier; their peaks are printed. The bound
was measured before it was made a gate: the clist pool peaked at 18 of its
32 blocks, 10 of them in use while output was stopped, with no refusal,
against a prediction of exhaustion from the echo and bell arithmetic;
why fewer blocks were held than that arithmetic gives is not established.

The image also carries the kernel-record readers under /tmp, from the
build: `vmstat`, `iostat` and `pstat`. As root, `pstat -i`, `-f` and `-t`
must print the inode table, the file table and the console terminal; then,
as operator, outside the kmem group, `pstat -T` and `-p`, `vmstat`,
`vmstat -s` and `-f`, and `iostat` must print their records, which readers
that opened `/dev/kmem` could not, and `pstat -i` must be refused with
EPERM.

The claim is the emulated kernel's table accounting, errno attribution and
recovery at the configured `NPROC`, `NINODE` and `NFILE`; it is the Renode
class of the process-table, inode-table and file-table exhaustion cases in
tests/rp2040/capacity-corpus.json, and the board class is
tests/rp2040/capacity_exhaustion/board_capacity_exhaustion.py. The gate
leaves the warning-class ceilings to `check-renode`, whose shorter run they
were measured on. An image without the programs fails the gate at the
first verdict line, which is the calibration of its reject path, and a
kernel whose `iget()` drops the inode failure note fails it on the inode
counter. The
composed image, the UART0 transcript and the Renode log stay under
tools/renode/vendor/results/capacity.

## Renode asynchronous system trap tier

`check-renode-preempt` builds tests/rp2040/preempt and runs
tools/renode/check-preempt.sh, which adds `preempt` under /tmp to a copy of
the root disk image, checks and wraps it as `check-renode-capacity` does,
and boots the PICO_UART kernel once per case through tools/renode/check-preempt.py.
Every case runs a loop that never makes a system call, so only the return to the
process through `userret` from the clock tick, the asynchronous system trap
of sys/arch/rp2040/rp2040/systick.c and syscall.c, can deliver its signal or
switch it out; a kernel without that path runs one loop forever, which is
why each case has its own machine. The cases and their pass conditions:
`alarm` ends on SIGALRM with status 142; `share` wakes a parent from
`sleep(3)` while two children loop and finds a nonzero count in each;
`intr` ends a loop with the interrupt character typed into UART0 (status
130); `regs` keeps sentinels in r1-r12 and lr intact across 200 handlers
that overwrite r8-r12, at sp 0 and 4 modulo 8 in two processes; `divide`
compares every SIO divider result of two dividing processes and their
handlers with a software division while a third process forces switches
every 2 ms; `altstack` runs a handler on an alternate stack of exactly
`MINSIGSTKSZ` bytes based 7 bytes past an eight-byte boundary and requires
the signal frame to stay inside it; `altstack-bss` puts the alternate stack in a static array in .bss, below the break, and requires the handler's `getpid()` there to return the process ID and the program to resume, which a kernel whose `user_entry()` reads every sp below the break as a stack overflow fails with status 139 (SIGSEGV; origin/main at 7f2d3f705); `execdiv` execs from a sequence that
left the divider DIRTY with known operands and requires the new image not
to find them; `divclean` has two processes leave their own divider values
with DIRTY clear and read them back under switches forced every 2 ms. origin/main at 4b3eaf6c fails all five (docs/research/rp2040-systick-ast.md
holds the calibration). The claim is the emulated kernel's trap path;
Renode's divider answers in zero cycles, so the eight-cycle window of the
silicon divider is a board receipt, a separate evidence class.

## Renode PicoCalc tier

`check-renode-picocalc-sdroot` runs tools/renode/check-picocalc-sdroot.py
on the selected board's kernel UF2 (`distrib/rp2040/unix-${BOARD}.uf2`,
the file the PicoCalc UF2 loader programs), flattened and stamped: vector
entries 4 to 10 carry the loader's stamp (0xe98cc638, 0x101fc000,
`/pico1-apps/discobsd`), and the 1536 KiB at 0x10020000 hold the byte 0xa5
in place of a Dhara journal. The gate is a stamped-kernel SD-root test, not
a loader-state test: flash bytes 0-255 stay the kernel's own second stage,
where the loader installs its own, so the loader's second stage, the XIP
exit and re-entry through it and `flash_ssi_restore()` after it are `not
run`. A fixture with the loader's bytes needs a capture of them from a
unit: the retained flash backup of a PicoCalc predates the loader
(its top 16 KiB are erased and bytes 0-255 equal the kernel's second
stage), and block 0 of the loader's release `bootloader_pico.uf2` (SHA-256
`e46bb44174f4f97b6b76ab932bb88881fbae807b1adb87744331d06a85a14a34`, release
number not recorded) differs from the kernel's second stage in six bytes,
the exit address word (0x101fc000 for 0x10000100) and the checksum word,
with the same SSI divider, so it is not shown to be what the 2.4.1 unit
carries. Renode's
`SD.SDCard` model holds a card laid out as the PicoCalc's card is: a type
0x0c entry from sector 2048, the selected board's SD root (`sdroot`) in
slot 3 as type b7, and a type 0x83 entry after it, 40 MiB in all. The
panel must show the banner, `root: started by the PicoCalc loader, root on
sd0`, `root: sd0c`, `sd0: SD 2.0, 40960 kbytes` and `root dev  = (5,3)`,
the login prompt after `fsck -p` on `/dev/sd0c`, and, after a keyboard
login as operator, `mount` naming `/dev/sd0c on /`; seven words sampled
across the flash root region must still read 0xa5a5a5a5, and UART0, the
USB-C port's serial line, must carry the tty0 login prompt the SD root's
`/etc/ttys` enables. A second emulator boots the same card with the b7
entry retyped 0x83 and must show `panic: root: no partition of type b7 on
sd0` and no login prompt. The root observations (root device, the mount
source of `/` and the flash samples) are judged by `root_verdict()`, whose
`self_test()` runs before Renode starts (`--self-test` runs it alone): it
must pass the good observations and reject a root device of another minor
or major, another mount source, an unread value and each altered or missing
flash sample. The kernel started without the stamp is
`check-renode-picocalc`'s boot. Renode's card model answers CMD58 without
CCS at every capacity and block size (an 8 GiB card, with and without
`blockSize: BlockLength.Block512`, reads `SD 2.0` under Renode
1.17.0+20260907gitf1dd1b4af), so a byte-addressed card past 4 GiB wraps
its command argument there and no high-capacity card runs in this tier;
the block addressing a 32 GB card takes is `sdspi_test`'s `sdhc` scenario
in `check-picocalc-host`, and `sdstrat_test` runs `sdrootattach()` itself
with and without the stamp, on the slot-3 layout, with two b7 entries,
none, no card and a bare Pico, and opens the selected root slot after a
change of the slot's type, start or length or of the card's capacity or type
between the selection and the open, which must be refused with `EIO`. A
replacement card with the same layout and capacity is not distinguishable
by those fields and is outside the check. It runs `sdswapattach()` over the same cards: a
bare Pico, swap already on the PSRAM, no card, an unreadable table, entries
of type b7 and b9 only, a b8 entry one block under and exactly at 396
blocks, a short entry before a usable one, two usable entries, a b8 entry
over either end of the b7 root, inside it and around it (each refused), one
ending where the root starts and one starting where it ends (each taken),
an overlapping b8 entry before a clean one (the clean one taken), two b8
entries on one extent (neither taken), and the
size `sdsize()` reports for a swap partition past 65,532 blocks and for
one that is not a multiple of four. It then issues the swapper's
byte-counted transfers: a 1,300-byte read and write, a 100-byte write, a
failed last sector and a count past the partition's last sector on the
swap device, and the same count refused on another partition; the chosen
partition must stay open across an open and close of it. Built with
`SDSWAP_ENABLED`, it then returns swap to `fl1` through `sdswap_fallback()`
after the card that held it was replaced while `main()`'s open of the swap
partition stood: swap must be on `fl1`, the card released and the
replacement must open and have its table read; with a block descriptor of
the old card still open, on the swap partition itself or on another, the
replacement must get `EIO` until that descriptor closes, since `main()`'s
open of the swap partition is the hold's own and leaves the descriptor bits clear (`sd_swapmain`). Twenty-three mutants cover these rules.

`check-renode-picocalc-dump` runs the script of `check-renode-picocalc`
(next paragraph) with `--dump`. It boots
the PICOCALC root image of the picocalc profile, which carries `savecore`,
and adds Renode's own SD card model (`SD.SDCard`, SPI mode, persistent
writes) on SPI0 with an 8 MiB image that `fsutil` makes: a UFS partition at
`sd0a`, a 1 MiB dump partition of type 0xb9 at `sd0b` and a 2 MiB swap
partition of type 0xb8 at `sd0c`. The kernel must print `swap: sd0c` and
`swap dev  = (5,3)`, so every later stage runs with swap on the card, and
after Renode exits the swap partition must hold nonzero 4 KiB units; the
run without a card (`check-renode-picocalc`) must print `swap dev  =
(0,8)`. The boot text of a card with three entries scrolls the banner off
the 32-row panel, so the boot checks read every frame's lines since the
run began. The model runs unpatched: patch 0008 hands it SPI0's frames, and its SPI state returns to idle
after each response, so the chip select the driver drives from a SIO pin is
not needed; card detect (GP22) lacks a model, so a replaced card is not
exercised. After the console stages, tools/renode/picocalc_dump.py types
through the keyboard model in pieces of eight keys (its 31-event FIFO drops
the keys of a longer line): as root it mounts `sd0a`, makes `/mnt/crash`
and runs `reboot -d`, and requires a fresh login prompt after the reset;
`savecore /mnt/crash` must print `savecore: /mnt/crash/dump.0: reboot` and a
second run `savecore: no dump on /dev/rsd0b`. Then the monitor stops the CPU
inside `idle()`, writes a message past `__kernel_ram_used_end`, sets r0 to
it and the PC to `panic`; the panel must show the panic line, `dump: sd0b,
1024 kbytes: succeeded` and `halted`, which is the `RB_HALT | RB_DUMP` path
of a real panic. The model writes the image through a buffered stream, so
the host reads the card only after Renode exits: `tools/check_crash_dump.py`,
a reader of the `machine/dump.h` format that stays independent of the kernel's and `savecore`'s code and whose self-test rejects eight damaged dumps and a card
without a 0xb9 entry, must find the panic's dump valid with its message, and
`dump.0`, extracted from `sd0a` with `fsutil --extract`, must hold a valid
dump whose message is `reboot`. The run takes about ten wall minutes; a
halted kernel spins in `cngetc()`, which Renode runs about 30 times slower
than an idle one, so the panic stage's budget is ten virtual seconds.

`check-renode-picocalc` runs tools/renode/check-picocalc.sh, which boots the
PICOCALC kernel (`sys/arch/rp2040/compile/PICOCALC/unix.bin`) and the root
image from the same Renode and the same boot ROM as the UART0 tier, with two
models added: an ST7365P panel registered under SPI1 and the keyboard
controller registered at I2C1 address 0x1f (tools/renode/picocalc/,
tools/renode/picocalc.repl). It stands outside `check` for the reason the
UART0 tier does, runs in the same CI job after it, and reports a missing
emulator, model tree, kernel or image by name before it starts. The root
image is the selected board's `${FLASHBIN}`, so `BOARD=PICOCALC` pairs the
PICOCALC kernel with the PICOCALC profile's root (`flash-PICOCALC.bin`) while
the default board keeps `flash.bin`. It runs without Robot Framework and leaves every network port closed: tools/renode/check-picocalc.py drives Renode through the console
monitor on stdin, advances virtual time in half-second slices (tenth-second slices while it waits for the banner), dumps the
panel model's frame after each slice, decodes the frame back into the
console's 53x32 text with the kernel's own font table
(tools/renode/picocalc_fb.py, which parses `dev/lcdfont.c`), and waits for the
lines each stage expects. The banner stage also requires the `psram0:`
outcome line of `psramprobe()` to leave swap on fl1, refuses an attach
line and then requires `swap dev  = (0,8)`, fl1's device number: the machine models no part on the PSRAM pins, so this is the path a
PicoCalc whose PSRAM does not answer takes. The match runs on the panel
text with its 53-cell wrapping and every space removed, and `--self-test`
accepts the wrapped identity refusal and a stall refusal and rejects an
attach line, a missing line and the same words from another driver. Virtual time is the budget; a wall-clock limit
bounds a hung emulator.

Before the kernel runs, the same script clocks the ST7365P read commands
through the model: RDDID, RDDST, RDDPM, RDDMADCTL, RDDCOLMOD, RDDIM, RDDSM,
RDDSDR and RDID1 to RDID3, at power-on, after the bytes of `init_seq`, SLPOUT,
VSCRDEF, VSCSAD and DISPON that `st7365p.c` sends, and after SWRESET. The
expected values are the datasheet's default tables and field layouts
(ST7365P_SPEC_V1.0 pages 147 to 162 and 215 to 217; the dummy clock cycle of
RDDID and RDDST is page 95), written out in the script, and the read commands
must not count as unmodeled. The model's reply to a read before this stage
was zero, so the stage fails against it; `--readback` runs this stage alone
without a boot, and `--self-test` rejects a model that answers zeros, one
without the dummy cycle, three wrong register states and a self-diagnostic result with a reserved bit set, and accepts a result with D7 and D6 set after SLPOUT and rejects it after a reset. The stage tests the
model, not the kernel: the main-line driver never reads a panel register. Command
Table 2 reads (SPI Read Control, RDID4) remain unmodeled and answer zero; the
bits of RDDST and RDDIM that report vertical scroll mode stay zero because the
datasheet does not say when they set. The check masks D7 and D6 of RDDSDR after
SLPOUT, because the datasheet gives a passed diagnostic no polarity for them.

When the root image carries them (the `picocalc` profile does; any other
image prints a skip line), the same run then types `picofetch` and
`picotop -c 2 -d 1` through the keyboard model. It requires the report's
lines read from this kernel's sysctl nodes on the decoded panel, the
`Tables` and `Kstack` rows filled from the `kern.capacity` record PICOCALC
serves, no `read failed`, the mirror-ball logo compared square by square with the panel's
pixels and at least six colors in it, picotop's rows and its own running
in-core process row. `--self-test` calibrates the logo comparison on a
drawn logo, one shifted by a square and a one-color one. Renode does not
model the XIP cache counters, the battery or the bus counters, so those
values are the models' constants; the stage establishes that the programs
run on the PICOCALC kernel and draw through the glyph bank on the modeled
panel, not what a board reads.

The backlight stage follows. It reads the keyboard model's screen level after
the boot and requires 160, the level `/etc/rc` writes when
`/etc/backlight` is absent; an image whose `/etc/rc` lacks that `sysctl` line
fails here with the firmware's 32. When the root image carries
`/usr/bin/backlight` (both PicoCalc profiles and `matezinho` do; any other image prints a
skip line), the stage types `backlight 88` as `operator` and requires the
line `lcd 80` and the model's level 80: the program reaches the root-only
node through its setuid mode and prints the level the model kept, which the
model conditions as the firmware's `backlight.ino` does. One run outside
the gate booted an image whose `/etc/backlight` holds 96, and the stage
failed with 96 against its 160, so the saved level reaches the node through
the target shell's `read`; the gate boots only an image that lacks
`/etc/backlight`, and the panel's brightness stays unexercised.

What a pass establishes, for this Renode build, these third-party models and
this kernel: the PICOCALC console path runs from `st7365p_init()` through
the first full-screen clear, the boot banner, fsck and the daemons to the
`login:` prompt, with every panel byte accounted for (the init sequence
arrives in the order `st7365p.c` sends it, MADCTL 0x48, COLMOD 0x55 and
VSCRDEF 0/320/160 land, DISPON arrives, no command is unmodeled, no pixel
lands outside the CASET/RASET window, no byte arrives with chip select
high); the panel pixels are the cells `lcdterm.c` draws, decoded exactly
against the font table; `picokbd.c` reads the firmware version at 0x1f over
the DW_apb_i2c register interface and prints `firmware 1.6`; keys queued in
the controller model's FIFO travel through register 0x09, the keymap and the
tty, so `operator` logs in and `uname -sr` typed with a Backspace in it
answers `GizmoBSD 0.1.0-alpha` on the panel. A warning-class check holds the log to
tools/renode/warning-classes.txt plus picocalc-warning-classes.txt, and a
decoder self-test calibrates the frame reader on a good frame, a
reverse-video row and a corrupted cell before its verdict counts. After the
login stage the gate holds the emulation still, writes twelve frames to
SPI1's SSPDR back to back and reads SSPSR: BSY is set with the FIFO empty
after one frame (the frame is in the shift register), TNF is clear and TFE
clear with eight frames queued behind the one shifting, and the panel counts
nine bytes, because the controller discards the frames written to a full
FIFO. A controller whose TNF stays set delivers all twelve, and the
self-test rejects that observation.

What it does not establish: anything about the physical panel or the
keyboard controller. The panel model keeps the graphics RAM as written and
records MADCTL MX and BGR and the INVON polarity without applying them, so
orientation, color order and polarity of a real panel remain board
observations; the SPI clock is a frame duration at the programmed bit rate that sets the
PL022's busy flag and transmit-FIFO level, not an edge; the keyboard controller model lacks the 16 ms scan period, hold-repeat events and the FIFO overflow interrupt, and it answers a read at once, so the
2 ms write-to-read gap `picokbd.c` uses is not a test of the real STM32
firmware; the AXP2101, backlight and PSRAM are not modeled; the USB device
controller is a set of unimplemented registers, so `uartusb` probes and
nothing attaches. The SPI path is only exercised through the one patched
PL022 frame path; a pin-level SPI consumer such as PIO is untouched by it.
Renode results stay a separate class from the board's: PICOCALC.md keeps its
board rows `not run`.

The tier depends on four corrections to the pinned models, carried as
patches 0005 through 0008 under tools/renode/patches and described in
docs/research/picocalc-emulation.md: the GPIO function table from GP9 up, the
PL022 receive-FIFO status polarity, the PL022 burst start and stop, and frame
delivery to a registered SPI device. check-picocalc.sh refuses a model build
that predates 0008.

### Expanded PicoCalc SD kernel

`check-picocalc-sd-layout` compares the two linker maps, compiles C17
assertions against both flash drivers and rejects a standard driver paired
with the expanded map. `picocalc-sd-kernel` checks the linked ELF against its
own region and stamps its UF2 for the PicoCalc. The full configuration's
options and devices are checked by `check-config-generated-sync`.

`check-renode-picocalc-sd-system` builds the expanded kernel and card
filesystem. Before Renode starts, `tests/picocalc/sdroot_staging.py` checks the
host steps that make a card root: `mksdroot.sh` refuses a staged `etc`,
`fstab` or `ttys` that is a symbolic link and keeps the last accepted
image, `mksdmanifest.py` keeps hard-link identity, and `stage-sdroot.sh`
lays an overlay over a copy of the install tree and refuses one that would
replace a file, holds a symbolic link, or puts a file where the root has a
directory. The nodiag case logs in on UART0 of the PICOCALC_SD kernel and requires
both diag nodes to answer "value is not available", so the card's `sysctl(8)`
meets a kernel without `DIAG_STATS`. The diag case logs in on UART0 of the PICOCALC_SD_DIAG kernel,
reads `machdep.diag_stats` and `machdep.diag_msgbuf`, and judges them with
`diag_verdict()`: the metric names equal the table in `sys/sys/diag_stats.h`
in order, the version is 1, no fault is recorded, the PSRAM probe ran, the SD
driver read sectors without a timeout or IO error, UART0 and the tty
layer counted no overrun, break, parity, framing, flush or drop, no row
beyond the table appears, and the ring holds 1000 to 1023 bytes of printable
text with the boot's `root dev` line before its `root size` line. The driver's
self-test accepts a conforming transcript and rejects twenty-three altered ones,
each for its own reason, before Renode starts. The ring read is the model's
boot output; the gate does not bear on a board's PSRAM, whose probe the model
fails by lacking the device. Its six boots (the cases sdroot, tmp, nob7 and nodiag on PICOCALC_SD and
the sdroot and diag cases on PICOCALC_SD_DIAG) run concurrently, one emulator process
and one output directory each, and their lines print as they arrive, each
PICOCALC_SD line behind its case name in brackets, so a wrapper that bounds the time between
output lines sees every boot's progress; on a six-core host under load the target measured 11 minutes against
21.5 minutes for the same boots one after another
(`CHECK_PICOCALC_SERIAL=1` restores the serial order within one kernel), and 6 minutes 26 seconds, its kernel and
card builds included, with the PL022 model of patch 0010, which settles the frames on the wire at register accesses. A host fixture builds and checks a 1 MiB SD root and verifies
that symbolic links at each staging rewrite boundary leave the last accepted
image intact. Its unstamped UF2 boots with the foreign flash interval
starting at 0x10028000, mounts the card, executes the SD installation's
`cal 2 2000`, checks getconf output, diagnostics and the eight-link traversal
boundary through the SD regression script. The script also queries a directory
by pathname and descriptor, creates a 63-byte name, and checks that a 64-byte
name fails with ENAMETOOLONG. The configured fixture also carries a type-b8 SD swap partition. Its
unprivileged `uidquota` run counts the account before fork, holds children
live, distinguishes the real-UID refusal from table and swap exhaustion,
reaps them and forks again. On the temporary partition the installed basename and dirname handle trailing
slashes, fold splits at two bytes and at a blank, and rev reverses the
input record. The shell redirects comm and
head to regular files. The installed wc counts five bytes for a common line
without leading tabs and two bytes for the prefix of a longer record.
The gate runs the installed
`cut` on a file there with valid and invalid range operands, and exercises
the missing-root panic. The diagnostic SD kernel boots the same root image in a fresh emulator and runs the root-mount, calendar and login checks. The banner and the root lines are waited for on frames a tenth of a virtual second apart, with every frame counted: the panel is blank until 0.5 virtual seconds on the diagnostic kernel, shows the banner for 0.2 to 0.3 seconds and then scrolls it off under the exec chatter, so a frame every half second samples that window once at most. A failed wait writes `frames.txt` beside its frame dump with the first 60 frames and the last 8 as text. `--self-test` runs both waits against a banner window that starts at each of 41 phases from 0 to 2 seconds: the wait on the current frame at half-second steps must miss the window that starts at 0.55 seconds and the counted wait must find every window, and a mutant that goes back to the current-frame wait fails the self-test. The nightly Linux firmware job owns this emulator gate.

The host check `check-fsutil-clock` also exercises the built extractor with
a regular file containing a sparse extent, a symbolic link, a preexisting
directory and an existing regular file with a hard-link peer. Extraction
into the current directory keeps the historical fresh-file mode and umask.
A name collision stops extraction with a nonzero status. Completed entries
remain available. Extraction requires a destination controlled by the caller
throughout the operation.

## Board tier

`tests/rp2040/image_identity/board_image_identity.py` answers which kernel a
board runs. With `GIZMOBSD_BOARD_IMAGE_IDENTITY=run` it reads
`machdep.image_length`, `machdep.image_crc` and `machdep.image_crc_stored`
over the USB console and compares them with the values computed from a host
`unix.bin`; it flashes nothing. The claim is that the kernel bytes in the
board's flash are the bytes of that file, the board descriptor, the second
stage and the PicoCalc UF2 loader's stamp span aside. The root file system lacks such a word; `/etc/release` names its build.


`check-board-build` builds the on-device regression programs to a.out
through tests/rp2040/Makefile: fptest (Boot ROM float, bit-exact),
divtest (the SIO-divider integer helpers: an edge corpus against a restoring
division, a loop that divides across 10 ms SIGALRM deliveries whose handler
divides, and the same divider sequence with 0 to 6 padding branches, which
reports the smallest error-free wait next to the shipped four branches; board
execution needs the owner's explicit opt-in, and the wait result is the only
evidence for the eight-cycle margin), sigtest (signal frames), streamtest (NSTATIC), stdiocap (syscall-sampled
process-stack extent), tartest (the -Z filter
across a pipe), romprobe (ROM table dump), lcdgfxtest (the PicoCalc pixel
device: each shape timed beside its bus-time prediction under both color
formats, and with the argument `crash` a kill while the device is open to see
the console text return; a board run needs the owner's opt-in), tiledemo (the
PicoCalc tile atlas and raw key events: a repaint of the 40 by 40 grid, a
sideways pan and a one-row vertical scroll through `games/gametile.h`, each
timed beside its bus-time prediction; a board run needs the owner's opt-in),
textcrc (packed executable
text restoration), stackchain (kernel stack chains; its `exec` and
`execplain` stages end a traced child with PT_KILL while execve closes a
close-on-exec terminal whose output is stopped, the case in which a close
made under the executable's inode lock left the swapper asleep on that lock:
the stage must print `stage_ok=1` and the shell must answer afterwards, on a
board whose console is not /dev/tty0), swapmaptest (the swap map read through sysctl(3), each
free run held inside the device between SWAP_IMAGE_ALIGN and vm.nswap),
evactest (SwapRAM evacuation). None of these is in the root manifest:
stage one with a `file /usr/bin/<name>` line in distrib/rp2040/mi.rp2040
for a test image and revert the line before committing. Three drivers
flash a board and check it over the USB console: board_aout_admission.py
(a truncated, an oversized and an even-entry image refused with distinct
errors), board_exec_hsaout.py (textcrc raw and packed across a swap) and
board_stack_align.py. board_aout_admission.py and board_stack_align.py open a port or call picotool or gizmobsd-flash only when `GIZMOBSD_BOARD_AOUT_ADMISSION` or
`GIZMOBSD_BOARD_STACK_ALIGN` respectively is exactly `run`; unset, empty and
every other value exit 0 with a closed message. The former `DISCOBSD_BOARD_*` spelling does not arm: a driver that finds it set and the new name unset exits 2 and names the new variable (`tests/rp2040/board_opt_in.py`, checked by `check-clock-catchup`). A fourth,
tests/rp2040/dcbc_smoke/board_dcbc_smoke.py,
runs dc and bc on a picocalc image (arithmetic, a register under `-x`, the
digit count of 808!, the remainder at a fractional scale in dc and bc, bc
functions, arrays, an array as the only call argument and `bc -l`, the timing of
`2 1000 ^ p`); it opens a port or calls picotool or gizmobsd-flash only when
`GIZMOBSD_BOARD_DCBC` is exactly `run`, and no result of it is recorded.
tests/rp2040/clock_catchup/board_clock_catchup.py measures the host-minus-board
clock offset from a stamped `date` loop before and after a dd-and-sync loop on
the flash root and after an idle wait of the same length; it opens a port only when `GIZMOBSD_BOARD_CLOCK_CATCHUP` is exactly `run`, and no result of it is
recorded here.
tests/rp2040/core1/board_core1.py checks core 1 as the kernel's observer
against the symbol addresses of the kernel ELF it is given: running with no
restart ten seconds after boot; a 300 ms masked spin counted as one stall
whose probed PC lies in `core1_stall` and LR in `core1_sysctl`; flash writes and swapping leaving the stall count unchanged; a parked core 1 counting nothing and a
relaunched one counting again; a reboot clearing the record; and a 6 s spin
after which the board resets itself and reports watchdog reason 2, site 3
and the same PC and LR. It opens a port or calls picotool or gizmobsd-flash only when `GIZMOBSD_BOARD_CORE1` is exactly `run`.
`sys/arch/rp2040/doc/CORE1.md` records its one run.
tests/rp2040/hwcount/board_hwcount.py checks the machdep event counters of
`machine/cpu.h`: `xip_acc` advancing across a read of a root file with
`xip_hit` at or below it, a write clearing a counter, every `bus_perfsel`
taking events 19 and 31 and refusing 20, and a `bus_perfctr` on all SRAM0
accesses counting, holding once its select is set to 31 (`NO_EVENT`), and reading zero
after a write. It then writes `machdep.xip_cache` 0 and requires the cache
to read disabled, to stay disabled across a flash write, to count no hit
over a `cat` of `/bin/sh` and to take longer over it than with the cache
on, and writes 1 again; the board answers slowly in between. It opens a port or calls a flashing tool only when `GIZMOBSD_BOARD_HWCOUNT` is exactly
`run`. `docs/research/hardware-review-reconciliation.md` records its runs. No
emulator models `XIP_CTRL` counters or `BUSCTRL`, so the nodes have board
evidence only.
A fifth, tests/rp2040/sd_detach/board_sd_detach.py, mounts the PicoCalc's
`sd0a` read-write, writes a file, asks the operator to pull the card, requires
`umount` to succeed, asks for the card back, requires a mount, a listing and an
unmount, and checks that a descriptor opened before a mount keeps reading after
the unmount; it opens a port only when `GIZMOBSD_BOARD_SD_DETACH` is exactly `run`,
and no result of it is recorded.
A sixth, tests/rp2040/user_window/board_user_window.py, flashes the named
PICO kernel and root, runs `mputest` (a fault on the first kernel RAM word above
the window and a read of its top word with the MPU on), stages windowtest (a
170-KiB bss image only a window above 144 KiB admits) and
tests/rp2040/fork_refusal/forktest (a 100-KiB xorshift bss) with `talloc`,
holds the largest grantable flash swap extent on `/dev/temp0` to `temp2`,
requires fork to refuse with ENOMEM and the shell to keep answering, releases
the extents, and requires a successful fork whose child sees the parent's
bytes. It opens a port only when `GIZMOBSD_BOARD_USER_WINDOW` is exactly `run`.
An eighth, tests/rp2040/capacity_cases/board_capacity_cases.py, runs the
board cases `swapram-evacuation`, `signal-frame-recovery` and
`buffer-cache-board-pressure` of `tests/rp2040/capacity-corpus.json`. It
stages `evactest` and `sigtest`, runs the evacuation twice and requires an
image in the compressed pool before each request, the result "done" and four
children with no bad data byte, stack byte or signal disposition, the pattern
each child keeps in the u area. It requires `SIGTEST OK` with no failed check,
then runs `tar` of /etc, `find` and `du` over /usr and /etc one after the
other and all at once, requires equal `cksum` values after a `sync` and an
unchanged failure count on every `kern.capacity` row, reboots, and requires
the boot's `fsck -p` summary with no repair line, the starting `df` values
and an answering shell. It opens a port only when
`GIZMOBSD_BOARD_CAPACITY_CASES` is exactly `run`.
A seventh, tests/rp2040/capacity_exhaustion/board_capacity_exhaustion.py,
stages `filetab` and `proctab` with the routines of board_user_window.py and
runs the board cases `system-file-table-exhaustion` and
`process-table-exhaustion` of `tests/rp2040/capacity-corpus.json`. `filetab`
dups one descriptor to the per-process limit and requires EMFILE with no file
failure, fills the system file table with holder processes that each open six
files, requires the next `open` to fail with ENFILE while the parent holds far
fewer than `NOFILE` descriptors, closes every holder and requires a later
`open` to succeed. `proctab` runs as root, forks children that park in
`sigsuspend(2)` until the table is full, requires EAGAIN (a fork refused with
ENOMEM means swap ran out first and ends the run as inconclusive with exit
status 3), releases and reaps every child and requires one more fork to
succeed. Both programs read `kern.maxproc`, `kern.maxfiles` and
`kern.capacity` instead of a compiled limit, require the failure counter of
the resource to rise by the number of refusals and every other counter to hold,
require occupancy to return to its starting value, and print one PASS or FAIL
line per check and a `PROCTABTEST` or `FILETABTEST` verdict line. The driver
also requires the process occupancy after both programs to equal its starting
value. It opens a port only when `GIZMOBSD_BOARD_CAPACITY_EXHAUSTION` is exactly
`run`, and no result of it is recorded. No host gate or Renode driver runs
these programs; `check-board-build` establishes compilation and a.out
conversion only.
`sys/arch/rp2040/doc/BOARD-CONSOLE.md` records the console limits every
driver here must respect: the 126-byte line editor cap, the per-byte prompt
redraw, chunked and verified staging, sentinel parsing and compressible test
data.

`tests/rp2040/stdio_capacity/stdiocap` runs one operation per exec. Its
`trap` and `leaf` controls distinguish sampled extent from touched peak;
`fprintf`, `vfprintf`, and `fputs` accept lengths from 0 through 2049.
`docs/research/board-capacity-acceptance.md` defines calibration, image
identity, workload and remaining measurement boundaries. A successful
board-build establishes compilation and a.out conversion; execution and
calibration remain board gates.

The board tier is the only one that reaches silicon. Renode with the
third-party RP2040 models `tools/renode/fetch-renode-rp2040.sh` clones is
the only emulator that boots this kernel at all -- QEMU lacks an rp2040 machine and rp2040js leaves flash writes unmodeled -- and it now boots all the way
to a shell. Two corrections took it there. `uartprobe()` counted its units
from one, as the STM32 ports do, so `device uart0` resolved to index -1 and
the console tty never attached; `cnputc()` writes the data register
directly, so the kernel's own output looked correct throughout while no
process could open /dev/console. And `RP2040XIPSSI` stored its BUSY flag
across a transfer that two CPU threads could interrupt, so a stall left it
set and the boot ROM's `wait_ssi_ready` spun forever;
tools/renode/patches/0002-xip-ssi-derive-busy-from-transfer-state.patch
derives the flag instead and serializes the transfer. Free-running boots
went from 0 of 6 reaching getty to 6 of 6. The fetch script applies the
whole series under tools/renode/patches in order: the FIFO lock, the
derived flag, a wait that the SSI model had logged as an error, and the
W25QXX corrections that tools/flash-semantics measured against the part.
Each patch is `git format-patch` output, so it carries its own message and
`git am` applies it upstream unchanged.

`check-renode` gates the console from the first banner line to a logged-in
shell that answers `uname -sr`. Reaching the device-probe lines exercises
boot2, XIP entry, clock bring-up, the real boot ROM's function table, the
Dhara root and the device probe, and the sizes are asserted rather than
only the line names, so a flash layout change that nothing else notices
fails here. Reaching the shell adds exec of a compressed a.out through the
swap writer, the tty layer, fork and wait, and the filesystem under write
traffic. It remains an emulator result: the models are third-party, three
warning classes mark registers whose answers differ from the chip's, and a
board run is still what settles a claim about silicon.
sys/arch/rp2040/doc/research/emulation.md carries the measurements, the
diffs, the replayable commands and the model defects that remain.

Suites that run only on the board, because their program lacks a host build or their reference output holds board addresses: usr.bin/cpp
`test`, usr.bin/picoc `test`, usr.bin/scm `tests` (closure names carry
heap addresses), usr.bin/retroforth/test, usr.bin/zmodem/ptest.sh, and
distrib/rp2040/tests (accept-div-printf.c under the board's smlrc,
accept-stdio-exec.c under the cross compiler; board-libc.md in
research/ names them).

### Clock, compact credentials and synchronous writes

`bmake MACHINE=rp2040 check-storage-correctness` links `kern_time.c`,
`sys_inode.c`, `ufs_subr.c`, `ufs_syscalls2.c`, `kern_synch.c`, `vm_sched.c`,
`kern_clock.c`, `kern_fork.c`, the credential
sources and the resource accounting sources (`kern_resource.c`, `kern_proc.c`) against
deterministic host I/O stubs. It checks the slew/step boundary, backward-step normalization,
step overflow refusal, both fields of each interval timer, invalid timeval
fields, whole-second and fractional CPU-timer overflow, interval overflow and
an old-timer copyout failure that leaves the active timer unchanged. The
time/I/O/synchronization/storage fixture executes 152 assertions. The suite
also executes 333 credential assertions over process-group input bounds,
identity queries, wide supplementary GIDs, permanent and effective UID/GID
transitions, current-process group reporting after a group change, and the
production `suser()` predicate. Every refused transition snapshots and
preserves the effective, real, and saved UIDs, the mirrored process UID, the
real and saved GIDs, and all `NGROUPS` entries. `setgroups()` rejects a
sentinel or injected copy fault after a partial private-buffer write before
publishing any group, and clears the old tail after a successful shorter
vector. The credential objects compile with strict-prototype and
old-style-definition diagnostics under Werror. The same fixture runs under
native address and undefined-behavior sanitizers, including alignment checks,
when the compiler probe admits the runtime. The execution inventory records an
explicit skipped state otherwise.

The open fixture (`tests/kernel/openat_test.c`) links `vfs_vnops.c`,
`ufs_syscalls.c` and `ufs_namei.c` with `-m32` and executes 734 checks over
`open()`, the directory-relative forms and `mkdirat_beneath()`; a host
compiler without a 32-bit sanitizer runtime prints a skip for it. The checks
include `O_CLOEXEC` marking the descriptor while `f_flag` omits it, its
admission beside `O_IDENTITY`, and a refused `/dev/fd` duplication that reports
`dupfdopen()`'s error and releases the slot. Five mutants are rejected: an open
that drops the close-on-exec flag, one that sets it on every open, one that
keeps it in `f_flag`, an `O_IDENTITY` mask that refuses it, and a failed
duplication reported as success. The descriptor fixture
(`tests/kernel/file_owner_test.c`) links `kern_descrip.c` and `sys_generic.c`
and executes 87 file-control checks. Two mutants are rejected:
`F_DUPFD_CLOEXEC` leaving the copy without the flag, and `F_DUPFD_CLOEXEC`
setting it on the source descriptor.

The resource fixture (`tests/kernel/resource_test.c`) executes `ruadd()` over
ten distinct counters, each given its own pair of operands, and `rucvt()` over a
result pre-filled with 0xa5 bytes. Two calibrating mutants must fail it: `ruadd()`
dropping the `ru_msgsnd` term, and `rucvt()` leaving its result uncleared.
`ruadd()` adds each counter by name rather than walking from `k_ru_first` to
`k_ru_last`, because pointer arithmetic across distinct struct members leaves
C object bounds.

The wall clock, `time.tv_sec`, counts seconds since 1970 modulo 2^32 and is
read unsigned (`utime32_t`, `sys/types.h`), so it carries out of bit 31 in
January 2038 and is valid to 2106. The interval-timer fixture is built a
second time with `-m32`, where `long` has the target's width, and with the
signed-overflow sanitizer: `hardclock()` carries the count from 0x7fffffff
to 0x80000000, `hzto()` measures a deadline across the carry and past it,
`wall_reached()` (the `select` deadline test) orders a clock and a deadline
on either side and after a clock step of more than 2^31 seconds, where
`hzto()` waits the longest sleep for a deadline far ahead and returns zero
for one far behind, `wall_every()` (the five-second `vmmeter()` period) keeps its
phase, `timevaladd()` carries a microsecond overflow into bit 31,
`settimeofday()` moves the boot time by the same distance, and `adjtime()`
steps the clock anywhere inside 0..4294967295 and refuses a step that leaves
it. Nine mutants are rejected: seven restore signed arithmetic at one site
each, one lets the distance wrap past a long, and one lets `hzto()`
multiply a deadline far behind the clock. A host compiler without a
32-bit sanitizer runtime prints a skip for these ten cases; the native
build never reaches the carry, so the carry stays outside its claim.

The same fixture links the production `sys/kern/sys_generic.c` and runs
`select()` with no descriptors against a `tsleep()` that advances the wall
clock by the ticks it is asked to wait: a timeout from 1 s to 0x7fffffff s
waits its whole length, with one sleep per saturated tick count, so the wait of
100,000,000 s that the old bound refused and the wait past 2,147,483.647 s that
ended early both complete; a tv_sec of 2^31 and above, which the kernel layout
holds for a negative value, and an out-of-range microsecond count are refused
with no sleep; a signal ends the wait whenever it arrives; and, at ILP32, a
deadline that would wrap below the clock ends at the last second, 0xffffffff,
after one sleep. `setitimer()` takes every value and interval up to 0x7fffffff
and clamps what a timer cannot hold (LONG_MAX / 2 seconds for ITIMER_REAL,
LONG_MAX / hz for VIRTUAL and PROF) instead of failing, and the clamped REAL
deadline signals on time. The same cases fail on commit 11f26188 (21 checks
natively, 23 at ILP32). Four more mutants are rejected: the old
100,000,000 s bound, a refusal in place of the clamp, a `select()` that ends at
its first timeout, and a deadline allowed to wrap past the last count.

Clean parent `4514cd81be7d82e03d5d97977398e3aa3b6d7921` and credential
implementation `34df4b4156deee5924aa0c221867c6bd933fa4ba` captures use the complete
manifest workflow under bmake 20260912, arm-none-eabi-gcc 16.2.0, GNU ld
2.47.20260726, and Python 3.14.8. The schema-2 comparison reports zero delta
for both kernel flash/SRAM vectors, all shipped a.out and packed-root vectors,
native artifacts, and every archive/member selection.  Exact recorded PICO and
PICO_UART compiler commands replayed with `-fstack-usage` retain all measured
frames; the 32-byte `suser()` text symbol moves from `ufs_fio.o` to
`kern_prot2.o`.  The delta and stack/object receipts have SHA-256 values
`c9922e8f2a37fc99ecfca6d809d3d2b7309ad6d45e8df05705d099894e9a8a13` and
`307934121eaf66638bf63297540578af80e64c460f56154f0b8c9ecb8f4101bf`.
These static observations leave runtime stack and heap high-water marks open.

Clean parent `a740bc40594eb8447733b028a49f7aeecb39a5a1` and file-owner
implementation `290fd39474e6dd325c83f3eebf8fbd6aa40f90e5` captures use the same
manifest workflow and toolchain. The schema-2 comparison reports +96 flash
bytes in each kernel and zero delta for every static SRAM region, shipped
a.out, packed-root vector, native artifact and archive/member selection.
Exact recorded PICO and PICO_UART commands replayed with `-fstack-usage`
attribute 48 text bytes each to `kern_descrip.o` and `sys_generic.o`, with
eight additional static frame bytes in `fgetown()` and `ioctl()`. The resource
comparison and object/frame comparison have SHA-256 values
`c6ad2d0ebf116c29cd17d40ff41a66ec9f7be35c7d12026a76b691fad7f333f2`
and `d25999766bf8afaa576813584adbef8854837702fa77ad09b8a1edf009eea003`.
The bounded exception accepts those static costs for the calibrated owner
boundary. Runtime stack and heap high-water marks remain open.

The suite checks explicit IO_SYNC on async mounts,
data/flush/inode-update failures, counter saturation, and `vmmeter()` folding
and clearing all ten distinct counter values above 65,535 on ordinary and
fifth-second ticks. The fifth-second cases also check the swap rate
replacement and all three load averages after one sample of one runnable
process (20, 4 and 1 at scale 256, the rounded 256 (1 - exp(-1/T))).
`check-loadav-precision` (in `check-kernel`) builds the production
`loadav()` with NPROC of 16 and 25 and requires a held load of 1, 4 and
NPROC to read exactly 256 n, an emptied table to read 0, and the averages to
pass 256 (1 - 1/e) after 12, 60 and 180 samples, one either way; the 2.11BSD
function the port carried before, which stops a load of 1 at 244, 205 and
129, must fail it. The synchronization fixture
executes 99 assertions at native width and at ILP32 when its signed-overflow
sanitizer runtime is available. It checks `tsleep()` accepting
an `INT_MAX` timeout while refusing `INT_MAX + 1` and `UINT_MAX` before the
process is queued. It puts a running process on every sleep queue and requires
`wakeup()` to panic with K18 before a panic and, once `panicstr` is set, to
return with the queues and the process as it found them; a mutant that walks
the queue after a panic must fail it. It runs `sync()` over a mount whose superblock is clean
(`fs_fmod == 0`): with dirty data, dirty inode metadata, both and neither it
writes exactly the eligible state and no superblock. It still writes a
modified superblock, leaves a locked inode and a mount with a locked
superblock list dirty for the next call, keeps a failed inode update
dirty while flushing buffers (the release models `irele()` with the
production `ITIMES()`, which folds the retained flags into `IMOD`), retries
it on the next call, retains a latched `m_write_error`, leaves a clean read-only mount unwritten and restores `MNT_ASYNC`. Buffers
`bflush()` finds busy lie outside the stubbed buffer cache. A production bmap
fixture injects initialization failures in direct blocks, top-level indirect
blocks, nested indirect blocks and indirect data blocks. It checks that failed
allocations are reclaimed before pointer publication, busy parents are released,
original errors survive cleanup and earlier valid ancestors remain intact.
It also sets the data area to `[fs_isize, fs_fsize)` and checks that a
pointer into the superblock, the i-list or past the volume returns `EIO`
without allocating or changing the i-list block, while both ends of the data
area and a hole keep working; the `block-pointer-unchecked` mutant must fail
there first.
The fixture uses NSHIFT for depth boundaries and only index zero; its native
daddr_t width is not evidence about the target's on-disk encoding.
A separate interval-timer fixture (`tests/kernel/itimer_test.c`) drives the
production `hardclock()` tick by tick over four `struct proc` entries in
`allproc` and records every `psignal()` with its tick, 2,455 assertions in all.
`ITIMER_REAL` counts ticks on the monotonic clock in `itimer_clock`,
which `settimeofday()` and `adjtime()` leave alone. A one-shot at 1, 10, 500,
999, 1,000 and 2,500 ms, started from five phases of the second, signals once,
exactly the wait plus one tick after the call (the deadline is the wait past
the clock and fires on the first tick strictly after it, so the real wait is
never shorter than asked), with one softclock entry and one expiry scan in the
whole interval. A 10 ms periodic timer delivers 99 signals in the
first 1,000 ticks and the hundredth on tick 1,001, exactly ten ticks apart; a
1 ms first period delivers 100 inside 1,000 ticks. The fixture covers
`getitimer()` readback falling 1 ms per tick from the exact value set,
re-arming earlier and later, cancelling the earliest timer, two processes
expiring on one tick, a neighbor whose deadline is the scan tick staying
unsignalled for one more tick, a
`newproc()` child starting with all four timer fields clear, a 5,000-tick
`monoclock_advance()` (the due timer fires on the next tick and a periodic
timer delivers its missed periods one per tick, then returns to its phase),
the 1e8 s limit round trip, and
`ITIMER_VIRTUAL` and `ITIMER_PROF` storing `sec * hz + ceil(usec / usechz)`.
The fixture runs at `hz` 1,000; the 100 Hz fixture above checks the stored
representation at that rate. The host `setjmp()` stand-in follows the parent
path of `newproc()` only; the child resume path, the swapout copy and a masked
clock interrupt are outside it, and the call of `monoclock_advance()` from
`clock_catchup()` is covered by the wiring check of `check-clock-catchup`.
Forty-eight source mutations, seventeen of them interval-timer ones (a
non-strict comparison in either due test, an extra tick, rounding to a second,
skipping the earliest-deadline lowering, re-arming a periodic timer from the
clock, a `hardclock()` that never wakes the expiry scan, an expiry scan that
forgets later timers, missing carries in the monotonic clock and each of the
four fork-cleared fields), among them bypassing interval-timer validation,
continuing after an old-timer copyout failure, replacing the saved new-timer
pointer after a successful old-timer copyout and making `getpgrp()` return
the caller's process ID, bypassing each privileged credential transition,
retaining replaced saved IDs, leaving the mirrored process UID stale,
publishing groups before validation, retaining the old group tail, restoring
`sync()`'s clean-superblock skip, visiting a mount with
one superblock list locked, an `ITIMES()` that
drops a failed update's dirty state in a private copy of `sys/inode.h`, and narrowing
`struct vmrate` in a private copy of `sys/vmmeter.h`, and skipping one VM
counter update must return assertion failure. Compilation failures and crashes do not count as
calibration. The host has wider pointers and off_t than ARM ILP32; the gate
excuses the inherited rwip sign comparison and the pointer/integer casts in
unrelated mount helpers discarded by the linker. Only the known-bad clock
mutant waives Clang's tautological-overlap diagnostic so the runtime oracle
can reject the historical wrong-sign bound; baseline compilation keeps that
diagnostic enabled. It establishes
control flow, not flash persistence or a hardware timing bound. Firmware CI
runs it through check-host on Linux.

The generated RP2040 Makefiles route `kern_time.c` through
`${COMPILE_SIZE_C}`, which retains the exact Cortex-M0+ GNU17 warning and ABI
flags while selecting `-Os`. `check-config-generated-sync` requires that rule
in both generated kernels and rejects drift from the configuration inputs.
Clean parent and candidate distributions measured `kern_time.o` at 1,264 and
1,180 text bytes. Each linked kernel lost 80 text bytes while retaining its
data and BSS sizes. The compile-rule gate establishes generated-build routing;
the clean link measurements establish the observed size offset.

The kernel template compiles every RP2040 kernel object with `COPTS?= -Os`
and `-fno-strict-aliasing`, and compiles `psram_xfer.c` at `-O` through
`${COMPILE_CYCLE_C}`. `-Os` enables `-fstrict-aliasing`, which the kernel's
`u.u_arg` and `b_addr` casts do not satisfy (`-Wstrict-aliasing=2` reports 183
sites under GCC 13.2), so the kernel opts out. The PSRAM frame loop in
`psram_frame()` drains the four-word PIO receive FIFO by polling, and its
per-word cycle count is a design input: the receive path executes 27
instructions per word at `-Os` and 22 at `-O` (GCC 13.2, disassembly of the
`.ramfunc` section), so that file keeps `-O`.
`check-config-generated-sync` regenerates all four Makefiles from the template
and requires these flags and the `psram_xfer.o` rule. The gate establishes build routing without executing kernel code.

`bmake MACHINE=rp2040 check-storage-counters` links PICO and PICO_UART with
`STORAGE_STATS=no` and `STORAGE_STATS=yes`, checks absence/presence of the
instrumentation symbols, prints paired ELF sizes and restores the default
disabled build. The ordered check-cross-kernel tier includes this gate, so both
the aggregate check and Linux firmware CI run it without racing other
kernel inspections. It neither
flashes a board nor measures a workload; STORAGE.md describes how to interpret
the read-only counters.

### Executed tool capture

`check-c17-tool-capture` belongs to the cross tier and firmware CI's
`check-cross` invocation. Seventeen ARM-toolchain and evaluated-make fixtures establish compiler
header discovery, unchanged object bytes, original dependency-file retention,
failed-command attribution, generated stdin identity, selected archive members,
configuration separation, in-place object-transform identities, output-path
confinement, response-input rejection and forwarded query stdout. The fixtures
execute host tool processes; they do not execute the resulting ARM image.

`C17_CAPTURE_DIR` opts userland, kernel, multicall and board-libc tool paths
into `tools/c17/record_tool.py`. The caller supplies an absolute, fresh capture
directory and PYTHON. The wrapper forwards argv without a shell, retains
compiler dependencies and output bytes, and saves final link maps before ELF
cleanup. Existing dependency destinations and map destinations remain available.
The wrapper rejects unsupported response input before execution. A tool failure retains its exit status and stops short of a successful-output claim; a capture error
fails the build even when the tool itself returned zero. Default builds omit
the wrapper. A complete shipped-source claim additionally requires clean-build
coverage, manifest membership, archive provenance and generated-input edges;
the wrapper's fixture gate alone stops short of those aggregate states.

The same cross gate runs twenty-two shipped-closure fixtures against real ARM
compiler and archive output. An executable includes its selected archive
member; an installed development archive includes all members. Missing
producers, changed headers/artifacts, damaged retained outputs, a dependency
row removed from the compiler's recorded dependency set, missing denominator
rows and open language acceptance reject closure. Equal object bytes under
multiple source names retain every possible owner conservatively.

Eighteen resource fixtures calibrate kernel flash initializers, SRAM region
coverage and overlap, loaded a.out BSS, exact manifest membership, root free
capacity, per-program growth, archive-member changes, executor provenance,
matched toolchains and explicit unmeasured runtime states. The resource
comparer writes all deltas and returns failure for positive constrained-surface
consumption. A changed archive-member set is reported even when final sizes
remain equal; an added dependency requires measured review and rejects default
acceptance. Static resource acceptance leaves runtime stack, heap and storage
traffic open; those measurements require separate calibrated receipts.

A complete manifest capture additionally binds a tracked-file/index snapshot,
a successful logged `clean cleankernel cleanfs` invocation, and the subsequent
successful logged distribution. The checker verifies their ordering, immutable
status receipts and log digests, resolves every packed executable and installed
archive, and preserves PICO/PICO_UART as separate configurations. Generator
provider records remain explicit, and generated C/header language acceptance
stays open until its separate compiler/semantic obligation is recorded.

Capture receipts bind every selected producer to the logged execution ownership
invocation and `C17_SOURCE_SNAPSHOT` digest. A fresh capture exports that
snapshot path alongside `C17_CAPTURE_DIR`. Link receipts retain the archive
bytes selected through explicit filenames, `-l` lookup and linker maps. The
closure checker rejects an archive replaced outside recorded producer commands.
The kernel checksum stamp is an in-place transformation: `kernsum unix`
retains the linked ELF input and stamped ELF output, while `kernsum -c unix`
records a read-only check with an empty output set. All four RP2040 kernel
recipes route stamping through the capture prefix. A real ARM ELF fixture
closes the compile/link/stamp chain and rejects omission of the stamp
record, because the final kernel hash differs from the linker output.
Tracked linker scripts remain inputs rather than generated outputs; separated,
attached and compiler-forwarded script options retain their source identities.
Nested linker INCLUDE directives require an explicit capture adapter and are
rejected by the current wrapper. Installed native startup objects join archives
and packed programs in the manifest denominator. Resource capture requires the
same immutable distribution receipt and manifest digest as dependency closure.

The image builder creates multicall hardlinks inside the filesystem image;
standalone files in DESTDIR remain independent build products. Closure checks
`fsutil -vvv` inode identities for every manifest alias and binds the resulting
image digest to resource capture. The native libc archive uses the BSD a.out
ranlib index; closure reads that format with the repository's host-built `ar`
and excludes the index from the source-member denominator. Generated multicall
linker fragments retain their Makefile, generator and verifier providers.

For a complete local capture, start with staged, stable source and a fresh
capture directory. Select PYTHON in the caller, then run from the checkout:

```sh
set -eu
: "${PYTHON:?set PYTHON to the intended interpreter}"
export PYTHON
mkdir -p .build-logs
C17_SOURCE_SNAPSHOT="$(pwd)/.build-logs/c17-source.json"
C17_CAPTURE_DIR="$(pwd)/.build-logs/c17-command-capture"
export C17_SOURCE_SNAPSHOT C17_CAPTURE_DIR
[ ! -e "$C17_SOURCE_SNAPSHOT" ]
[ ! -e "$C17_CAPTURE_DIR" ]
"${PYTHON}" tools/c17/shipped_closure.py --root . --snapshot "$C17_SOURCE_SNAPSHOT"
"${PYTHON}" tools/run_logged_gate.py --label rp2040-c17-clean \
    --evidence-root .build-logs --execution-lock .build-logs/rp2040-products.lock \
    --idle-timeout-seconds 600 --timeout-seconds 600 \
    -- bmake MACHINE=rp2040 clean cleankernel cleanfs
bmake -j4 MACHINE=rp2040 logged-distribution
"${PYTHON}" tools/c17/shipped_closure.py --root . \
    --records "$C17_CAPTURE_DIR" --source-snapshot "$C17_SOURCE_SNAPSHOT" \
    --manifest distrib/rp2040/_manifest \
    --generated-inputs tools/c17/generated-inputs.json \
    --clean-receipt .build-logs/rp2040-c17-clean.latest.json \
    --distribution-receipt .build-logs/rp2040-distribution-local.latest.json \
    --output .build-logs/c17-closure.json
"${PYTHON}" tools/c17/shipped_resources.py capture --root . \
    --closure .build-logs/c17-closure.json \
    --distribution-receipt .build-logs/rp2040-distribution-local.latest.json \
    --output .build-logs/c17-resources.json
```

Keep aggregate reports outside the command-capture directory. Use unique
snapshot, capture and report names for each execution. Source or index changes
require another frozen capture. Retain immutable invocation receipts rather
than relying on latest pointers after later builds. `--require-language-acceptance`
adds the separate language-closure gate and rejects open denominator rows.

Run the sequence for clean parent and candidate distributions under identical
toolchains and configurations, retaining each resource report. Compare with:

```sh
"${PYTHON}" tools/c17/shipped_resources.py compare \
    --base parent-resources.json --candidate candidate-resources.json \
    --output resource-delta.json
```

Capture first requires each canonical group to own its exact expected artifact
path and hash. Kernel, packed-program and native checks retain that named owner.

The collector writes schema-2 receipts. Complete comparison requires schema 2
on both sides and matching collector digests, measurement-tool hashes and
recorded toolchain identities. Every PICO, PICO_UART, packed-program and native
artifact group retains all selected archives and member digests. Tree archive
identities remain repository-relative; external identities combine a basename
with the retained whole-archive digest. Added archives or selected members
reject even when all numeric deltas are zero. Removed members and changed bytes
remain visible in `archive_selection_changes`. Libc/native compatibility lists
must agree with the complete table.

`validate` accepts schema-1 receipts as explicitly historical numeric and
libc/native measurements. `compare` rejects those partial archive records.
Remeasure preserved parent artifacts with the same frozen collector used for
the candidate, or repeat the clean parent capture. Preserve the original
receipt; a historical receipt alone cannot supply absent archive selections.
The mechanism and calibrated controls are recorded in
`docs/research/shipped-archive-selection-comparison.md`.

A same-source repeat calibrates reproducibility; it stops short of a parent-to-
candidate implementation delta. A comparison against artifacts lacking command
and manifest provenance remains outside accepted paired resource evidence.
Loaded text/data/BSS occupancy excludes measured runtime stack and heap, which
retain explicit unmeasured states. A static fit result cannot admit a process.

Packed-program block accounting includes the four direct addresses and the
256-address single, double and triple indirect trees. Root totals come from
fsutil's measured allocation summary. The closure checker repeats the tracked
source/index snapshot check after graph resolution, so a concurrent tracked
change also rejects the snapshot claim.

Resource receipts measure installed native-development archives and startup
objects as separate byte surfaces beside the packed programs. Comparisons bind
hsaout, fsutil and objdump executable hashes in addition to compiler/linker
versions, and record the collector source digest. The complete archive table
extends the dependency review gate to kernel and non-libc selections alongside
libc and native members.

Retained process-control and timeout measurements identify Git commits that
contain their exact SHA-256-pinned source subsets. The donor gate validates
those blobs and reports changed live paths. The retained-source commit does
not identify unrecorded build inputs or replace the original measurement
receipts. Live changes require their own compiler, behavior and resource gates;
passing historical provenance establishes the historical record only. Firmware
CI already fetches full history for the relocation verifier. A shallow local
checkout must provide the pinned objects before the donor gate can pass.

The capture prefix owns its trailing argument separator only when enabled.
The disabled ELF2AOUT and OBJCOPY values remain exact executable paths for
consumers that quote a path or pass it as one subprocess argument. Evaluated
make-variable controls cover both disabled paths and enabled argv separation.

The donor and multicall ledgers share `measurement_source_identity.py` for
retained Git-blob validation. Multicall source hashes remain the recorded
17-path subset at their retained-source commit; the live-map gate separately
checks evaluated build membership, archive selections, packed sizes, block
savings and root capacity. The generic Git-fixture controls calibrate both
callers' retained-source boundary.


### Password public header

`check-passwd-header-contracts` owns the standalone, repeated-inclusion,
peer-order, type and layout compiler contract for `include/pwd.h`. The default
cross gate executes four accepted fixtures and three deliberate rejections per
available profile. Five mandatory profiles always run; the host compiler and
Clang ILP32 variants may record `unrun` only after a recognized driver rejection
of `-m32`. A compiler source error containing unsupported-option wording remains
a failure. The policy calibration uses a diagnostic fixture for an unavailable
mode and real accepted/rejected C probes for the source boundary. The receipt
records compiler executable hashes, versions, argv, source/diagnostic bytes,
header/verifier hashes and every profile state.

The evaluated libc compiler supplies the production GNU17 ARM command. Strict
C17 adds pedantic and prototype checks without replacing the target ABI flags.
The independent Clang ARM profile and GNU profiles require 32-bit pointers,
a 28-byte password entry and four-byte alignment. Native host declarations
remain a separate width, and a compiler verdict leaves password lookup unexecuted.
The `t18_stdio` Smaller C fixture separately accepts repeated expanded pwd.h
inclusion and executes password size, offset, nested-alignment and key checks
through its Linux EABI test layer. On-device preprocessing and board execution
retain their own acceptance states.

### Directory-relative open and lookup

`check-kernel-ilp32` owns `kernel.openat-namei.ilp32`,
`kernel.openat-namei-multifs.ilp32`, and `kernel.openat.ilp32`. All three ILP32
programs link production `ufs_namei.c`, `vfs_vnops.c`, or `ufs_syscalls.c` as
their exercised boundary requires. The one-mount lookup program executes 395
assertions over cwd, descriptor and root selection, path-copy precedence,
permissions, restricted pathname syntax, symbolic links, locked-parent
deletion, and balanced traversal references. Both lookup programs take a
symbolic link's first block from the production `bmap()`: a pointer into the
superblock, the i-list, past the volume, or a hole fails the lookup with `EIO`,
does not read a block and releases both inodes, and a pointer in the data area
resolves. The two-mount lookup program
executes the same contracts plus mounted-filesystem refusal for 454 assertions.
The open program executes 569 assertions over `O_NOFOLLOW`, `O_DIRECTORY`,
`O_SEARCH`, `O_IDENTITY`, empty paths, descriptor allocation, interruption,
device-open failure, rooted open and mkdir namespace ownership, and unchanged
ordinary `open()` behavior. Identity acquisition accepts only regular inodes,
grants `FIDENTITY` without data access, skips `openi()`, releases namespace
ownership, and rejects fourteen contradictory flag classes before allocation
or lookup.

`check-openat-mutants` generates eighteen warning-clean source variants. Six
namei mutations cover directory/root selection, empty restricted paths,
restricted symbolic links, mounted filesystems, and a followed link whose
refused block is read anyway. Three `vn_open_at()`
mutations cover final-link following, namespace ownership across a provider,
and forbidden provider dispatch for identity-only opens. Nine syscall
mutations cover rooted lookup policy, namespace release and handoff, competing
ownership, and mkdir rollback references. Each mutation must fail its named
assertion; compilation or a different assertion cannot satisfy the
expected-rejection contract.

`check-namei-user-path` continues to own the exact pathname-origin transition
inventory and its nine mutations. `check-kernel-metadata` owns syscall 157,
the four-word argument record, generated outputs and ARM numeric-header
preprocessing. `check-c17-smaller-c` owns repeated public-header inclusion,
the typed `openat` declaration and selected `openat.o` native archive member.

These gates establish the exercised software lookup/open boundary. The private
restricted mode rejects absolute, empty, repeated-separator, dot, dot-dot and
trailing-separator paths before descriptor lookup; it rejects intermediate and
final symbolic links and cross-device traversal after acquiring the locked
target. The lookup gate does not establish identity-conditioned removal or
concurrent-rename serialization. Runtime descriptor pressure, stack and heap
high-water, persistence, deliberate faults and physical-board behavior retain
separate evidence states. `docs/research/openat-directory-relative-lookup.md`
records the ordinary openat contract and matched resource receipts.
`docs/research/rooted-conditional-unlink-plan.md` records the restricted lookup
contract and its resource obligations.

### Rooted identity-conditioned unlink

`check-kernel-ilp32` owns `kernel.unlinkat-beneath.ilp32`. The 32-bit fixture
links the production `unlinkat_beneath()`, `getinode()`, `namei_at()`,
namespace gate, and `dirremove()` definitions. It executes 756 assertions over
expected-descriptor validation, restricted path and root-descriptor errors,
interrupted and handed-off namespace acquisition, regular and directory
identity replacement, immutable and append-only refusal, directory-write
failure, sticky-directory refusal, successful single- and multi-component
publication through cold and populated name-cache routes, the five-reference
and four-distinct-inode nested ownership peak, balanced locks and references,
and an injected release of the descriptor-owned inode reference during lookup. Five
warning-clean mutations omit namespace acquisition, release serialization
before removal, omit identity
comparison, drop the retained expected-inode reference, or decrement the link
count after a failed directory write. Each mutation must fail its named
assertion.

The adjacent 138-assertion topology fixture runs regular-file and directory
rename. The directory case exercises `checkpath()`, destination relookup,
target publication, `..` rewriting, source removal, and `IRENAME` cleanup while
the namespace gate remains owned. Five topology mutations omit gate
acquisition, release it before the second source lookup or directory
`checkpath()`, or restore privileged directory link and unlink; each fails its
named assertion.

The gate establishes that the exercised UFS removal compares the locked lookup
inode with a retained descriptor inode and holds namespace serialization
through the directory write and link-count publication. The gate does not
establish crash recovery, power-loss atomicity, storage-media completion,
concurrent file-content consistency, or physical-board behavior. Those claims
retain separate evidence states.

`check-kernel-metadata` also owns syscall 158, its three-word argument record,
the generated public number and dispatch outputs, and the ARM numeric-header
preprocessing result. Its focused mutation shortens the record to two words
and must fail at the master-row contract. `check-c17-smaller-c` owns repeated
`unistd.h` inclusion, the exact three-argument function-pointer type, and
selection of the separate `unlinkat_beneath.o` member from `lib/libc.a`. Its
damaged-archive control removes the required `filbuf.o` member and must fail
before the archive is restored and accepted.

A matched PICO and PICO_UART link replaces only `init_sysent.o` and
`syscalls.o` in the retained inode-identity removal object lists. Syscall 158
adds 28 text bytes to each linked kernel and changes neither data nor BSS. The
128 KiB kernel-region calculation rounds linked text plus data to four bytes
and retains 24,020 bytes for PICO and 36,504 bytes for PICO_UART. The additive
ABI therefore carries a bounded 28-byte kernel-flash exception. The ARM
`unlinkat_beneath.o` object occupies 20 bytes, contains one 16-byte function,
and appears once in the 389-member archive; the extracted archive member is
byte-identical to the compiled object. These measurements establish linked
placement and archive isolation for the recorded toolchain. They do not make
the remaining kernel headroom available to unrelated changes.

`check-cpio-host` adds `cleanup_identity_test.sh` to the existing odc and
confinement suite. The cleanup fixture compiles the exact cpio source with a
host-only `unlinkat_beneath()` shim and an injected output-write provider. It
exercises truncated input, `ENOSPC`, a replacement immediately before cleanup,
separate cleanup reporting, descriptor lifetime, and an error after the close
shim consumes the descriptor. Invalid-expected-descriptor, pathname-only
unlink and post-close pathname-cleanup mutations have distinct deciding
filesystem assertions. The shim compares identities before calling host
`unlinkat(2)` and therefore cannot establish concurrent host atomicity;
`kernel.unlinkat-beneath.ilp32` owns that production-kernel claim.

Against the exact pre-caller source at `9de6aaec`, the target cpio object gains
112 text bytes and retains data and BSS. The linked ELF and a.out each gain 92
bytes; the a.out grows from 10,524 to 10,616 bytes. The `main()` and `copy_in()`
static frames remain 32 and 128 bytes, and the cleanup helper adds a 24-byte
frame without changing the larger existing input path. The utility retains its
fixed 256-byte path and 512-byte I/O buffers, allocates no heap, and holds only
the extraction-root and output descriptors during cleanup. Archive selection
replaces the equal-sized `unlink.o` syscall member with
`unlinkat_beneath.o`. The caller-complete identity repair therefore carries a
bounded 92-byte a.out exception. The final matched clean distributions record
an 82-byte packed-root increase while retaining 692 data blocks, 287 free
blocks, 33 free inodes, and the existing native-libc size and membership.

### Descriptor-owned compress publication

`check-kernel-ilp32` owns `kernel.publishat-beneath.ilp32` and
`kernel.publishat-beneath-namei.ilp32`. The first fixture links the production
`publishat_beneath()` and `getinode()` definitions and executes 1,055 assertions
over descriptor and restricted-path admission, absent and retained targets,
staged and target identity, sticky-directory permission, immutable and
append-only refusal, same-parent and same-filesystem enforcement, directory
and link-count reservation write errors, post-publication staged-name removal,
and balanced inode and namespace ownership. The second fixture links the production restricted
lookup, namespace gate, `direnter()`, and publication definitions and executes
1,014 assertions through cold and populated name-cache routes.

Eight warning-clean syscall mutations discard the link-count reservation
write error or remove staged identity, sticky-directory permission, target
identity, rooted lookup, namespace serialization, or same-parent enforcement.
The eighth mutation publishes after staged-name removal fails. One adjacent namei mutation
discards the first directory-write error. Each mutation must exit with status
1 at its named assertion; compilation failure or a different assertion cannot
satisfy the rejection contract. A host whose native ILP32 execution is
prohibited records both fixtures as unrun. An explicit `qemu-i386` execution
can discriminate the compiled fixtures while retaining a distinct emulator
evidence class.

`check-compress-host` applies its libc interposition after host system headers
and compiles the interposed object with `_FORTIFY_SOURCE=3`. The input
replacement case requires an explicit hook trace before its exit status can
support the identity verdict. Removing or bypassing the post-header `openat`
rename therefore fails the trace assertion instead of reporting a false
utility success through a fortified inline wrapper. A header mutation removes
that rename and must reproduce the bypass without reaching the replacement
hook.

`check-kernel-metadata` owns additive syscall 159, its five-word argument
record, generated public number and dispatch outputs, and ARM numeric-header
preprocessing. Its focused mutation changes the record width and must fail at
the master-row contract. `check-c17-smaller-c` owns repeated `unistd.h`
inclusion, the exact five-argument function-pointer type, and selection of the
separate `publishat_beneath.o` member from `lib/libc.a`.

Matched PICO and PICO_UART distributions add 820 and 820 linked flash bytes
and change neither linked static SRAM surface. `compress` adds 1,368 text, 12
data, and 224 BSS bytes in the linked a.out. The revision-bound comparison
measured 103,176 bytes left in its then-current 144 KiB process window. The raw and
packed files add 1,380 and 1,153 bytes and consume one additional packed-root
block. The board libc retains 43,010 bytes and 151 members. Exact-command
replay records a 136-byte `publishat_beneath()` frame, unchanged 392-byte
`namei_at()` and 72-byte `direnter()` frames, and a `compress` main frame that
falls from 272 to 128 bytes. Runtime stack, heap, descriptor pressure, storage
traffic, crash recovery, and physical-board behavior remain unmeasured.

`docs/research/compress-publication-identity-plan.md` owns the complete
interface, utility lifecycle, selected archive-member delta, static-resource
exception, and remaining evidence boundaries.

### Cpio rooted creation and publication

`check-kernel-ilp32` extends the three `openat` fixtures with
`openat_beneath()` and `mkdirat_beneath()`. The single-filesystem namei
fixture executes 395 assertions, the multi-filesystem fixture executes 454,
and the syscall fixture executes 511 assertions over rooted lookup, exclusive regular
creation, directory verification and creation, namespace acquisition and
release, interruption, directory-write rollback, inode ownership, and
descriptor publication. The provider-open and advisory-lock cases require the
namespace gate to be released after inode ownership. Sixteen warning-clean
namei, vnode-open, and syscall
mutations remove a rooted policy, follow a symbolic link, cross a mounted
filesystem, release serialization before publication, retain serialization
after return, permit a competing owner, or discard mkdir rollback ownership.
Each mutation must exit at its named assertion.

`check-namei-user-path` records 35 pathname-origin transitions and rejects nine
mutations, including the strict-beneath empty, symbolic-link, and mounted-root
cases. `check-kernel-metadata` owns additive syscall 160 with four words and
syscall 161 with three words, their generated public numbers and dispatch
outputs, and ARM numeric-header preprocessing. Focused metadata mutations
shorten each argument record and must fail at the master-row contract.
`check-c17-smaller-c` owns repeated public-header inclusion, both exact
function-pointer types, and one selected wrapper member for each interface.

`check-cpio-host` applies all libc interposition after host system headers and
compiles the interposed objects with `_FORTIFY_SOURCE=3`. Explicit traces prove
that rooted open, mkdir, removal, and publication hooks observe each scheduled
transition. Ancestor relocation runs immediately before directory creation,
staged regular-file creation, and publication. Foreign target and staged-file
replacement run before publication, while a separate staged replacement runs
during failed cleanup. The requested target appears only after the staged
descriptor has received the complete archive payload and
`publishat_beneath()` accepts the retained identities. The process working
directory remains unchanged throughout extraction. Cpio passes the final
umask-filtered owner-access mode during rooted directory creation, so a later
replacement keeps its own mode. A preexisting staging-name symbolic link
remains unchanged while extraction advances to the next bounded candidate.
Production publication preflights the target, removes the staged name,
revalidates the target, and performs the final directory-entry commit. A
staged-removal write failure precedes target mutation. A later target-write
failure can leave both names absent while the live descriptor retains the
inode, and the syscall cannot report failure after target publication.

Seven warning-clean cpio mutations cover cleanup identity, direct final-name
creation, current-directory parent traversal, pathname-based directory chmod,
and premature failure on a staging symbolic link. A separate interposition
mutation removes the rooted-open rename and reproduces false success without
reaching the scheduled hook; the missing trace rejects the result. The
portable shim models only the named host transitions. Production atomicity
belongs to the ILP32 fixtures under UFS namespace serialization.

`docs/research/cpio-rooted-creation-identity-plan.md` owns the interface,
bounded staging-name construction, utility lifecycle, static-resource receipt,
and remaining evidence boundaries.

Matched parent and candidate schema-2 captures report +496 PICO and +496
PICO_UART flash bytes with zero linked static-SRAM delta. Cpio grows from
10,384/200/884 to 10,760/200/884 text/data/BSS bytes, from 10,616 to 10,992
raw bytes, and from 8,852 to 9,144 packed bytes. Its packed allocation remains
ten blocks; the root remains at 693 data blocks, 286 free blocks, and 33 free
inodes. The native board libc remains 43,010 bytes with 151 members. Cpio adds
`mkdirat_beneath.o`, `openat_beneath.o`, `publishat_beneath.o`, and
`strrchr.o`, and drops `fchmod.o` and `mkdir.o`; every other shipped program and archive
selection is unchanged.

Exact recorded PICO and cpio compiler commands replayed with
`-fstack-usage` attribute +10 text bytes to `init_sysent.o`, +35 to
`syscalls.o`, +412 to `ufs_syscalls.o`, +36 to `vfs_vnops.o`, and +337
to `cpio.o`; `ufs_namei.o` remains unchanged. `namei_at()` retains its
392-byte static frame. `publishat_beneath()` grows from 136 to 240 bytes and
becomes its translation unit's maximum. Cpio's maximum moves from the
128-byte `copy_in()` frame to the 152-byte `copy_out()` frame; `copy_in()`
uses 136 bytes in the candidate, and `main()` remains 32 bytes. The resource
comparison and object/frame receipt have SHA-256 values
`4d7079934d3c0ba7b7a976c1a6de62a19fb672a75619541afdd72f2fa175a810`
and `f1e1018384df4a91a25f2d8fb3cf957ccf11ac1ea37779eaf75e8fd829ceb372`.

The comparer rejects the positive kernel, cpio, and archive-selection deltas
under the default nonpositive-growth rule. The bounded exception's
revision-bound receipt retains 22,706 PICO and 35,188 PICO_UART flash bytes
and 135,612 static bytes in its then-current 144 KiB process window. Runtime
stack, heap, descriptor high-water, and
storage traffic remain open; the static remainder does not establish process
admission for an unmeasured workload.

### Descriptor-conditioned rooted hard-link publication

`check-kernel-ilp32` owns `kernel.linkat-beneath.ilp32`. The fixture links the
production `linkat_beneath()` and `getinode()` definitions and executes 502
assertions over descriptor and namespace-gate admission, restricted source
and destination lookup, source identity, final symbolic-link refusal,
immutable and append-only source refusal, link-count exhaustion, reservation
write failure, absent-target publication, existing-target refusal,
cross-filesystem rejection, addition to an append-only directory,
directory-write rollback, and balanced references. The source descriptor
remains live from tar's provenance and special-mode checks through the rooted
publication call.

Nine warning-clean mutations remove source identity, the retained root,
final no-follow, namespace ownership through publication, reservation-error
preservation, failed-publication rollback, absent-target enforcement, or the
link-count limit, or incorrectly reject addition to an append-only directory.
Each mutation must exit with status 1 at its named assertion. Compilation
failure or a different assertion cannot satisfy the rejection contract.

`check-kernel-metadata` owns additive syscall 162, its four-word argument
record, generated public number and dispatch outputs, and ARM numeric-header
preprocessing. A focused metadata mutation shortens the record and must fail
at the master-row contract. `check-namei-user-path` accounts for both rooted
lookups inside the owning function and rejects a misplaced-call control.
`check-c17-smaller-c` owns repeated `unistd.h` inclusion in
`t20_rooted_interfaces`, the exact four-argument function-pointer type, and
selection of `linkat_beneath.o` from the board libc. Keeping that public-header
surface in the focused translation unit preserves Smaller C's fixed symbol
table while `t18_stdio` continues to exercise stdio, directory, password, and
time interfaces.

Matched clean distributions use parent revision `81ffa471a3b360e8b71c3ce9d766fef84a06eddf`,
bmake 20260912, arm-none-eabi-gcc 16.2.0, and GNU ld 2.47.20260726.
The comparison reports the following constrained surfaces:

| Constrained surface | Parent | Candidate | Delta | Candidate margin |
| --- | ---: | ---: | ---: | ---: |
| PICO flash bytes | 108,366 | 108,726 | +360 | 22,346 bytes below 128 KiB |
| PICO `.bss` / SwapRAM / scratch bytes | 15,272 / 16,384 / 8,192 | 15,272 / 16,384 / 8,192 | 0 / 0 / 0 | unchanged |
| PICO_UART flash / `.bss` bytes | 95,884 / 14,832 | 96,252 / 14,832 | +368 / 0 | 34,820 flash bytes below 128 KiB |
| Tar text / data / BSS bytes | 26,976 / 688 / 3,920 | 27,000 / 688 / 3,920 | +24 / 0 / 0 | 31,608 loaded bytes; revision-bound 115,848 static bytes below the then-current 144 KiB limit |
| Tar raw / packed bytes / packed blocks | 27,696 / 22,990 / 24 | 27,720 / 23,022 / 24 | +24 / +32 / 0 | unchanged block count |
| Native board `libc.a` bytes / members | 43,010 / 151 | 43,010 / 151 | 0 / 0 | unchanged |
| Packed-root data / free blocks / free inodes | 693 / 286 / 33 | 693 / 286 / 33 | 0 / 0 / 0 | unchanged |
| Every other shipped a.out and archive selection | measured baseline | unchanged | 0 | unchanged |

Tar replaces selected `link.o` with `linkat_beneath.o`. The comparer rejects
the positive flash and tar-byte deltas and the changed archive selection under
the default nonpositive-growth rule. The candidate requests one bounded
exception for the complete source-identity publication mechanism. Tar retains
its fixed path and I/O buffers and leaves persistent utility allocation unchanged. The
static process-window remainder excludes stack and heap admission.

Exact recorded PICO, PICO_UART, and tar compiler commands replayed with
`-fstack-usage` attribute +5 text bytes to `init_sysent.o`, +19 to
`syscalls.o`, +340 to `ufs_syscalls.o`, and +24 to `tar.o`.
`linkat_beneath()` uses a 216-byte static frame. The existing
`publishat_beneath()` frame remains the 240-byte `ufs_syscalls.c` maximum.
Every tar frame is unchanged, including its 832-byte `putfile()` maximum.
Compiler static frames establish neither a complete call chain nor runtime
high-water.

The parent resource, candidate resource, resource comparison, and exact-command
object/frame receipts have SHA-256 values
`82c56338f70422cd98b6a17a9a033fae61edbd69b327be2b8be7e3af6508dfb5`,
`0a91aa932f744e184ab9aed8baf74a4eb2e53522140627cfed5fd94c6118bb3b`,
`ca24b607a078ce87cbc91e14e7b4aee7d577e88e76102bcfb2097604260bbf6a`,
and `06a94f7851fd08a9b65860213c2397a494e6668ec394eeca5b4956453ed690b2`.
Runtime stack and heap high-water, descriptor/inode pressure under a complete
extraction workload, directory-write recovery, persistent-media traffic, and
physical-board behavior retain separate evidence states.

### Tar rooted regular-file publication

`check-tar-host` owns `tar.regular-publication.native`. The exact tar
source and host shim compile under strict C17 warnings, address and
undefined-behavior sanitizers. Tar retains an optional extraction-owned target
descriptor and a staged descriptor, writes the complete regular payload and
metadata through the stage, and calls `publishat_beneath()` only while both
pathnames still identify those descriptors. Successful publication clears
staged cleanup ownership. Every ordinary failure and fatal archive-read exit
calls descriptor-conditioned cleanup before filter teardown.

The host schedule covers first publication, repeated write-only and mode-zero
members, truncated payload, and archive-read `EIO` once the regular archive
descriptor advances past exactly one 512-byte header record. The oracle
requires the distinct tape-read diagnostic and status. The schedule also
covers output-write failure, staged and target replacement, pathname
publication, and all 62 occupied staging candidates. Mutations remove
`done()` cleanup, staged
or target identity, rooted publication, or bounded stage search. Each mutation
must leave its named foreign entry unchanged or expose the expected retained
stage; a missing hook trace, different status, or unrelated diagnostic cannot
satisfy the oracle. The shim maps `O_IDENTITY` to Linux `O_PATH` or macOS
`O_EVTONLY` for the scheduled host comparison. Kernel permission independence,
provider suppression, `FIDENTITY`, and namespace release belong to
`kernel.openat.ilp32`.

Tar adds `openat_beneath.o`, `publishat_beneath.o`, and
`unlinkat_beneath.o` to its selected libc members and allocates one
256-byte staging-path buffer during extraction. `check-kernel-headroom`
owns the PICO and PICO_UART flash margins this change consumes, and the
shipped-closure comparison owns the tar and root-image deltas.

`kernel.file-owner` owns the descriptor-operation refusal: `flock()` on an
`O_IDENTITY` descriptor returns `EBADF` for shared, exclusive, nonblocking
and unlock requests without reaching the lock code, while read and write
descriptors still lock. With the refusal removed, exactly those three
identity assertions fail.

Runtime stack and heap high-water, descriptor/inode pressure under a complete
extraction workload, directory-write recovery, persistent-media traffic,
symbolic-link publication, conditional removal, directory metadata
reacquisition, and physical-board behavior retain separate evidence states.

## Optional graph layout research tier

`check-graph-layout` runs `tools/graph_layout_test.py` and
`tools/graph_layout_trace_test.py` and `tools/performance_lab_test.py` with the
selected `${PYTHON}`. It requires the pinned NumPy/SciPy research dependencies,
and is an on-demand target outside the aggregate firmware checks, because
firmware.yml's lint tier installs neither NumPy nor SciPy. The
`graph-layout-model` job of `.github/workflows/firmware.yml` installs the
pinned requirements and runs these same host commands in the nightly and on
manual dispatch. This tier establishes model
algebra, trace admission and cache-hypothesis behavior, not target compilation
or physical timing. It includes all-state QUBO/Ising checks, a changed-edge
optimum, an independent dense QAOA mixer oracle, invalid input controls,
LRU/FIFO distinguishing accesses, crossing-line fetches, and a host GNU linker
ordering fixture. The linker case explicitly skips without cc, ld and nm;
a skipped case stops short of a linker result. Full acquisition and relink/board
admission are described in `docs/research/graph-layout-experiment.md`.
The performance tests additionally check Bellman solutions against a direct
linear solve, transport against every small assignment, offload contention
and capacity controls, profile dependency/union costs, drift-diffusion against
an analytic absorption law, MPS Schmidt loss, conserved walk probabilities,
tail parameter recovery and emitted QASM against independent gate evolution.

`check-layout-extensions` requires the pinned extended requirements and runs
the MILP/enumeration, fixed-cardinality noisy-circuit and tensor-only MPS
controls. The `graph-layout-arm` nightly job also compiles the production HSX
decoder for M0+ with a pinned Zig toolchain and executes it under Unicorn, accepting
traces only after decoded bytes and return length match. This establishes
compiled algorithm behavior under emulation, not a booted kernel or board
cache timing. Its artifacts retain the ELF, symbol map, traces and report.

## Hybrid release and policy specification tiers

`check-hybrid-release` requires an OpenSSL implementation with Ed25519 and
ML-DSA-65. It executes real signing and verification against synthetic UF2
bundles, malformed/corrupted controls, wrong epochs and rollback sequences,
private staging, and failed/successful mocked flash delegation. No serial or
picotool operation occurs in this tier. `check-release-policy` runs Lean 4.19.0
from `tools/proofs` through `lake env` (`LAKE` and `LEAN` select the
commands; elan reads `lean-toolchain` there) and checks Python manifest geometry, specification
theorems and a rejected AND-to-OR mutant. These optional tiers leave the target dependencies unchanged. The `pq-release-proofs` and `pq-release-hybrid` jobs of
`.github/workflows/firmware.yml` run their CI equivalents in the nightly and on
manual dispatch; the hybrid job takes OpenSSL 3.5.7 from conda-forge because
the ubuntu-24.04 runner image ships OpenSSL 3.0.x without ML-DSA.
Proofs concern the stated policy, not Python/OpenSSL refinement or hardware.

## MATEzinho desktop gates

`check-matezinho-host` (in check-host) executes the original state machine and
band renderer under ASan/UBSan, compares incremental output with full scene
reconstruction through 1500 seeded actions (the oracle copies only the dirty columns each band reports, so a `mark` that under-reports fails, and a repaint after each scripted case must leave the same file as the dirty-column writes), pins the centered Files tile
label's leading edge and the position of its trailing glyphs, checks view
retention and input bounds, verifies pinned artwork bytes, and rejects malformed/truncated packs
and image overwrite. Its Settings checks step both lights from the kept or the
already requested level, clamp at 0 and 240, and leave an unreadable light
unstepped; the frame checks require Right to change a light's row, Left to
undo it, and Left on the unlit keyboard to leave it unchanged, through the
development build's stand-in controller. Five mutants of the dirty-column mechanism (`tests/matezinho/mutants.py`: `mark` ignoring x, replacing instead of widening, reporting full width, a range left dirty after render, a PPM sink writing at column 0) each fail for their named reason after an unmutated run passes. Four mutants fail the Settings checks (a stand-in that drops every write, Left raising a light, no clamp at 0, no write after a
key). These checks run against the stand-in; the kernel nodes and
`backlight(1)` run only in the Renode stage below. Sparse 16 MiB, 32 MiB and approximately 32 GB images are
host files, not SRAM. The test oracle's full frames are absent from the desktop.

`check-matezinho-qemu` (in check-qemu) runs the same application sources as
Thumb-1 on `qemu-arm -cpu cortex-m0`. Eleven scripted frames, one of them Settings after
both lights step, must equal the host renderer byte for byte, and a note must save through Linux EABI. A linker
MEMORY region contains the executable, static state, 16 KiB heap and 8 KiB
stack within 192 KiB. This is a newlib application seam, not a GizmoBSD kernel
boot, MPU test, timing measurement or RP2040 peripheral test. Directory APIs
and exclusive shell launch are supplied only by the native/board backends.

`check-matezinho-sd` stands outside the `logged-check` aggregate because it
needs a .NET SDK of version 8 or later; the firmware workflow runs it on every pull request as
the logged `linux-matezinho-sd` step after the Renode pin check. .NET 8 compiles
FileSD against test-only peripheral interface declarations, then the actual
sdspi.c drives it through C-callable delegates. The gate checks identification,
CSD capacity, last-sector read/write, read-only refusal and an absent-transport
negative control for SDSC and SDHC sizes. It does not execute PL022 or Renode's
scheduler. Renode integration uses the real peripheral interfaces through
`tools/renode/matezinho.resc`; it is a separate evidence class.
`tools/renode/check-matezinho.py` also raises both lights from Settings as
`operator` and requires the keyboard model's levels to move (160 to 176,
0 to 32), which happens only through the setuid `backlight` the
`matezinho` closure needs (`MATEZINHO.md`). Physical board
qualification remains opt-in and is not performed by any desktop gate.

## uLisp interpreter gates

`check-ulisp-host` (in check-host) builds `usr.bin/ulisp` for the host as
strict C17 with `-Wall -Wextra -Werror` and runs the corpora of
`tests/ulisp`, each compared with its checked-in transcript: `language`
(arithmetic, floats, lists, strings, arrays, closures, errors, tracing, the
pretty printer), `system` (the documentation file, files, the library file,
image save and load), `repairs` (float output that differs from upstream on
purpose, and the top-level `return`, `defvar`, `ignore-errors`, `write-string`
and `expt` cases the standard decides), `conformance` (cases cited to sections
of the Common Lisp HyperSpec), `arith` and `types` (generated from
`builtins.def`: every integer builtin at the edges of a 32-bit integer, every
builtin with each argument replaced by an object of each kind; `types` must stay free of "memory fault"), `images` (damaged saved images that must be refused)
and `devices` (the drawing functions against a frame buffer in
memory, whose `save-bmp` file is held to a checksum, the directory listing
the timing functions, the pin functions, `analogwrite` with an analogue
loopback in the host device model (a duty written to a pin reads back as its
12-bit count, scaled to uLisp's 10 bits on the way out, the duty clamped to 0-255 on
the way in, and pins past GP29 refused) and two consecutive faulting
`register` reads that the signal handler must turn into errors). A second process with a smaller workspace then
loads the saved image, which rebases every address in it. The same corpora
run again with the address and undefined-behavior sanitizers. `hilite-test`
holds the classes of `hilite.c` to a table of lines, and `hilite-pty.py` runs
the interpreter on a pseudo-terminal behind a small terminal model: the
colors of the builtin table, the repaint of a wrapped line, the cursor keys
(left, right, Home, End, Delete, backspace and insertion inside the line, with
the cursor position checked on wrapped lines), the colors of the printed value,
and that no escape sequence reaches a dumb or absent terminal, `-n` or a pipe.
Then 78 mutants (62 of `ulisp.c` and the other sources, including six on
`analogread` and `analogwrite`: the 10-bit scaling, the pin ranges of both, the
pin handed to the device and the high and low duty clamp; 8 of `hilite.c`; 8 of
the editor and printer) must each fail the check that owns them with its
status: a transcript difference (status 1), or for a run that never ends the
timeout (status 3); a mutant that fails to build or start is a harness error.
The host devices are stand-ins: pin, ADC, PWM, sound and panel code stay outside the gate.

`check-ulisp-qemu` (in check-qemu) runs the a.out the tree links, with the
tree's libc, libm and float routines, through `tests/qemu_aout/aoutrun` on
`qemu-arm -cpu cortex-m0` inside the 192 KiB window. The `language`,
`system`, `repairs` and `conformance` transcripts must equal the host's byte
for byte, and
the image reload runs there too. Two corpora need the target: `stack`
(recursion in `eval`, `equal`, the printer and the reader ends in the
"stack overflow" error and the workspace is whole afterwards; a structure
4,000 cells deep is collected) and `code` (`defcode` assembles Thumb
instructions into the process's data and calls them). The loader serves no
directory read, timer or device, so `directory`, `delay`, the drawing
functions, the pins and the sound are compiled for the target and not
executed by this gate. The loader answers `sigaction` and `sigprocmask`
without delivering a signal, so no handler runs here. This is
instruction-level execution of the linked program, not a kernel boot, an
MPU test or a PicoCalc run. The same gate holds the workspace at the first
prompt (empty environment) to `ULISP_FLOOR` cells, 13,900: the cells are what
the process window leaves after the program image, at 8 bytes a cell, so each
byte added to the program costs an eighth of a cell.

`check-renode-ulisp` stands outside the aggregate, as `check-renode` does,
and needs a flash image built with `IMAGE_WITH=ulisp`. It boots the
PICO_UART kernel under Renode, logs in and drives `/usr/bin/ulisp` over
UART0 (`tools/renode/check-ulisp.py`): the kernel's exec and break, a
recursion that ends in "stack overflow" and the evaluation after it, a file
written and read back, the directory read, the documentation file, a
250 ms delay, machine code from `defcode`, two `register` reads the MPU
faults, the tty's interrupt character ending `(loop)`, end of input, four
exit statuses and a second process loading the first one's image. The kernel lacks a PicoCalc device, so the drawing and pin functions, `analogwrite`
included, are held to their error messages; `analogread` reads input 0 of
a bare Pico, which Renode's ADC model answers, and the step expects an
integer. The two steps changed with the ADC and PWM interface and have not
been run since. The run starts `ulisp -n`, which keeps the console line editor
and the colored value off: without `-n` the editor and the color follow `TERM`
(on when input and output are terminals, `TERM` is set and is not `dumb`), and
the UART console is a `TERM=xterm` terminal the program cannot tell from the
panel. Renode's models are third-party; this
is not a board run.

`bmake -C tests/ulisp check-oracle ULISP_INO=<path>` stands outside the
aggregate because the upstream source is not in the tree. It checks the file
against the pinned SHA-256, builds the unmodified `ulisp-picocalc.ino` for
the host as 32-bit C++ against the stand-in of `tests/ulisp/oracle`, and
requires the `language` transcript of the port to equal the upstream
program's. No uLisp gate runs on a board;
`docs/research/ulisp-c17-port.md` records what remains unmeasured there.


The V7 format gate exercises a 128 MiB volume of 262144 sectors through
the ILP32 kernel inode layer, the host V7 tool, and the independent block
and link checker. Its last-buffer read sets a 24-bit indirect-block address
through the kernel codec. The 4096-sector volume remains the mutation
fixture. The native SD root uses 131072 blocks of 1024 bytes at the same
capacity. The Renode SD-root harness derives partition boundaries and card
capacity from the supplied image length.

The SD configuration probe checks CHILD_MAX, LINK_MAX and PIPE_BUF by
name. Its pipe test checks exact-fit writes, refusal without consuming
space, partial progress on a large nonblocking write, and records from two
concurrent writers. The host pipe gate checks residual counts on errors and
models a drain while a writer waits. Its exact-fit and split-record mutants
must fail different assertions.

### Host fsutil directory-record validation

`check-fsck-inode-range` preflights every allocated directory through the
production fsutil decoder before a writable check reaches a repair phase. A
record must hold its eight-byte header inside the loaded block, have a nonzero
four-byte-aligned length within that block, and hold a terminated name without
NUL or slash bytes. A live name must fit both its record and the 64-byte
destination. The final record may reach the end of its 1024-byte block when a
repairable inode size ends earlier. Three malformed-image scenarios cover a
record that crosses its block, a 64-byte live name, and a name whose declared
length crosses its record. Read-only and writable checks return failure and
leave each image byte-identical. The calibrated record-bound mutant must fail
all three scenarios.
