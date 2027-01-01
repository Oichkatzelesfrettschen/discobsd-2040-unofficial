# Agent guide: GizmoBSD RP2040 port

GizmoBSD forks chettrick/discobsd (`upstream`, fetch-only master);
`origin/main` is the owned branch. `docs/INDEX.md` routes port documentation
under `sys/arch/rp2040/doc` and research under `docs/research`. A document
cited as authority by shipped code, a Makefile or the root manifest belongs
in the former and its `research/README.md` index; investigations and proposals
belong in the latter. The
constrained-C and C17 migration proposal is `docs/research/STYLE-GUIDE.md`,
outside the startup instruction chain.

`AGENTS.md` owns these rules. The regular `.claude/CLAUDE.md` is its generated,
byte-identical compatibility copy. Run `sh tools/sync_agent_instructions.sh`
after editing the canonical file; do not add active imports.

## Target

RP2040 is Cortex-M0+ (ARMv6-M, Thumb-1), without FPU or MMU, with 264 KB
SRAM and 2 MB QSPI flash. The fixed layout is a 128 KB kernel, 1536 KB
Dhara root (989 KB usable), 384 KB raw swap and one flat 192 KB process
window for OMAGIC a.out text, data, bss and stack. The MPU grants permissions,
not address translation. Protection claims require written/read-back register
values, privilege transition, region coverage and a deliberate fault test;
`sys/arch/rp2040/doc/MPU.md` owns the map and evidence. Boot ROM V3 is verified
on the measured board. USB CDC-ACM is the primary console; UART0 on GP0/GP1
is the fallback. With one board attached, resolve its port through
`/dev/serial/by-id/*GizmoBSD*` (`*DiscoBSD*` for a kernel built before the
rename). A kernel that reads the flash unique ID
reports USB serial `<16 hex digits>-rp2040`; one that cannot, or an older
kernel, reports `rp2040`, and two such boards enumerate alike (2e8a:000a).
With two boards attached, name the USB port (`--usb-port 1-3` or
`GIZMOBSD_USB_PORT` for `gizmobsd-flash`, `gizmobsd-connect`, `gizmobsd-term`
and `gizmobsd-web`) whatever their serials; all four refuse to act on an
unnamed board then.

A PicoCalc takes a new kernel from its SD card, not from USB. The kernel for
board sessions and card images is PICOCALC_SD (`picocalc-sd-kernel`, UF2
`distrib/rp2040/unix-PICOCALC-SD.uf2`; root on the card's type b7 partition,
160 KiB layout); PICOCALC_SD_DIAG (`picocalc-sd-diag-kernel`) is the testing
kernel, the same configuration with DIAGNOSTIC, GLOBAL_DEBUG and STORAGE_STATS
at `-Og`. The UF2 goes
to `/pico1-apps/gizmobsd.uf2` (move a `discobsd.uf2` off the card first), and
the loader programs it only when entered
with both USB cables unplugged, power off, then Up held while pressing power
(Up twice more reaches the list). A plain power-on starts the kernel already
in flash, and micro-USB plugged at power-on puts the loader in USB drive mode
with no application list; confirm the result with `sysctl kern.version`.
`sys/arch/rp2040/doc/PICOCALC.md` owns the procedure.

## Build, image, flash

Select `PYTHON` in the caller before every build or gate that invokes a Python
tool. The build system rejects an empty interpreter value.

    : "${PYTHON:?set PYTHON to the intended interpreter}"
    export PYTHON
    bmake MACHINE=rp2040 logged-distribution # tools, kernel, world, sdcard.img
    bmake MACHINE=rp2040 logged-flash        # distrib/rp2040/flash.uf2
    bmake MACHINE=rp2040 logged-kernel       # PICO unix.uf2
    bmake MACHINE=rp2040 logged-build        # required before aggregate check
    bmake MACHINE=rp2040 logged-check        # build, then non-hardware tiers
    bmake MACHINE=rp2040 logged-ilp32        # ILP32 execution inventory CI requires

`distrib/rp2040/host/DEVELOPMENT.md` owns host setup and manual flashing.
`bmake build` does not relink programs after libc changes: clean first when
the change must reach all programs. Rebuild sysctl and adminbox from clean
after `sysctl.h` or `machine/cpu.h` changes. The generated PICO and PICO_UART
Makefiles are tracked; synchronize both when generation inputs change.

## Tests

- Run `bmake MACHINE=rp2040 logged-build` before a directly selected internal
  check target. `logged-check` runs the logged build first, then lint, host,
  32-bit POSIX shell, cross,
  qemu-user, host-package and board-build tiers. `check-renode` boots a
  PICO_UART kernel and stands outside the aggregate. `logged-ilp32` runs the
  ILP32 execution inventory, which also stands outside it and which the
  weekly full run requires. Board execution requires
  explicit opt-in. `sys/arch/rp2040/doc/TESTING.md` owns each gate's execution
  class and claim; add new gates there and to the root Makefile and CI owner.
