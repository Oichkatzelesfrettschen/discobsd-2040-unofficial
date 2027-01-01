# Bounded SUSv4 and SUSv5 contracts

This ledger separates normative requirements from installed names, source
symbols, linkage and exercised behavior. Issue 7 is POSIX.1-2017, the 2018
edition of the Single UNIX Specification Version 4. Issue 8 is POSIX.1-2024,
the publication boundary used here for Single UNIX Specification Version 5.
The Issue 7 base is `https://pubs.opengroup.org/onlinepubs/9699919799/`; the
Issue 8 base is `https://pubs.opengroup.org/onlinepubs/9799919799/`.

`sus-requirement-corpus.md`, `sus-requirement-corpus.json` and
`sus-requirement-entities.tsv` provide the full structural denominator behind
the selected rows below. The corpus covers 1,617 named Issue 7/Issue 8 Base
Definitions, System Interfaces and utility entities, decomposes each entity
into behavior facets and maps bounded DiscoBSD mechanisms without importing
standards prose or XINIM's Q35-specific closure state. A source page in that
corpus establishes membership only; the evidence and residual columns below
decide each selected DiscoBSD claim.

An unshaded row is a Base requirement. `XSI` names the XSI option. `UP` names
the User Portability Utilities option, and `vi` also requires
`POSIX2_CHAR_TERM`. `OB` marks an obsolescent interface in Issue 8. An option
mark limits the conformance claim; constrained RAM or storage does not remove
the requirement inside a selected option.

## Callable character-I/O contracts

ISO C17 7.1.4 and 7.21.7 require callable forms of `getc`, `putc`, `getchar`
and `putchar` alongside their optional macros. Issue 7 and Issue 8 XSH
`functions/getc.html`, `putc.html`, `getchar.html`, `putchar.html`, `fgetc.html`
and `fputc.html` retain the byte/EOF and standard-stream requirements.
The [bounded contract](callable-character-io-contracts.md) records exact
types, macro suppression, address-taking, all-byte conversion, EOF/error and
backend witnesses. `check-character-io-headers`, `check-libc-character-io`
and native archive omission controls own the separate evidence classes.
The six DPUCP rows stay partial/open: full POSIX errno, timestamp, signal and
concurrency facets retain independent deciding witnesses.

## Selected utility contracts

