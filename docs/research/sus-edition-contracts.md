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
| `basename` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/basename.html), Base. Leaf and proper suffix | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/basename.html), Base. Pathname display guidance | `usr.bin/basename`, utilbox, `check-textbox-host` | Empty, all slash, repeated separators and equal or longer suffixes. |
| `dirname` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/dirname.html), Base. Lexical parent | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dirname.html), Base. Description aligns with dirname() and adds pathname guidance | `usr.bin/dirname`, textbox, `check-textbox-host` | Repeated separators, long parents and interior double dots. |
| `comm` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/comm.html), Base. Three sorted columns | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/comm.html), Base. Unequal strings tied by collation require byte ordering | `usr.bin/comm`, textbox, `check-textbox-host` | All eight masks, duplicates, long records, prefixes, high bytes and either stdin position in the C locale. |
| `head` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/head.html), Base. Line counts | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/head.html), Base. Adds -c for byte counts and pathname guidance | `usr.bin/head`, utilbox, `check-textbox-host` | Default, -n, -c, historical numeric form, binary prefixes, long lines and multiple files. |
| `fold` | [Issue 7 XCU](https://pubs.opengroup.org/onlinepubs/9699919799/utilities/fold.html), Base. Column, byte and blank modes | [Issue 8 XCU](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/fold.html), Base. NLSPATH wording changes | `usr.bin/fold`, textbox, `check-textbox-host` | Byte and column transitions, last eligible blank, replay and bounded failure in single-byte mode. Locale and multibyte handling remain open. |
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

## Path components and text streams on RP2040

The utility contracts use the Issue 7 archive at XINIM
`3fe10dee69d657aef405cf62644a77aceee0f9fc` (the digest in
[sus-requirement-corpus.md](sus-requirement-corpus.md)) and the five Issue 8
[utility pages](https://github.com/Oichkatzelesfrettschen/feuerbird_exokernel/tree/86be5802be0f04141d0360c126812b225d7c9626/doc/standards/susv5-html/utilities).
The C code, host oracles and measured files live in this port.
The five DPUCP utility rows remain partial. The two libgen interface rows
retain their separate dispositions.

### Where the bytes go

The full build compiles each program under `usr.bin`. The rules in
`sbin/textbox/Makefile` and `sbin/utilbox/Makefile` rebuild each applet,
rename its entry point, localize its other definitions and link one libc
closure per box. Both dispatchers call the selected function once and
return its status. The full manifest packs each box and hard-links its
names. Count each packed file once across its installed names.

The local 2.11BSD tree at `0fe700318` carries the same backward suffix
walk in `usr.bin/basename.c`, fixed records and writable prefixes in
`usr.bin/comm.c`, and buffer counting in `ucb/head.c`. The 4.3BSD-Reno
sources under `usr.bin` separate visible columns in comm 5.5 and count
newlines in head 5.5. Reno still reads bounded chunks in comm and accepts
the historical numeric syntax in head. The port keeps the independent
column and newline decisions. The tests below supply the acceptance criteria.

* **Paths.** Both utilities scan the writable argument from its end. A
  cursor moves left only when it lies above the start. The final run of
  slashes, the leaf and its separating runs each have one boundary.
  `basename` compares a suffix of length S only when S is strictly less
  than the leaf length. `dirname` keeps interior `..` components without a
  filesystem lookup. Empty paths yield a dot and all slashes yield one
  slash. Neither applet needs a second pathname buffer. The library's
  `lib/libc/gen/dirname.c` can return NULL when the parent exceeds its
  static buffer. The old utility passed that result to puts. Replacing
  the utility operation leaves the public library ABI untouched.
* **Sorted streams.** The column for each record follows a three-way
  comparison. A negative result consumes the left input, a positive one
  consumes the right and equality consumes one of each. At EOF the other
  input wins until exhausted. The prefix length is the sum of visible
  columns preceding the selected column. Each step consumes at least one
  record, with at most N + M steps. Removing the record terminator before
  comparing is essential because tab sorts before newline. The C locale
  orders unsigned bytes (`lib/libc/arm/string/strcmp.S`, Thumb-1 LDRB).
  Each input retains a chain of fixed-size chunks for its current
  record and recycles the prefix on the next read. Allocation failure
  reaches a diagnostic even when the stream error bit stays clear.
* **Prefixes.** For head the remaining count decreases by one exactly
  when byte mode is active or the copied byte is a newline. The loop
  tests the budget before reading. The loop needs constant storage regardless of
  record length. File headings and read failures have independent
  state. The host tests distinguish a short binary prefix from a line
  and a 1,500-byte first line from a bufferful.
* **Folding.** The column transition resets on newline, counts ordinary
  bytes once and handles carriage return, saturating backspace and the
  next multiple of eight in display mode. A wrap recomputes the position
  from zero. Byte mode counts each control byte except newline as one.
  A positive signed-long width and unsigned-long column leave room for
  the largest tab step. The -s option defers only a suffix after a
  possible break, as detailed below.

For the ILP32 tab calculation, Z3 5.3.3 returns unsat for a step outside
1 through 8 or a nonmultiple of eight. The second query admits the
wraparound counterexample outside the signed width domain. This check
addresses arithmetic only. Feed the following to `z3 -in`.

```smt2
(set-logic QF_BV)
(declare-const col (_ BitVec 32))
(define-fun next () (_ BitVec 32) (bvand (bvadd col #x00000008) #xfffffff8))
(define-fun bad () Bool (or (bvule next col) (bvugt (bvsub next col) #x00000008) (distinct (bvand next #x00000007) #x00000000)))
(push)
(assert (bvule col #x7fffffff))
(assert bad)
(check-sat)
(pop)
(assert (= col #xfffffff8))
(assert bad)
(check-sat)
```

### Cost and falsifiers

The baseline is `ce93fa035`, with the documentation-only change through
`62020475a` leaving all five build inputs unchanged. ARM GCC 16.2.0,
Cortex-M0+, Thumb-1, GNU17, -Os and the full flash manifest give the
following matched measurements. All columns except blocks count bytes.

| Box | ELF text | Data | BSS | OMAGIC | Packed | Packed blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| textbox | 37693 to 37117 | 288 | 3202 to 2910 | 38016 to 37440 | 30754 to 30486 | 32 to 31 |
| utilbox | 54354 to 54538 | 577 to 573 | 9917 to 9906 | 54965 to 55145 | 44876 to 45021 | 45 to 45 |

Together the files shrink by 396 raw and 123 packed bytes. The textbox
payload crosses 30 times 1024 bytes, from 34 bytes above the boundary to
234 below it. The utilbox growth fits its existing allocation. Rebuilding
partition 1 with the same manifest and staging tree, changing only the two
boxes, raises free blocks from 228 to 229. The full flash build reports
228 unwritten sectors and one retained free-list block. These counters
answer different questions. The flash partition has a fixed extent.

The five individual object text sizes sum to 1884 bytes before and 2047
after. The linked text sum falls by 392 bytes. The dirname applet drops
its private eprintf and fshut objects and its libgen call, and fold uses
the strtol and byte I/O implementations shared with other applets.
Inspect imports with `arm-none-eabi-nm -A -u sbin/textbox/*.tool.o`.
The object sum misses the changes to support code and alignment. This is
the whole-program measurement question raised by De Sutter et al.,
*On the Side-Effects of Code Abstraction* (LCTES 2003), indexed in
`discobsd-2040-notes` at `5872ead85`, `research/de-sutter-publications.tsv`.
Throughput requires independent timing.

At the W80 milestone, the static applet frames before libc calls
fall from 1064 to 56 bytes in head and from 560 to 96 in comm. Basename
moves from 16 to 32 bytes, dirname stays at 16 and fold stays at 48.
Use the stack probe below with `basename dirname comm head fold`, GNU17 for
the original definitions and C17 for their replacements. This excludes
stdio frames, heap peaks and interrupt costs.

### Packed block thresholds for W21

The 33 pack entries of the full manifest at `e66fce6b3` give two files
within 64 bytes of the next lower data block count with this compiler.
For a positive packed length P, the reduction required to free a data
block is 1 + ((P - 1) mod 1024). This also gives 1024 at exact multiples.
The installed hard links determine which length matters.

| Packed file | Names from W21 | Packed bytes | Bytes to shed |
| --- | --- | ---: | ---: |
| /usr/bin/menu | | 9244 | 28 |
| /usr/libexec/getty | | 13341 | 29 |
| /sbin/adminbox | adminbox, timeout | 23922 | 370 |
| /bin/box | mv, cat | 27158 | 534 |
| /usr/bin/textbox | nl | 30486 | 790 |
| /usr/bin/utilbox | basename, more | 45021 | 989 |

After the full build, read the pack lines in `distrib/rp2040/_manifest`
and run `tools/bin/rp2040/hsaout -s` on each corresponding raw file
under `distrib/obj/destdir.rp2040`. The packed column gives P. Compare
the link and target lines for the listed names. Rebuild the partition
to verify a gain after any code change. The distances identify candidates.

### W82 baseline failure and storage boundaries in comm

At `7aea89031` the host test in `usr.bin/textbox/tests/run.sh` compiles the applet with
the port's getline and getdelim over a selective realloc refusal. For
two equal input lines of L data bytes each, capacity per record starts
at 128 and doubles until it holds L + 2 bytes including newline and NUL.
The test refuses each request in turn, including the initial request on
each side. A refusal must name the failing operand on standard error,
exit with status one and leave stdout empty on these single-line inputs.
Two controls permit every allocation. A reader that treats every failure
with a clear stream error bit as EOF silently succeeds on the first
refusal and fails the oracle. Host stdio keeps its own allocator.

A separate ILP32 experiment at `e66fce6b3` runs the same three sources with
the port's `lib/libc/gen/malloc.c` under qemu-i386. Rename malloc, realloc,
free and sbrk in the allocator object, bind only record reallocation and
release to it, and use a fresh 1024-byte-aligned arena for each process.
The sbrk double advances by the requested increment up to a 512 KiB
ceiling and returns the old break. Feed two separately opened copies of
one file containing L letters a and a newline to `comm -12`. Check the
exact output and read the break displacement at exit. This allocator
retains arena space when it frees a block.

| L per input | Two live record capacities in bytes | Arena displacement in bytes |
| ---: | ---: | ---: |
| 2,047 | 8,192 | 13,312 |
| 16,382 | 32,768 | 52,224 |
| 16,383 | 65,536 | 102,400 |
| 32,766 | 65,536 | 102,400 |
| 32,767 | 131,072 | 201,728 |

At the last step, the terminator forces both buffers to double. When
in-place growth fails, realloc holds the old block until the copy
completes. The break also includes headers, page rounding and free
space. Capping the arena at 196608 - 37117 - 288 - 2910 = 156293 bytes
leaves the 32,766 case intact and makes the 32,767 case report allocation
failure after 135,168 bytes of arena growth. The cap subtracts the ELF size
totals from the process window. See the overlay correction below. It still omits stacks,
arguments, stdio storage and loader alignment. This counterexample rules
out predicting fit from the live buffer sum. The cutoff on a running
RP2040 depends on layout and input history.

### W81 record storage and W21 installed costs

The comparison uses the full profile at `7aea89031` and the changes here
on `e9355b8dd`. Both boxes and getty match the corresponding files built on
`e6bfbd3c6` byte for byte. Menu also orders its input flush before its
completion prompt. Both builds
use ARM GCC 16.2.0, Thumb-1, Cortex-M0+, GNU17 and -Os. The ten newly
accepted C translation units, comm and fold also compile in C17 and GNU17
with -Wall -Wextra -Werror -Wstrict-prototypes -Wold-style-definition.
The pager retains its legacy profile outside the changed routines.

| Installed file | Raw bytes | Packed bytes | Packed blocks | Growth before another data block | OMAGIC BSS bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| /usr/bin/menu | 10624 to 10468 | 9244 to 9115 | 11 to 10 | 101 | 22352 to 22416 |
| /usr/libexec/getty | 16128 to 15952 | 13341 to 13271 | 15 to 14 | 41 | 3268 to 3272 |
| /usr/bin/textbox | 37440 to 36800 | 30486 to 29648 | 31 to 30 | 48 | 912 |
| /usr/bin/utilbox | 55145 to 55121 | 45021 to 44961 | 45 | 95 | 3199 |

The C17 stack probe below gives 80 + 16 to 72 + 32 bytes for comm
(main plus next), 48 to 64 for fold, 256 to 280 for menu main and 48
for getty main on both sides. The getname frame remains 32 bytes.
These are compiler frame estimates before library calls. The menu and
getty file savings coexist with small increases in zero-fill storage.

The four files save 996 raw and 1097 packed bytes. The flash image leaves
231 free sectors unwritten and retains one free-list chain block. They recover three
1 KiB filesystem blocks. For the paired experiment below replace precisely
these four raw files. The same manifest and stage yield 229 and 232 free
blocks. The last 48 bytes of margin in textbox matter to the third gain.
A different compiler or set of applets calls for another measurement.
Read BSS from the fourth little-endian 32-bit word of each a.out header.
The ELF size tool sums overlapping applet sections. For example, the
baseline textbox BSS sum of 2910 exceeds its loader value of 912. Retain
the old 156293-byte cap below as a reproducible stress input only.

**Record lifetime.** For L data bytes, the reader needs
max(1, ceil(L / 499)) chunks per present record. EOF takes zero chunks.
Every complete chunk holds 499 bytes and a NUL, so equal complete spans
permit a comparison of their successors. A missing successor sorts before
a present one. The reader reuses the preceding record's prefix and frees
its excess tail. A new chunk costs 504 bytes on ILP32 including its link.
The allocator adds one four-byte header. Two chunks and the terminal
word take 1020 of 1024 bytes. With 500 payload bytes plus a terminator,
alignment would push each request to 508 bytes and the pair plus overhead
to 1028. The one-byte change determines whether two fit in a fresh page.
The applet changes the allocation pattern locally and leaves libc intact.

Repeat the aligned experiment above with the current comm object using
`-Dmalloc=db_malloc -Dfree=db_free` and the same renamed allocator.
Host stdio stays separate. Check both the exact common record and status.

| Data bytes per side | Baseline arena | Chunk arena |
| ---: | ---: | ---: |
| 499 | 2048 | 1024 |
| 500 | 2048 | 2048 |
| 2047 | 13312 | 5120 |
| 16382 | 52224 | 33792 |
| 16383 | 102400 | 33792 |
| 32766 | 102400 | 67584 |
| 32767 or 32768 | 201728 | 67584 |
| 65535 | 399360 | 134144 |
| 79999 | 399360 | 163840 |

Under the fixed cap, the new reader handles both 65535-byte records and
fails at 79999 with an operand diagnostic, status one and empty stdout.
The 32767-byte case saves 134144 arena bytes. An initial break at a
different alignment, intervening allocations, the stack and stdio remain
independent variables. On the host, the suite refuses each of 416 chunk
requests across nine equal-record lengths, permits 18 controls, and catches
a reader that misreports refusal as EOF. A third-request refusal on twenty
short identical pairs checks prefix reuse. Separate runs compare 80 sorted
merges with GNU comm under LC_ALL=C, including all masks and high bytes.

The following probe runs in a checkout with the W82 commit available,
a 32-bit host C toolchain and qemu-i386. The cap comparison uses the
measured displacement of a separate successful process for each length.

<details>
<summary>Reproduce the ILP32 allocator comparison</summary>

```sh
#!/bin/sh
set -eu
: "${PYTHON:?select the host interpreter}"
d=$(mktemp -d)
trap 'rm -r "$d"' EXIT
cat > "$d/break.c" <<'EOF'
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
static size_t used;
static unsigned char *arena;
static void report(void) { fprintf(stderr, "break=%zu\n", used); }
void *test_sbrk(int n)
{
    if (!arena) {
        arena = aligned_alloc(1024, 524288);
        if (!arena || atexit(report))
            abort();
    }
    if (n < 0 || used + (size_t)n > strtoul(getenv("CAP"), NULL, 10)) {
        errno = ENOMEM;
        return (void *)-1;
    }
    used += n;
    return arena + used - n;
}
EOF
cc -m32 -std=gnu17 -Wall -Wextra -Werror -Dmalloc=db_malloc -Dfree=db_free \
    -Drealloc=db_realloc -Dsbrk=test_sbrk -c lib/libc/gen/malloc.c -o "$d/alloc.o"
cc -m32 -std=c17 -Wall -Wextra -Werror -Dmalloc=db_malloc -Dfree=db_free \
    -c usr.bin/comm/comm.c -o "$d/new.o"
git show 7aea89031:usr.bin/comm/comm.c > "$d/comm.c"
cat > "$d/old.c" <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#define getdelim db_getdelim
#define getline db_getline
#define realloc db_realloc
#define free db_free
void *db_realloc(void *, size_t);
void db_free(void *);
#include "lib/libc/stdio/getdelim.c"
#include "lib/libc/stdio/getline.c"
#include "comm.c"
EOF
cc -m32 -std=gnu17 -Wall -Wextra -Werror -I. "$d/old.c" "$d/alloc.o" "$d/break.c" -o "$d/old"
cc -m32 "$d/new.o" "$d/alloc.o" "$d/break.c" -o "$d/new"
"$PYTHON" - "$d" <<'PY'
from pathlib import Path
import os, subprocess, sys
d = Path(sys.argv[1])
for n in (499, 500, 2047, 16382, 16383, 32766, 32767, 32768, 65535, 79999):
    record = b"a" * n + b"\n"
    (d / "line").write_bytes(record)
    for version in ("old", "new"):
        for cap in (524288, 156293, 1024):
            r = subprocess.run(["qemu-i386", d / version, "-12", "line", "line"],
                               cwd=d, capture_output=True,
                               env=dict(os.environ, LC_ALL="C", CAP=str(cap)))
            diagnostic, marker, raw = r.stderr.partition(b"break=")
            if not marker or int(raw) > cap:
                sys.exit("missing or inconsistent break")
            if cap == 524288:
                demand = int(raw)
                print(n, version, demand)
            if demand <= cap:
                if r.returncode or diagnostic or r.stdout != record or int(raw) != demand:
                    sys.exit("unexpected result")
            elif r.returncode != 1 or r.stdout or not diagnostic.startswith(b"line:"):
                sys.exit("unreported exhaustion")
PY
```

</details>

**Folding.** A space or tab can go straight to output. A following
backspace or carriage return in column mode vetoes that break. The reader
then retains the earlier candidate. Otherwise the new candidate takes
over and its preceding bytes become final. On overflow, replay starts at
column zero. Each transition is monotone in the starting column, so the
retained suffix still fits. A carriage return can erase the entire column
advantage and force a second wrap before the incoming byte. The reader
replays each pending byte at most once.

A fixed column bound alone permits an arbitrarily long suffix of printing
bytes alternating with backspaces. The -s profile reserves 2048 bytes
independent of width and diagnoses a longer unresolved suffix with status
one. A word before the first blank streams directly. Previously emitted
output can precede a diagnostic. The whole-record oracle in
`usr.bin/textbox/tests/run.sh` checks 281208 combinations of records through
six bytes, widths and modes. It includes tabs in byte mode and at widths
of at least eight in column mode. Another 9000 seeded 100-byte records
exercise longer runs. A hard-wrap mutation and the 2048/2049 pair separate
blank selection from the storage limit.

**Adjacent applets.** Rev retains the complete byte record through getline,
reverses its data and preserves its terminator state. Its single growing
buffer remains subject to allocation failure. Expand and unexpand share a
strictly increasing tab-list parser. The shortest k-entry list contains
2k - 1 bytes, which bounds a single allocation before parsing. One stop
repeats. Beyond a finite list, expand substitutes one space and unexpand
preserves literal tabs. A single interior space at a stop waits for another
blank before it qualifies for conversion. Extra-stop mutations exercise
both directions. The host evidence covers single-byte input.

**Terminal programs.** Getty uses the sgtty code as the array index for
28 rates and retains literal codes through 15 and the B300 fallback.
The mapping oracle rejects a 9600-to-9601 mutation. Login storage includes
space for the terminator after sixteen characters. Menu executes the
scanned directory and leaf directly and passes paths as separate arguments
to ls and more. Its explicit shell prompt and configured commands retain
shell syntax. The host PTY exercises pipelines and signed paths with
spaces. Sending a key immediately after the prompt exposes a lost input
when mode restoration flushes it. Restoring raw mode before printing the
prompt passes 100 consecutive host PTY sessions. A separate fixture executes a scanned name containing spaces.

The pager passes the current file as the first positional parameter to the
interactive shell. Percent expansion produces the fixed expression
`"$1"`. A bounded temporary holds command history expansion until it fits.
The editor and shell calls each pass a terminated argument vector. The
recording executor checks the vector, escapes, history and overflow. A
trial build with the argument fix alone grows utilbox to 45083 packed
bytes, 27 above its boundary. Reusing printf and snprintf for the line
number and editor argument removes two recursive decimal conversions and
keeps the existing block count.

### Reproduction and next measurements

Use the build commands below in clean worktrees for each side. For the
paired filesystem experiment copy `distrib/obj/destdir.rp2040` into a
private stage and copy `distrib/rp2040/sdcard.img` for each run. Replace
the raw files from the chosen revision in that stage. Use both boxes for
the original comparison and include menu and getty for W21. Use the same generated
`distrib/rp2040/_manifest` for both runs.

```sh
set -eu
: "${PYTHON:?select the host interpreter}"
export PYTHON
bmake MACHINE=rp2040 logged-distribution
bmake -j"$(sh tools/online-cpus.sh)" MACHINE=rp2040 logged-flash
bmake MACHINE=rp2040 check-renode-picocalc-sd-system
: "${image:?private copy of the image}" "${stage:?private stage}"
tools/bin/rp2040/fsutil --new --partition=1 --inodes=128 \
    --manifest=distrib/rp2040/_manifest "$image" "$stage"
tools/bin/rp2040/fsutil -v --partition=1 "$image"
```

| Priority | Remaining question | Deciding test |
| --- | --- | --- |
| 1 | Does comm stay inside the process window when both records grow? | Measure heap and stack together on the target around the modeled jumps, vary record order and require a failing status with no false EOF on exhaustion. |
| 2 | How does fold handle input outside the selected profile? | Check target exhaustion with a 2049-byte pending suffix and a short display width using backspaces. Test multibyte and locale blank rules separately. |
| 3 | Which Issue 8 pathname displays require separate treatment? | Check newline-containing names, exact stderr, exit status and multi-file headings for basename, dirname, head, wc and cksum. Preserve the historical single-byte profile until locale witnesses exist. |
| 4 | Does early head termination leave a seekable descriptor correctly positioned? | Observe the inherited offset after one byte and one line, including read-ahead, repeated stdin and short reads. Check the target ILP32 conversion limits. |
| 5 | How do adjacent applets behave at their resource boundaries? | Measure rev exhaustion on a single growing record, and check backspace across explicit tab stops on target. |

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