- Iterative local validation covers the changed files: build the touched
  programs or kernels, run the gates whose inputs include those files (the
  owning `check-*` target, its mutants, `ruff` or `shellcheck` on a changed
  script, the C17 ledger after a C edit) and, for a change the target runs, the
  Renode stage that exercises it after `logged-distribution` and
  `logged-flash`, since `check-renode` boots the flash image. CI runs on
  self-hosted runners in Ubuntu 24.04 containers with arm-none-eabi-gcc 13.2.1,
  one job at a time each: label `gizmo-ubuntu-24.04` for every job but the
  Renode one, label `gizmo-renode` for that. It runs
  the toolchain install, lint, changed-comment and changed-text checks on each
  pull request (about a minute); a push to `main` adds the warning-free build,
  kernel headroom, flash image and the Renode UART0 boot, and every tier runs
  weekly and on manual dispatch; a failed scheduled run opens the issue
  "Nightly gates failed". The local gates over the changed files, `logged-build` among
  them, are therefore the evidence a merge has for the build and for every
  tier outside the lint and changed-text checks.
- The full local chain -- `bmake clean`, `logged-build`, `logged-check`,
  `logged-ilp32`, `logged-distribution`, `logged-flash`, `check-renode`,
  `check-renode-union` -- takes about an hour serialized, 40 minutes of it in
  `logged-check`. It runs when the owner requests it, or, after an
  AskUserQuestion that the owner answers yes, following a sweeping change: a
  shared header, libc, the build system or the kernel across subsystems.
- Pass `-j"$(sh tools/online-cpus.sh)"` to `build`, `flash`, `check-host` and
  `check-cross` and their logged forms, as CI does
  (`.github/workflows/firmware.yml`); the logged wrappers pass the parent's
  job server through. A target CI runs serially stays serial locally.
- Logged local targets allocate immutable invocation directories under
  `.build-logs`, update a label-specific latest receipt and share one worktree
  product lock. `logged-check` applies one total deadline across build and
  check; a failed build records the check stage as blocked. A process group
  that survives bounded cleanup leaves an ownership barrier and quarantine
  receipt. Logged product mutation remains closed while ownership is active or
  a recorded group remains visible. Resolve an unknown pending launch only
  through `tools/recover_logged_execution.py` after inspecting the host and the
  exact terminal status receipt.
- Give the CI run and each local logged target its own watcher. Each
  watcher exits on its job's first failed part or terminal status. A waiter
  that chains two jobs holds the first job's failure until the second ends.
- `BUILD_LEGACY_NON_ARM=yes legacy-non-arm-verify` checks archive identity.
  `BUILD_PDP11_V6=yes` explicitly opts into isolated PDP-11/V6 tests; neither
  makes legacy code part of the maintained ARM build. See
  `docs/research/arm-main-legacy-build-isolation.md`.
- Board tests under `tests/rp2040` are absent from the shipped manifest.
  Stage test-image entries in `distrib/rp2040/mi.rp2040` and revert them before
  committing. Host package tests and setup live in `distrib/rp2040/host`.

## Evidence

Match evidence to the claim. Specifications define intended interfaces;
source describes the implementation; tests establish behavior for their
exercised conditions; hardware observations establish behavior for the
measured configuration. Investigate contradictions rather than resolving
them through a universal ranking or a count of agreeing observations.
Name the source revision, execution environment, exercised conditions and
remaining uncertainty. sys/arch/rp2040/doc/DATASHEET-INDEX.md resolves
RP2040 datasheet sections to pages.

Build, host, cross, qemu-user, Renode and physical-board results are separate
evidence classes. A warning-free build establishes compilation. Qemu-user
exercises an instruction sequence; Renode boots with third-party peripheral
models; a board run measures the exercised silicon configuration. A test
target that skips an optional variant establishes execution only for the
variants it ran. `sys/arch/rp2040/doc/TESTING.md` defines the gates.

A new gate, linter or probe is calibrated against a known-good and a
known-bad input before its verdict counts, because a pass means the subject is
good only from a gate that rejects its known-bad input.

For a kernel or driver change that rests on board behavior, record the direct
observation, governing specification or invariant, implementation hypothesis,
falsifier, deciding capture and predicted gate movement before editing.
Investigate deviations instead of rewriting the prediction.

### Stop points

Report and rescope when a result contradicts the model or specification,
or a fix needs an architecture choice the tree leaves unsettled. Name the
evidence chain, alternatives and next discriminating measurement. Preserve
the hardware opt-in boundary while investigating.

Compare implementation, interface requirements and test oracles for each
claim. Identify exercised failure modes and shared oracle assumptions; record
the search, history or binary-inspection command behind a symbol claim.

## Remotes and publication