| Utility | Issue 7 clause and mark | Issue 8 clause and delta | DiscoBSD owner and evidence | Disposition |
| --- | --- | --- | --- | --- |
| `cut` | [XCU `cut`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/cut.html), Base, DESCRIPTION/OPTIONS | [XCU `cut`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cut.html), Base; Issue 8 changes `NLSPATH` wording | `usr.bin/cut`, `/usr/bin/cut` to textbox, `check-textbox-host` | Native C-locale cases exercise space, comma and tab selection, open ranges and invalid endpoints. The configured SD-root gate checks a trailing open range and the diagnostic and exit status for a zero endpoint through the installed applet. Whole-page option and locale coverage remains open. |
| `paste` | [XCU `paste`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/paste.html), Base | [XCU `paste`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/paste.html), Base; Issue 8 changes `NLSPATH` wording | `usr.bin/paste`, textbox, `check-textbox-host` | Installed with bounded behavior evidence. |
| `dirname` | [XCU `dirname`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/dirname.html), Base | [XCU `dirname`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dirname.html), Base; Issue 8 aligns DESCRIPTION with `dirname()` and encourages diagnostics for newline bytes in displayed pathnames | `usr.bin/dirname`, textbox, `check-textbox-host` | Installed; Issue 8 pathname and diagnostic delta remains unadmitted. |
| `nl` | [XCU `nl`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/nl.html), XSI, OPTIONS | [XCU `nl`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nl.html), XSI; no functional Issue 8 delta beyond `NLSPATH` wording | `usr.bin/nl`, textbox; the host gate covers the default mode | Partial. `getlinetype()` rejects the required `p<BRE>` selectors, and no POSIX regex provider is linked. |
| `wc` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/wc.html), Base | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/wc.html), retained entity | `usr.bin/wc`, utilbox, `check-textbox-host` | [C-locale counts and field order](#wc-and-cksum-on-rp2040) have host witnesses. Full operand and locale coverage stays open. |
| `cksum` | [XCU `cksum`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/cksum.html), Base | [XCU `cksum`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cksum.html), Base; Issue 8 adds pathname-output guidance | `usr.bin/cksum`, textbox, `check-textbox-host` | A [bitwise reference and length mutation](#wc-and-cksum-on-rp2040) cover byte content and length encoding. Pathname display and large streams stay open. |
| `expand`, `unexpand` | [XCU `expand`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/expand.html) and [`unexpand`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/unexpand.html), Base | [Issue 8 `expand`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/expand.html) and [`unexpand`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unexpand.html), Base; `NLSPATH` wording changes | matching sources, textbox, `check-textbox-host` | Installed with bounded behavior evidence. |
| `uuencode` | [XCU `uuencode`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/uuencode.html), Base | [XCU `uuencode`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uuencode.html), Base; Issue 8 clarifies the historical algorithm and operands | `usr.bin/uuencode`, textbox, `check-textbox-host` | Installed with bounded traditional and base64 cases. Issue 8 operand closure remains open. |
| `uudecode` | [XCU `uudecode`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/uudecode.html), Base | [XCU `uudecode`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uudecode.html), Base; Issue 8 requires `-o -` to mean standard output and strengthens newline-path guidance | `usr.bin/uudecode`, textbox, `check-textbox-host` | The recovery utility gate checks exact binary output, empty stderr and success for traditional input with `-o -`. Newline-path output remains a separate facet. |
| `vi` | [XCU `vi`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/vi.html), UP and `POSIX2_CHAR_TERM` | [XCU `vi`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/vi.html), same option marks; Issue 8 changes error consequences | `/usr/bin/vi` links to `usr.bin/stevie`; `check-stevie-host` | Name and bounded pty behavior only. The image omits `ex`, and the tree reports `USER_POSIX2_CHAR_TERM` as zero. |
| `printf` | [XCU `printf`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/printf.html), Base; `%b` and `\c` are required | [XCU `printf`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/printf.html), Base; Issue 8 adds numbered conversion specifications and refines `\c` under `%b` precision | `usr.bin/printf`, `/usr/bin/printf` to utilbox | Partial and open. The bounded C17 parser implements `%b`, immediate `\c`, decoded-byte precision, embedded NUL output, ordinary and numbered conversion reuse, signed and unsigned target-width integers, width and precision bounds, numeric-error accumulation, and output-failure status. Native, sanitizer, ILP32, and Cortex-M0+ gates exercise that subset. Closure requires an executable audit of every required XBD File Format Notation facet and utility-specific exception. Issue 8 permits omission of floating conversions and defines `%c` in bytes; positional `*m$` fields are an optional extension and mixed numbered-format behavior is unspecified. |
| `command` | [XCU `command`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/command.html), Base, DESCRIPTION | [XCU `command`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/command.html), Base; Issue 8 requires declaration-utility propagation and records the intrinsic requirement | `bin/sh` builtin, `check-posix-sh` on ILP32 | Command lookup, execution, error propagation and the null-builtin mutation have witnesses. Full declaration-utility semantics require separate evidence. |
| `getopts` | [XCU `getopts`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/getopts.html), Base, DESCRIPTION/EXIT STATUS | [XCU `getopts`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/getopts.html), Base; Issue 8 requires status one for end-of-options and greater than one for an error, and records the intrinsic requirement | `bin/sh` builtin, `check-posix-sh` on ILP32 | The gate exercises explicit arguments, clustered options, resets and end-of-options state. An incorrect OPTIND transition fails its mutation witness. |
| `sh` | [XCU `sh`](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/sh.html), Base, plus XCU chapter 2 | [XCU `sh`](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sh.html), Base; Issue 8 marks only the `-h` option `OB` and applies multiple command-language clarifications | `bin/sh`; `check-posix-sh` runs ILP32 and records passing and expected-failure cases | Partial. Each expected failure remains an open behavior row; a shell name does not imply language closure. |

## wc and cksum on RP2040

The selected manifest links `wc` to utilbox and `cksum` to textbox. Count
each packed owner once. These are bounded cases for the two XCU entities
in the retained Issue 8 index. A fresh audit of the Issue 8 pages remains open.

* `wc` selects each field once in line, word, byte order. In the single-byte
  locale `-m` shares the byte counter. Newlines count even inside empty lines.
  Space and the five ASCII control spaces end a word. NUL and high bytes
  are data. The reporting loop adds each file's counts to the totals and
  clears the counters for reuse. The host fixture checks separate, repeated
  and permuted options, an invalid suffix, `--`, empty input, a final word
  without a newline, multiple operands and continuation after open failure.
  A mutation sends every option to the byte field. The test requires the
  wrong eight-byte result for an input with one newline and two words.
  A lone `-` remains unsupported as a standard-input operand. Read errors
  can leave partial counts. Output failure, multibyte decoding and counts
  beyond target `unsigned long` remain open.
* `cksum` folds each byte into the high end of the 32-bit remainder and
  advances twice by four bits. The length enters least significant byte
  first through the same routine. The 16 entries occupy 64 bytes instead
  of 1,024. The kernel's reflected CRC has a different bit order and
  initialization. Its table cannot substitute here. The host oracle divides
  bit by bit, checks `123456789` against 930766865, and exercises lengths
  0, 1, 255, 256, 1023, 1024, 1025, 65535 and 65536 with cycling octets.
  Zeroing the length bytes must change the check value. The target uses
  32-bit `size_t`. Longer streams, explicit standard input, newline-bearing
  pathnames and I/O failures require separate evidence.

### Linked and packed costs

The baseline is `e22eebcbb`, the candidate parent is `49774484d`. The
intervening commits touch SwapRAM, tests and records. Both builds use
ARM GCC 16.2.0, Cortex-M0+, GNU17 and `-Os`. Values are bytes except the
last column, which counts filesystem blocks reported by `hsaout -s`.

| Owner | ELF text | Data | BSS | OMAGIC file | Packed file | Packed blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| utilbox | 54374 to 54354 | 581 to 577 | 9917 | 54989 to 54965 | 44902 to 44876 | 45 to 45 |
| textbox | 38641 to 37693 | 288 | 3202 | 38964 to 38016 | 31844 to 30754 | 33 to 32 |

The compiler-written assembly comparison also covers `wc`. With GCC 16.2.0
a separate named array put four bytes in `.rodata` after a 57-byte
`.rodata.str1.1`. The assembler concatenated the bytes while the comparison
expected word alignment between sections. A pointer to one literal keeps
the option string with the other literals and preserves the common base
for pointer subtraction. The general section alignment question stays open.

The measured static frames through the applet before libc calls sum to
64 bytes for the deepest `wc` reporting path and 1072 bytes for `cksum`
on both sides. The CRC helper has a zero-byte frame. Two table accesses
per byte replace one. Throughput, runtime stack peaks and whole-image
free blocks require independent measurement.

Reproduce in clean worktrees with `PYTHON` exported. The box rules rebuild
applets when the localized objects are absent. An existing localized object
can hide a source change.

```sh
set -eu
: "${PYTHON:?select the host interpreter}"
export PYTHON
bmake -j"$(sh tools/online-cpus.sh)" MACHINE=rp2040 logged-build
bmake MACHINE=rp2040 check-textbox-host check-cross-assembler
bmake MACHINE=rp2040 check-c17-source-denominator check-sus-discovery \
    check-sus-requirement-corpus check-dpucp-profile
tools/bin/rp2040/hsaout -s sbin/utilbox/utilbox sbin/textbox/textbox
arm-none-eabi-size usr.bin/wc/wc.o usr.bin/cksum/cksum.o
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for name in wc cksum; do
    arm-none-eabi-gcc -std=c17 -mcpu=cortex-m0plus -mthumb -Os \
        -Wall -Wextra -Werror -ffunction-sections -nostdinc \
        -Iinclude -Iusr.bin/textbox -fstack-usage \
        -c "usr.bin/$name/$name.c" -o "$work/$name.probe.o"
    cat "$work/$name.probe.su"
done
```

## Selected interface contracts

| Interface | Issue 7 and Issue 8 clause | Current interface | Required deciding evidence |
| --- | --- | --- | --- |
| `opendir()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/opendir.html), Base; [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/opendir.html) applies Austin Group Defect 368 and requires `FD_CLOEXEC` when `opendir()` associates a descriptor | The opened descriptor passes `fstat()`/`S_ISDIR`, receives `FD_CLOEXEC` through the existing `F_SETFD` syscall and reaches allocation only after admission. Every post-open failure closes once and restores errno; target `DIR` retains 1,040 bytes. | `check-dirent-contracts` executes native, optional ILP32, optional ASan/UBSan and five calibrated mutations; the cross gate pins layout and required imports. [libc-opendir-directory-cloexec.md](libc-opendir-directory-cloexec.md) records the syscall path, stack and linked costs. Atomic open-and-CLOEXEC and board execution remain separate boundaries. |
| `closedir()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/closedir.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/closedir.html), Base, return `int` and propagate failure | the public declaration returns `int`; the wrapper preserves the close result and errno through exactly-once stream release | Native, ILP32, sanitizer and Smaller C tests exercise the transition; four close mutations calibrate result, errno and ownership. See `libc-closedir-result-contract.md`. Physical-board execution stays open. |
| `scandir()`, `alphasort()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/scandir.html), first standardized in Issue 7; [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/scandir.html) carries no new normative delta | Typed public declarations, transactional result publication, selected-entry growth, compact self-describing records, complete failure cleanup and per-call typed sorting. `alphasort()` uses the fixed bytewise locale and preserves errno; the historical `struct direct` header and absent locale-aware `strcoll()` retain a bounded compatibility claim. | `check-scandir-contracts` executes native, ILP32, sanitizer and six calibrated mutation lanes; `check-scandir-contracts-cross` compiles the target and calibrates import inspection. [libc-scandir-allocation-contract.md](libc-scandir-allocation-contract.md) records resource accounts and residuals. |
| `strcasecmp()`, `strncasecmp()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/strcasecmp.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/strcasecmp.html), Base; the POSIX locale acts as lowercase conversion followed by byte comparison; Issue 8 requires unchanged `errno` on valid POSIX-locale input | Typed definitions fold ASCII uppercase letters, preserve high bytes and compare unsigned byte values without permanent storage. | The exhaustive 65,536-pair oracle passes under signed and unsigned char at native/ILP32/sanitized widths, including errno and NUL/count boundaries. Four mutations calibrate rejection. `libc-ascii-casefold-contract.md` records the intentional high-byte compatibility change and linked savings; board execution remains open. |
| `vscanf()`, `vfscanf()`, `vsscanf()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/vscanf.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/vscanf.html), Base | `include/stdio.h` declares all three interfaces; `scanf.o` implements them over `_doscan`, and `vsscanf()` shares the bounded string-stream constructor with `sscanf()` | `check-libc-scanf` executes all three paths at host width, ILP32 and under AddressSanitizer. The Smaller C `t18_stdio` fixture compiles, links and executes `vsscanf()` through the target archive. Board loading and execution remain a separate evidence class. |
| `getpgrp()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/getpgrp.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/getpgrp.html), Base, signature `pid_t getpgrp(void)` | `include/unistd.h` declares `pid_t getpgrp(void)`. Syscall 81 takes zero arguments and returns the calling process group without a failure path. | `check-libc-host-contracts` binds the function-pointer type and rejects an argument. `check-kernel` executes the current-process result while preserving poisoned argument storage, and `check-kernel-metadata` rejects an argument-bearing syscall 81. |
| `sysconf()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/sysconf.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sysconf.html), Base; Issue 8 adds selectors including `_SC_NPROCESSORS_CONF`, `_SC_NPROCESSORS_ONLN`, `_SC_DEVICE_CONTROL` and `_SC_NSIG` | `lib/libc/gen/sysconf.c` implements twelve explicitly named selectors: five inherited limits, the configured and online processor counts, signal count, software page size the unsupported Device Control option the symlink traversal limit and the per-real-UID process quota. | `check-libc-runtime-limits` executes every selected value, distinguishes an unsupported option from an invalid selector through `errno`, and rejects six focused mutations; the cross gate proves target compilation and the expected syscall and errno imports. The SD quota and the smaller flash profile have distinct runtime values. Every other required selector remains an explicit gap. |
| `confstr()` | [Issue 7 XSH](https://pubs.opengroup.org/onlinepubs/9699919799/functions/confstr.html) and [Issue 8 XSH](https://pubs.opengroup.org/onlinepubs/9799919799/functions/confstr.html), Base; Issue 8 advances `_V6_`/`_V7_` environment names to `_V7_`/`_V8_` | `lib/libc/gen/confstr.c` implements `_CS_PATH` only | `check-libc-runtime-limits` executes length, truncation, termination and unknown-selector behavior for `_CS_PATH`; the cross gate proves target compilation and the expected syscall and errno imports. Versioned environment strings remain absent. |

The scanner count bound uses `EOVERFLOW=82`. Both editions of
`<errno.h>` require distinct positive values for `EOVERFLOW` and `ERANGE`;
their permitted alias exceptions cover `EAGAIN`/`EWOULDBLOCK` and
`ENOTSUP`/`EOPNOTSUPP`. The local errno authority adds a distinct value and
regenerates `kernel_errmsg()` metadata; `check-kernel-metadata` binds both headers,
the master and generated output.

`funopen` and `radixsort` remain BSD extensions. Their source or declaration
state never counts toward a POSIX row, and their absence never counts as a
POSIX gap.

## Descriptor sets

The descriptor-set candidate binds `FD_ZERO`, `FD_SET`, `FD_CLR`, and
`FD_ISSET` to calibrated ARM qemu-user witnesses while keeping all four rows
partial and open. The user clearing macro owns its initialization without an
application-provided `<string.h>` declaration. The target's admitted descriptor
domain follows `OPEN_MAX`; standalone/reordered headers and Smaller C inputs
have separate compiler witnesses. Namespace and configurable-capacity review,
complete `select`/`pselect` semantics, resources, and physical-board execution
retain separate dispositions in
[`descriptor-set-initialization.md`](descriptor-set-initialization.md).

## Feature and limit reporting

The time.h, sys/select.h, sys/time.h, sys/types.h, and signal.h header rows
retain partial/open dispositions with the public-time-type compiler witness.
Canonical private owners preserve the existing narrow/wide/native layouts
and select/time linker aliases while supplying required complete structures
and scalar types. The
[`public-time-type-ownership.md`](public-time-type-ownership.md) record keeps
narrow timeval signedness, full visibility, clock APIs, and syscall behavior
separate from that compiler evidence.

`include/unistd.h` exposes `_SC_ARG_MAX`, `_SC_CLK_TCK`,
`_SC_NGROUPS_MAX`, `_SC_OPEN_MAX`, `_SC_JOB_CONTROL`,
`_SC_NPROCESSORS_CONF`, `_SC_NPROCESSORS_ONLN`, `_SC_NSIG`, `_SC_PAGESIZE`,
`_SC_DEVICE_CONTROL`, `_SC_SYMLOOP_MAX` and `_CS_PATH`. `check-libc-runtime-limits` binds those
selectors to `ARG_MAX=5120`, `CLK_TCK=60`, `NGROUPS_MAX=16`, `OPEN_MAX=30`,
job-control value one, one configured and online kernel processor, `NSIG=32`,
the 1,024-byte software page and `_POSIX_DEVICE_CONTROL=-1`, plus
`MAXSYMLINKS=8` and `_PATH_STDPATH`. The Device Control selector preserves `errno`; invalid
selectors set `EINVAL`. Six sysconf mutations calibrate those distinctions and
values. Two pathconf mutations exchange the mount formats and redirect an
invalid descriptor to a valid descriptor. The cross gate compiles the target objects and verifies their expected
syscall and errno imports.

The SD installation provides `/usr/bin/getconf` for the supported system
limits, processor counts, job and device control options, and default utility
search path. The flash manifest omits this executable. A negative option
value with unchanged zero errno prints `undefined`. An unrecognized operand
produces a diagnostic and fails. The path operand `NAME_MAX` queries the containing filesystem through
`statfs()`. The descriptor form `fpathconf()` uses `fstatfs()`. Both return
63 bytes on the native filesystem and 14 on a mount marked `MNT_V7`.
Failed lookups propagate their errno and unknown selectors set `EINVAL`.
`LINK_MAX` reports the unsigned native inode ceiling (65535) or the signed V7 ceiling (32767).
`PIPE_BUF` reports 4096 bytes. A pipe descriptor can answer the latter query through
`F_GETFD`, including when it has no pathname. The pipe inode lock covers admission
and the complete transfer of an atomic write. A nonblocking write of at most
4096 bytes either fits in full or returns `EAGAIN` without transferring a byte.
Larger requests can return a short count.
Other pathname variables, programming environments and the full Issue 8
variable inventory remain open.

`sysconf(_SC_CHILD_MAX)` reads the running kernel's `kern.child_max`.
The PICOCALC_SD configurations set 32 process slots and a quota of 25,
the Issue 8 minimum. The conventional RP2040 kernel with sixteen slots
reports 13. The calculation reserves process zero, init and the last slot
for privileged admission. Other users and swap consumption can exhaust
resources before an individual account reaches its configured quota.
Fork counts both live and unreaped processes against their real UID.
A privileged caller retains the BSD exemption.
The header defines neither `_POSIX_VERSION`, `_POSIX2_VERSION` nor
`_XOPEN_VERSION`.

The legacy `CTL_USER` compatibility path reports `USER_POSIX2_VERSION` and
all listed POSIX.2 option values as zero. The kernel reports
`KERN_JOB_CONTROL=1`, while `KERN_POSIX1` and `KERN_SAVED_IDS` remain zero.
Those values describe bounded implementation features and deliberately make
no edition-wide conformance claim. The shell's missing job-control utilities
remain separate behavior gaps even where the kernel process-group mechanism
exists.

The next interface PR must update this ledger when a positive or negative
oracle changes. The Issue 7 judgment stays recorded beside the Issue 8 delta;
an Issue 8 change never silently rewrites the earlier contract.