Push only to `origin`. Treat `upstream` as fetch-only; rebasing upstream into
`main` or submitting a patch upstream requires a deliberate scoped request.
Use merge commits for reviewed pull requests. Rewrite a branch's history
before review when needed; do not squash at integration.

## Source comments

Describe current behavior, invariants, and non-obvious constraints. Put
investigation chronology, review discussion, and change history in commits,
issues, or research notes. Name related symbols and files when they clarify
the mechanism. Comment length follows the mechanism's explanatory needs;
individual words such as "this", "now" or "previously" do not decide whether
a comment describes implementation behavior or investigation history.

Inherited legacy text stays: the dated change notes, SCCS and version
lines, author initials and usage lines that BSD, RetroBSD and upstream
DiscoBSD sources carry at the top of a file or above a routine are
provenance, with the same standing as a copyright header. A rewrite keeps
every such line verbatim. It may move the block to the top of the file or
regroup it for formatting, and it states the current behavior in a new
comment beside it, never by editing or deleting the inherited lines. The
rule for new comments above governs only text written for this port.

A TODO names the missing mechanism, the constraint that defers it and its
durable tracking artifact. New work lands complete.

## Commit messages

Use a component-and-mechanism subject. The body records the failed or
preserved invariant, claim-specific evidence and test outcome; the PR holds
command logs and environment tables. Keep chronology in commits and PRs,
not source comments. Commits and pull requests carry no AI attribution
trailer or line. Each commit must build and bisect independently; separate
formatting changes.

## Reports and patches sent upstream

Send upstream reports only on explicit request. Save the draft under
`docs/research`. Lead with the finding, mechanism and user consequence.
Include exact environment, claim-specific evidence, reproducible steps, a
`git am` patch, before/after measurement and residuals. Follow the
recipient's conventions.

## Safety stop-line

Stop feature work and report a secret, token or private hostname in a tracked
file or log;
unquoted data reaching `sh -c`, `eval` or a generated script; an untrusted
input path; or a board-flash/serial path reached without caller authorization.
Hardware gates require an exact opt-in value; unset, empty and zero remain
closed. Root Makefile targets only build board tests. Explicit invocations of
`gizmobsd-flash` or `picotool` carry the user's authorization.

## Tools

Use source search, history, compiled-object inspection and behavior probes
according to the claim. Run the repository's lint gates (`shellcheck -S error`
and `ruff`) and compile with `-Wall -Wextra -Werror`. The ShellCheck gate
filters warning-level diagnostics; changing that severity requires a separate
calibrated gate change. Report unavailable tools and unrun checks with their
blockers; a missing tool never becomes a passing check.

## Conventions

- Work in a worktree under `~/worktrees/discobsd-2040-unofficial/<branch>`,
  push the branch, open a PR against `origin` main, merge, delete branch and
  worktree. Never commit to main directly. Preserve unrelated edits, untracked
  files and other worktrees; remove only proven task residue.
- Build outputs are ignored per directory (a .gitignore holding the
  program name); never commit compile outputs, the sdcard image or test
  a.outs.
- Retire a worktree when its branch merges: confirm the tree is clean and
  HEAD is reachable from a pushed ref, `git worktree remove` it without
  `--force`, and confirm the removal through `git worktree list --porcelain`.
- After a fix, read `git diff --staged` adversarially: every removed line is
  an intended correction, every test label names the command that actually
  runs, and every symbol a comment or document names resolves in the source.
  A defect worth fixing is worth the gate that catches its class.
- A subagent collects evidence read-only unless the task grants it more, and
  carries an explicit `model`. Synthesis, edits, commits and the final claim
  stay with the parent.
- A new source file written for this port -- C, header, assembly,
  Python, shell or Makefile -- carries `Copyright (c) <year> GizmoBSD`
  and the BSD 3-Clause conditions as NOTICE section 1 words them, with
  GizmoBSD as the holder (LICENSE is upstream's text and keeps its
  placeholder). Data files (.tsv, .json), Markdown and generated files
  do not carry it. A file dated a year that NOTICE and etc/COPYRIGHT do not yet
  name extends their GizmoBSD year range in the same commit. NOTICE
  section 1 names GizmoBSD files as a category, so the header is the grant a
  redistributor relies on rather than an invented attribution, and the
  global no-copyright-line rule yields to it here. The port files first
  dated 2026 under a DiscoBSD ISC notice carry the GizmoBSD header;
  `usr.bin/timeout/timeout.c` keeps its FreeBSD notice with the port's
  added line, and inherited upstream headers stay verbatim.
- The ledgers under sys/arch/rp2040/doc/research are retained evidence.
  audit-findings.md is a verbatim capture with its source SHA-256 in the
  header, so it records the tree as it stood at the commit it names.
  Corrections go to audit-response.md; the ledger stays as captured.
- The user's global instructions apply (emoji-free text, `--` not em dash,
  American English, POSIX sh with set -eu, ${PYTHON}, no local paths or
  secrets in commits, no AI attribution trailers).
