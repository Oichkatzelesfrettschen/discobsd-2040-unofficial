#!/bin/sh
# Host-side behavioral check for wc, head, basename, comm, fold and the sbase text tools imported under
# usr.bin (cut, paste, seq, dirname, nl, cksum, expand, unexpand,
# mkfifo, uuencode, uudecode). It builds each with the host cc against
# the same sources the rp2040 cross build uses -- libc interfaces use
# the host libc, while ereallocarray_host.c supplies the utility-only
# aborting wrapper on systems that already provide reallocarray -- and
# diffs each tool's output against the matching GNU coreutils or
# sharutils program for the same input. The rp2040 a.out itself needs
# the board (see STORAGE.md); this only proves the shared C logic.
set -eu

: "${PYTHON:?set PYTHON to the intended interpreter}"
export PYTHON
CC=${CC:-cc}

# The references are GNU's. On macOS Homebrew installs coreutils under
# g-prefixed names and keeps the unprefixed set in libexec/gnubin, so that
# directory goes ahead on PATH where it exists.
if command -v brew >/dev/null 2>&1; then
	gnubin=$(brew --prefix coreutils 2>/dev/null)/libexec/gnubin
	[ -d "$gnubin" ] && PATH=$gnubin:$PATH
fi
HERE=$(cd "$(dirname "$0")" && pwd)
TB="$HERE/.."
UB="$TB/.."
TOPSRC=$(cd "$UB/.." && pwd)
EXECUTION=$TOPSRC/tools/test_execution.py
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

CFLAGS="-D_DEFAULT_SOURCE -D_GNU_SOURCE -Wall -Wextra -Werror -I$TB -o"
fail=0

# Apple stdlib.h does not declare reallocarray(3). Calibrate that header
# condition with a direct undeclared call, then require the utility wrapper to
# compile against the same interface boundary.
mkdir "$WORK/stdlib-without-reallocarray"
cp "$TB/tests/stdlib-without-reallocarray.fixture" \
	"$WORK/stdlib-without-reallocarray/stdlib.h"
printf '%s\n' \
	'#include <stdlib.h>' \
	'void *reallocarray_probe(void *pointer, size_t count, size_t size)' \
	'{' \
	'        return reallocarray(pointer, count, size);' \
	'}' > "$WORK/reallocarray-undeclared.c"
if $CC -std=c17 -Wall -Wextra -Werror \
    -I"$WORK/stdlib-without-reallocarray" \
    -c "$WORK/reallocarray-undeclared.c" \
    -o "$WORK/reallocarray-undeclared.o" \
    2>"$WORK/reallocarray-undeclared.cc.log"; then
	echo "CALIBRATION FAIL: compiler accepted undeclared reallocarray"
	fail=1
elif grep -Eq 'implicit declaration|undeclared function' \
    "$WORK/reallocarray-undeclared.cc.log" \
    && grep -q 'reallocarray' "$WORK/reallocarray-undeclared.cc.log"; then
	echo "ok: missing reallocarray declaration rejected"
else
	echo "CALIBRATION FAIL: compiler rejected the fixture for another reason"
	cat "$WORK/reallocarray-undeclared.cc.log"
	fail=1
fi
if $CC -std=c17 -Wall -Wextra -Werror \
    -I"$WORK/stdlib-without-reallocarray" -I"$TB" \
    -c "$TB/ereallocarray.c" -o "$WORK/ereallocarray-header-contract.o" \
    2>"$WORK/ereallocarray-header-contract.cc.log" \
    && [ ! -s "$WORK/ereallocarray-header-contract.cc.log" ]; then
	echo "ok: ereallocarray declares its libc dependency"
else
	echo "BUILD FAIL: ereallocarray with host declaration absent"
	cat "$WORK/ereallocarray-header-contract.cc.log"
	fail=1
fi

# glibc carries reallocarray(3), so the host build takes only the existing
# host wrapper. macOS builds the utility wrapper and the libc implementation.
case $(uname -s) in
Darwin)	EREALLOCARRAY="ereallocarray.c ../../lib/libc/stdlib/reallocarray.c" ;;
*)	EREALLOCARRAY=tests/ereallocarray_host.c ;;
esac

# build name tool.c compat1.c compat2.c ...
# tool.c is looked up as usr.bin/<name>/<name>.c; every other argument
# is looked up in usr.bin/textbox/ (compat helpers) or, prefixed
# "tests/", in usr.bin/textbox/tests/ (host-only shims).
build() {
	name=$1; shift
	srcs="$UB/$name/$name.c"
	shift
	for f in "$@"; do srcs="$srcs $TB/$f"; done
	if ! $CC $CFLAGS "$WORK/$name" $srcs 2>"$WORK/$name.cc.log"; then
		echo "BUILD FAIL: $name"
		cat "$WORK/$name.cc.log"
		fail=1
		return 1
	fi
	if [ -s "$WORK/$name.cc.log" ]; then
		echo "BUILD WARNINGS: $name"
		cat "$WORK/$name.cc.log"
		fail=1
	fi
	return 0
}

check() {
	desc=$1; got=$2; want=$3
	if ! cmp -s "$got" "$want"; then
		echo "FAIL: $desc"
		diff -u "$want" "$got" | head -20 || true
		fail=1
	else
		echo "ok: $desc"
	fi
}

# Compile the pager's two command routines against a recording executor.
# Neither a terminal nor a host shell interprets the test operands.
cat > "$WORK/pager.c" <<'EOF'
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int shellp, no_intty, lastp, promptlen, fnum;
static char *fnames[] = { "file with spaces" };
static char *shell = "/bin/sh";
static jmp_buf failure;
static void error(const char *message) {
    if (strcmp(message, "Line too long"))
        abort();
    longjmp(failure, 1);
}
static void kill_line(void) {}
static void pr(const char *s) { (void)s; }
static void ttyin(char *buf, int len, int key) {
    (void)len;
    (void)key;
    strcpy(buf, "cat %");
}
static void execute(char *file, char *cmd, char **args) {
    if (promptlen || file != fnames[0] || cmd != shell || args[0] != shell ||
        strcmp(args[1], "-c") || strcmp(args[2], "cat \"$1\"") ||
        args[3] != shell || args[4] != file || args[5])
        abort();
}

int expand(char *, char *);
void do_shell(char *);
EOF
sed -n '/^char shell_line\[/p; /^do_shell(char \*filename)$/,/^}/p; /^expand(char \*outbuf, char \*inbuf)$/,/^}/p' \
    "$UB/more/more.c" | sed 's/^do_shell(/void do_shell(/;s/^expand(/int expand(/' >> "$WORK/pager.c"
cat >> "$WORK/pager.c" <<'EOF'
int main(void) {
    do_shell(fnames[0]);
    if (!expand(shell_line, "! \\% \\!") || strcmp(shell_line, "cat \"$1\" % !"))
        return 1;
    no_intty = 1;
    if (expand(shell_line, "%") || strcmp(shell_line, "%"))
        return 1;
    memset(shell_line, 'x', sizeof shell_line - 1);
    shell_line[sizeof shell_line - 1] = 0;
    if (!expand(shell_line, "!"))
        return 1;
    if (!setjmp(failure)) {
        expand(shell_line, "!x");
        return 1;
    }
    return strlen(shell_line) != sizeof shell_line - 1;
}
EOF
$CC -std=c17 -Wall -Wextra -Werror "$WORK/pager.c" -o "$WORK/pager"
"$WORK/pager" >/dev/null 2>&1
echo "ok: pager command vector, escapes, history and size boundary"

# --- line reading: the tree's own, since the tools above take the host libc's ---
# getline_test.c includes libc getdelim/getline over an allocator the test owns
# and pins ownership after a refused growth and the capacity policy at
# SSIZE_MAX + 1. The policy is a width fact, so the gate runs again at
# -m32 where the host cc can build it.
if $CC -std=gnu17 -Wall -Wextra -Werror -I"$TB" -o "$WORK/getline_test" \
    "$TB/tests/getline_test.c" 2>"$WORK/getline_test.cc.log" \
    && [ ! -s "$WORK/getline_test.cc.log" ]; then
	if "$WORK/getline_test"; then
		echo "ok: getline_test"
	else
		echo "FAIL: getline_test"
		fail=1
	fi
else
	echo "BUILD FAIL: getline_test"
	cat "$WORK/getline_test.cc.log"
	fail=1
fi
# Compiler variables include argument words, as in the compile commands above.
# shellcheck disable=SC2086
if [ "$(sh "$TOPSRC/tools/compiler-probe.sh" ilp32 $CC -m32)" = yes ]; then
	if $CC -m32 -std=gnu17 -Wall -Wextra -Werror -DHK_ILP32 -I"$TB" \
	    -o "$WORK/getline_test32" "$TB/tests/getline_test.c" \
	    2>"$WORK/getline_test32.cc.log" \
	    && [ ! -s "$WORK/getline_test32.cc.log" ]; then
		if "$PYTHON" "$EXECUTION" run textbox.getline.ilp32 -- "$WORK/getline_test32"; then
			echo "ok: getline_test at -m32"
		else
			echo "FAIL: getline_test at -m32"
			fail=1
		fi
	else
		echo "BUILD FAIL: getline_test at -m32"
		cat "$WORK/getline_test32.cc.log"
		fail=1
	fi
else
	"$PYTHON" "$EXECUTION" skip textbox.getline.ilp32 \
	    "$CC cannot compile and execute ILP32 binaries"
fi

# --- cut ---
build cut cut.c eprintf.c fshut.c unescape.c rune.c \
	$EREALLOCARRAY
printf 'a:b:c\nd:e:f\n' > "$WORK/cut.in"
"$WORK/cut" -d: -f2 "$WORK/cut.in" > "$WORK/cut.got"
cut -d: -f2 "$WORK/cut.in" > "$WORK/cut.want"
check "cut -d: -f2" "$WORK/cut.got" "$WORK/cut.want"
"$WORK/cut" -c1-3 "$WORK/cut.in" > "$WORK/cut.got2"
cut -c1-3 "$WORK/cut.in" > "$WORK/cut.want2"
check "cut -c1-3" "$WORK/cut.got2" "$WORK/cut.want2"

# Issue 8 XCU cut accepts blank-separated selection lists in each mode.
tab_list=$(printf '1\t3')
printf 'ac\n' > "$WORK/cut.selected"
for option in b c; do
	for list in "$tab_list" '1 3' '1,3'; do
		printf 'abc\n' | "$WORK/cut" "-$option" "$list" > "$WORK/cut.actual"
		check "cut -$option selection" "$WORK/cut.actual" "$WORK/cut.selected"
	done
done
printf 'a:c\n' > "$WORK/cut.fields"
printf 'a:b:c\n' | "$WORK/cut" -d: -f "$tab_list" > "$WORK/cut.actual"
check "cut tab-separated field list" "$WORK/cut.actual" "$WORK/cut.fields"
for list in '1,,3' '-' '2-0' '2--1' '-0' '+2' '3-2' '9999999999999999999999999999'; do
	if "$WORK/cut" -b "$list" < /dev/null > "$WORK/cut.actual" 2> "$WORK/cut.err"; then
		echo "FAIL cut accepts invalid list $list"
		exit 1
	fi
	test -s "$WORK/cut.err" && test ! -s "$WORK/cut.actual" || exit 1
done
printf 'abde\n' > "$WORK/cut.edges"
printf 'abcde\n' | "$WORK/cut" -b '4-,-2' > "$WORK/cut.actual"
check "cut open ranges in reverse order" "$WORK/cut.actual" "$WORK/cut.edges"

printf 'a::c\na\n' > "$WORK/cut.fields"
printf 'a::b::c\na::b\n' | "$WORK/cut" -d:: -f1,3 > "$WORK/cut.actual"
check "cut bounds multi-byte field separators" "$WORK/cut.actual" "$WORK/cut.fields"

# --- paste ---
build paste paste.c eprintf.c fshut.c unescape.c rune.c \
	$EREALLOCARRAY
printf '1\n2\n3\n' > "$WORK/paste.a"
printf 'x\ny\nz\n' > "$WORK/paste.b"
"$WORK/paste" -d, "$WORK/paste.a" "$WORK/paste.b" > "$WORK/paste.got"
paste -d, "$WORK/paste.a" "$WORK/paste.b" > "$WORK/paste.want"
check "paste -d," "$WORK/paste.got" "$WORK/paste.want"

# --- seq (integer-only; GNU seq's float path is out of scope here) ---
build seq seq.c eprintf.c fshut.c strtonum.c
"$WORK/seq" 1 10 > "$WORK/seq.got"
seq 1 10 > "$WORK/seq.want"
check "seq 1 10" "$WORK/seq.got" "$WORK/seq.want"
"$WORK/seq" 5 2 20 > "$WORK/seq.got2"
seq 5 2 20 > "$WORK/seq.want2"
check "seq 5 2 20" "$WORK/seq.got2" "$WORK/seq.want2"
"$WORK/seq" -s, 1 5 > "$WORK/seq.got3"
seq -s, 1 5 > "$WORK/seq.want3"
check "seq -s, 1 5" "$WORK/seq.got3" "$WORK/seq.want3"
"$WORK/seq" -w 8 12 > "$WORK/seq.got4"
seq -w 8 12 > "$WORK/seq.want4"
check "seq -w 8 12" "$WORK/seq.got4" "$WORK/seq.want4"

# --- nl ---
build nl nl.c eprintf.c ealloc.c fshut.c strtonum.c unescape.c rune.c
printf 'one\ntwo\n\nthree\n' > "$WORK/nl.in"
"$WORK/nl" "$WORK/nl.in" > "$WORK/nl.got"
nl "$WORK/nl.in" > "$WORK/nl.want"
check "nl" "$WORK/nl.got" "$WORK/nl.want"

# Exercise the source shared by each standalone and its multicall owner.
saved_flags=$CFLAGS
CFLAGS="-std=c17 $CFLAGS"
# Each altered source must compile, run successfully and emit its specific
# wrong answer. This distinguishes a rejected change from a broken build.
for name in basename dirname comm head fold; do
    build "$name" "$name.c"
    case $name in
    basename) edit='s/len < (size_t)/len <= (size_t)/' ;;
    dirname)  edit="s/while (end > path \\&\\& end\\[-1\\] != '\\/')/if (end > path \\&\\& end[-1] != '\\/')/" ;;
    comm)     edit='s/i < column/i + 1 < column/' ;;
    head)     edit='s/bytes || c ==/c ==/' ;;
    fold)     edit='s/col > width/col >= width/' ;;
    esac
    sed "$edit" "$UB/$name/$name.c" > "$WORK/$name-bad.c"
    $CC $CFLAGS "$WORK/$name-bad" "$WORK/$name-bad.c"
done
# Only the tree's record buffers receive the injected failure. Host stdio
# and diagnostic formatting keep their own allocators.
cat > "$WORK/comm-reader.c" <<'EOF'
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static void *
record_alloc(size_t size)
{
    static unsigned calls;
    const char *fail = getenv("FAIL_RECORD_ALLOC");
    if (size > 512)
        abort();
    if (fail && ++calls == strtoul(fail, NULL, 10)) {
        errno = ENOMEM;
        return NULL;
    }
    return malloc(size);
}

#define malloc record_alloc
#include "comm.c"
EOF
sed 's/goto error;/goto false_eof;/;s/^error:$/false_eof: if (!ferror(in->file)) return;/' \
    "$UB/comm/comm.c" > "$WORK/comm-eof.c"
sed 's/"comm.c"/"comm-eof.c"/' "$WORK/comm-reader.c" > "$WORK/comm-false-eof.c"
for reader in comm-reader comm-false-eof; do
    $CC -I"$UB/comm" $CFLAGS "$WORK/$reader" "$WORK/$reader.c"
done
build rev rev.c
sed 's/spaces = 1;/spaces = 0;/' "$UB/fold/fold.c" > "$WORK/fold-hard.c"
$CC $CFLAGS "$WORK/fold-hard" "$WORK/fold-hard.c"
build wc wc.c
build cksum cksum.c eprintf.c fshut.c
CFLAGS=$saved_flags

# Change one operation in each applet. A compile failure or a crash cannot
# stand in for producing the wrong counts or checksum.
sed 's/fields\[opt - options\] = 1;/fields[BYTES] = 1;/' \
    "$UB/wc/wc.c" > "$WORK/wc-bad.c"
sed 's/crcbyte(ck, (unsigned char)i)/crcbyte(ck, 0)/' \
    "$UB/cksum/cksum.c" > "$WORK/cksum-bad.c"
$CC -std=c17 -Wall -Wextra -Werror "$WORK/wc-bad.c" -o "$WORK/wc-bad"
$CC -std=c17 -Wall -Wextra -Werror -D_DEFAULT_SOURCE -D_GNU_SOURCE -I"$TB" \
    "$WORK/cksum-bad.c" "$TB/eprintf.c" "$TB/fshut.c" -o "$WORK/cksum-bad"

"$PYTHON" - "$WORK" <<'PY'
from itertools import product
from pathlib import Path
import os
import subprocess
import sys

work = Path(sys.argv[1]).resolve()


def run(tool, data, *args, error=False):
    result = subprocess.run([work / tool, *args], input=data, cwd=work,
                            capture_output=True, check=False)
    if result.returncode != int(error) or bool(result.stderr) != error:
        raise SystemExit(f"{tool} {args}: status {result.returncode}, {result.stderr!r}")
    return result.stdout


def expect(actual, expected):
    if actual != expected:
        raise SystemExit(f"expected {expected!r}, got {actual!r}")


# Component boundaries, proper suffixes and the single-root choice for //.
long = b"x" * 1500
for path, parent, leaf in (
    (b"", b".", b"."), (b"//", b"/", b"/"), (b"////", b"/", b"/"),
    (b"/a//", b"/", b"a"), (b"a", b".", b"a"),
    (b"a/../b//c/", b"a/../b", b"c"), (b"-x/y", b"-x", b"y"),
    (b"//a///bc", b"//a", b"bc"), (long + b"/" + long, long, long),
):
    expect(run("dirname", b"", "--", path), parent + b"\n")
    expect(run("basename", b"", "--", path), leaf + b"\n")
for suffix, result in ((".c", "ab"), ("ab.c", "ab.c"), ("cab.c", "ab.c"),
                       ("", "ab.c"), ("*.c", "ab.c")):
    expect(run("basename", b"", "/x/ab.c//", suffix), result.encode() + b"\n")
expect(run("basename-bad", b"", "ab.c", "ab.c"), b"\n")
expect(run("dirname-bad", b"", "a/bc"), b"a/b\n")
for tool, args in (("dirname", ("a", "b")), ("basename", ("a", "b", "c"))):
    expect(run(tool, b"", error=True), b"")
    expect(run(tool, b"", *args, error=True), b"")

# The labels describe a fixed sorted merge independently of the applet.
left = b"\na\na\n" + long + b"\nz\n\xfe\n"
right = b"a\na\t\nb\n" + long + b"\n\xff\n"
(work / "left").write_bytes(left)
(work / "right").write_bytes(right)
rows = [(1, b""), (3, b"a"), (1, b"a"), (2, b"a\t"), (2, b"b"),
        (3, long), (1, b"z"), (1, b"\xfe"), (2, b"\xff")]
for mask in range(8):
    visible = [i for i in (1, 2, 3) if not mask & (1 << (i - 1))]
    flags = ["-" + str(i) for i in (1, 2, 3) if i not in visible]
    want = b"".join(b"\t" * visible.index(i) + line + b"\n"
                    for i, line in rows if i in visible)
    expect(run("comm", left, *flags, "--", "-", "right"), want)
    expect(run("comm", right, *flags, "left", "-"), want)
expect(run("comm", b"", "-223", "left", "-"), left)
expect(run("comm", b"tail", "-13", "-", "right"), right)
expect(run("comm-bad", left, "-", "left"), b"".join(
    b"\t" + line + b"\n" for line in left.splitlines()))
for args in (("--bogus", "left", "right"), ("-4", "left", "right"), ("missing", "right"), ("left",),
             ("left", "right", "extra")):
    expect(run("comm", b"", *args, error=True), b"")

# Empty lines still have a chunk. A full final chunk holds the NUL.
for length in (0, 498, 499, 500, 998, 999, 32766, 32767, 32768):
    line = b"a" * length + b"\n"
    for key in ("L", "R"):
        (work / key).write_bytes(line)
    calls = max(1, (length + 498) // 499)
    for failure in range(2 * calls + 2):
        result = subprocess.run([work / "comm-reader", "-12", "L", "R"], cwd=work,
                                env=dict(os.environ, FAIL_RECORD_ALLOC=str(failure)),
                                capture_output=True, check=False)
        if 1 <= failure <= 2 * calls:
            name = b"L: " if failure <= calls else b"R: "
            if not result.stderr.startswith(name):
                raise SystemExit(f"comm length {length}, allocation {failure}: {result.stderr!r}")
            expect((result.returncode, result.stdout), (1, b""))
        else:
            expect((result.returncode, result.stdout, result.stderr), (0, line, b""))
bad = subprocess.run([work / "comm-false-eof", "-12", "L", "R"], cwd=work,
                     env=dict(os.environ, FAIL_RECORD_ALLOC="1"), capture_output=True)
expect((bad.returncode, bad.stdout, bad.stderr), (0, b"", b""))
for n in (498, 499, 500, 998, 999):
    x = b"a" * n
    (work / "R").write_bytes(x + b"\t\n" + x + b"\xff\n")
    expect(run("comm", x + b"\n" + x + b"\x80\n", "-", "R"),
           x + b"\n\t" + x + b"\t\n" + x + b"\x80\n\t" + x + b"\xff\n")
# Equal records reuse chunks. A third request here would be rejected.
for key in ("L", "R"):
    (work / key).write_bytes(b"ab\n" * 20)
reused = subprocess.run([work / "comm-reader", "-12", "L", "R"], cwd=work,
                        env=dict(os.environ, FAIL_RECORD_ALLOC="3"), capture_output=True)
expect((reused.returncode, reused.stdout, reused.stderr), (0, b"ab\n" * 20, b""))
print("ok: comm rejects allocation failures on both inputs, false EOF mutation detected")

binary = b"a\x00\xff\nb\n"
expect(run("head", binary, "-c", "3"), binary[:3])
expect(run("head", binary, "-c99"), binary)
expect(run("head-bad", binary, "-c1"), binary[:4])
expect(run("head", b"x\n" * 12), b"x\n" * 10)
for args in (("-n", "1"), ("-1",), ("-n1", "--", "-")):
    expect(run("head", long + b"\ntail", *args), long + b"\n")
expect(run("head", b"", "-n1", "left", "right"),
       b"==> left <==\n\n\n==> right <==\na\n")
expect(run("head", b"", "-n1", "missing", "right", error=True),
       b"==> right <==\na\n")
expect(run("fold", b"abcd", "-w", "3"), b"abc\nd")
expect(run("fold-bad", b"abcd", "-w", "3"), b"ab\ncd")
expect(run("fold", b"ab\bc\rdx\n", "-2"), b"ab\bc\rdx\n")
expect(run("fold", b"12345678\tx", "-w8"), b"12345678\n\t\nx")
expect(run("fold", b"a\tb\rc\bd\n", "-bw2"), b"a\t\nb\r\nc\b\nd\n")
expect(run("fold", b"ab cd ef", "-sw5"), b"ab \ncd ef")
expect(run("fold-hard", b"ab cd ef", "-sw5"), b"ab cd\n ef")
expect(run("fold", b"ab cd ef", "-s", "-w", "5"), b"ab \ncd ef")
expect(run("fold", b"a \bxyz", "-sw3"), b"a \bxy\nz")
expect(run("fold", b"a x\rxyzw", "-sw3"), b"a \nx\rxyz\nw")
expect(run("fold", b"a b \bcde", "-sw5"), b"a \nb \bcde")
expect(run("fold", b"a\tbcd", "-sw9"), b"a\t\nbcd")
expect(run("fold", b"a \bx", "-bsw3"), b"a \n\bx")
expect(run("fold", b"x " + b"y" * 2048, "-sw2050"), b"x " + b"y" * 2048)
expect(run("fold", b"x " + b"y" * 2049, "-sw2051", error=True), b"x ")
expect(run("fold", b"x" * 10000, "-sw2147483647"), b"x" * 10000)
expect(run("rev", long + b"z\n\nab\x00cd"), b"z" + long[::-1] + b"\n\ndc\x00ba")

# Re-scan each whole line for the latest legal cut, independently of the
# applet's pending suffix. Column mode requires room for an initial tab.
def greedy(line, width, byte_mode):
    out = bytearray()
    while line:
        col = cut = 0
        for i, c in enumerate(line):
            if byte_mode:
                col += 1
            elif c == 8:
                col = max(0, col - 1)
            elif c == 13:
                col = 0
            elif c == 9:
                col = (col // 8 + 1) * 8
            else:
                col += 1
            if col > width:
                break
            if c in (9, 32) and (byte_mode or line[i+1:i+2] not in (b"\b", b"\r")):
                cut = i + 1
        else:
            out.extend(line)
            break
        cut = cut or i
        if not cut:
            raise SystemExit("fold oracle requires one character to fit")
        out.extend(line[:cut])
        out.append(10)
        line = line[cut:]
    return bytes(out)


for byte_mode in (False, True):
    for width in (1, 2, 3, 4, 5, 8, 9, 10, 16):
        alphabet = b" a\r\b" + (b"\t" if byte_mode or width >= 8 else b"")
        lines = [bytes(t) for n in range(7) for t in product(alphabet, repeat=n)]
        data = b"\n".join(lines) + b"\n"
        want = b"".join(greedy(line, width, byte_mode) + b"\n" for line in lines)
        expect(run("fold", data, "-bsw" if byte_mode else "-sw", str(width)), want)

for tool, opt in (("head", "-n"), ("head", "-c"), ("fold", "-w")):
    for args in ((opt,), (opt, "9x"), (opt, "-1"), (opt, "9" * 40), ("-z",)):
        expect(run(tool, b"x\n", *args, error=True), b"")
expect(run("fold", b"x", "-w0", error=True), b"")
# A pipe with no reader can terminate by signal. Use a read-only descriptor
# to require a diagnostic and a normal failure return even for buffered I/O.
with (work / "left").open("rb") as sink:
    for tool, args in (("basename", ["a"]), ("dirname", ["a"]), ("head", []),
                       ("comm", ["left", "right"]), ("fold", ["-s"]), ("rev", [])):
        result = subprocess.run([work / tool, *args], cwd=work, input=b"x\n",
                                stdout=sink, stderr=subprocess.PIPE, check=False)
        if result.returncode != 1 or not result.stderr:
            raise SystemExit(f"{tool}: output failure went undetected")
print("ok: path components, comm columns, head units, fold widths and seven mutations")


data = b"one two\n"
expect(run("wc", b""), b"0 0 0\n")
expect(run("wc", b" a\tb\nc\vd\fe\rf\x00\xff"), b"1 6 14\n")
expect(run("wc", data, "-w", "-ll"), b"1 2\n")
expect(run("wc-bad", data, "-w", "-ll"), b"8\n")
expect(run("wc", data, "-m"), b"8\n")
expect(run("wc", data, "-clw"), b"1 2 8\n")
expect(run("wc", data, "-wz", error=True), b"")
(work / "-first").write_bytes(data)
(work / "second").write_bytes(b"tail")
expect(run("wc", b"", "--", "-first", "second"),
       b"1 2 8 -first\n0 1 4 second\n1 3 12 total\n")
expect(run("wc", b"", "-c", "missing", "second", error=True),
       b"4 second\n4 total\n")

# The reference advances one bit at a time with the full polynomial.
def checksum(data):
    n = len(data)
    crc = 0
    for byte in data + n.to_bytes((n.bit_length() + 7) // 8, "little"):
        crc ^= byte << 24
        for _ in range(8):
            crc = (crc << 1) ^ (0x104c11db7 if crc & 0x80000000 else 0)
    return f"{crc ^ 0xffffffff} {n}\n".encode()


expect(checksum(b"123456789"), b"930766865 9\n")
expect(run("cksum", b"123456789"), b"930766865 9\n")
expect(run("cksum-bad", b"123456789"), b"364089374 9\n")
for n in (0, 1, 255, 256, 1023, 1024, 1025, 65535, 65536):
    data = (bytes(range(256)) * 256)[:n]
    expect(run("cksum", data), checksum(data))
expect(run("cksum", b"", "--", "-first", "second"),
       b"1631144841 8 -first\n" + checksum(b"tail").rstrip() + b" second\n")
print("ok: wc fields, totals and failures, cksum bit reference and length, two mutations")
PY

head -c 4096 /dev/urandom > "$WORK/cksum.in"
"$WORK/cksum" "$WORK/cksum.in" | cut -d' ' -f1,2 > "$WORK/cksum.got"
cksum "$WORK/cksum.in" | cut -d' ' -f1,2 > "$WORK/cksum.want"
check "cksum" "$WORK/cksum.got" "$WORK/cksum.want"

# --- expand / unexpand ---
build expand expand.c eprintf.c ealloc.c fshut.c strtonum.c rune.c \
	$EREALLOCARRAY
printf 'a\tb\tc\n\td\n' > "$WORK/tabs.in"
"$WORK/expand" "$WORK/tabs.in" > "$WORK/expand.got"
expand "$WORK/tabs.in" > "$WORK/expand.want"
check "expand" "$WORK/expand.got" "$WORK/expand.want"

build unexpand unexpand.c eprintf.c ealloc.c fshut.c strtonum.c rune.c \
	$EREALLOCARRAY
"$WORK/expand" "$WORK/tabs.in" | "$WORK/unexpand" -a > "$WORK/unexpand.got"
expand "$WORK/tabs.in" | unexpand -a > "$WORK/unexpand.want"
check "unexpand -a" "$WORK/unexpand.got" "$WORK/unexpand.want"

# Explicit stops end at column five. Remaining input tabs expand by
# one column, and unexpand retains literal tabs past the final stop.
for tool in expand unexpand; do
    for stops in 0 3,2 2,2 1,,2 1, 99x; do
        if "$WORK/$tool" -t "$stops" </dev/null >"$WORK/out" 2>"$WORK/err" ||
            [ ! -s "$WORK/err" ]; then
            echo "FAIL: $tool accepted $stops or omitted the diagnostic"
            exit 1
        fi
    done
done
printf 'a\tb\tc\td\n' | "$WORK/expand" -t '2,5' >"$WORK/out"
printf 'a b  c d\n' >"$WORK/want"
check "expand past explicit stops" "$WORK/out" "$WORK/want"
printf '     x  \t  y\n' | "$WORK/unexpand" -t "$(printf '2\t5')" >"$WORK/out"
printf '\t\tx  \t  y\n' >"$WORK/want"
check "unexpand past explicit stops" "$WORK/out" "$WORK/want"

printf 'abc x\nabc  x\nabc     x\nabc ' | "$WORK/unexpand" -t 4 >"$WORK/out"
printf 'abc x\nabc\t x\nabc\t\tx\nabc ' >"$WORK/want"
check "unexpand one column before a stop" "$WORK/out" "$WORK/want"

# An extra two-column step past the last stop changes both conversions.
sed 's/i == tablistlen ? 1 :/i == tablistlen ? 2 :/' \
    "$UB/expand/expand.c" > "$WORK/expand-bad.c"
sed '/^distance(size_t col)/,/^}/s/return 0;/return 2;/' \
    "$UB/unexpand/unexpand.c" > "$WORK/unexpand-bad.c"
for tool in expand unexpand; do
    $CC -std=c17 $CFLAGS "$WORK/$tool-bad" "$WORK/$tool-bad.c" \
        "$TB/eprintf.c" "$TB/fshut.c" "$TB/strtonum.c" "$TB/rune.c"
done
printf 'a\tb\tc\td\n' | "$WORK/expand-bad" -t 2,5 >"$WORK/out"
printf 'a b  c  d\n' >"$WORK/want"
check "expand extra-column mutation" "$WORK/out" "$WORK/want"
printf '     x  \t  y\n' | "$WORK/unexpand-bad" -t 2,5 >"$WORK/out"
printf '\t\tx\t\t\ty\n' >"$WORK/want"
check "unexpand extra-stop mutation" "$WORK/out" "$WORK/want"

# --- mkfifo (not shipped in the box; built and probed for completeness) ---
build mkfifo mkfifo.c eprintf.c mode.c
"$WORK/mkfifo" "$WORK/fifo.test"
if [ -p "$WORK/fifo.test" ]; then
	echo "ok: mkfifo creates a FIFO-typed node"
else
	echo "FAIL: mkfifo did not create a FIFO node"
	fail=1
fi
rm -f "$WORK/fifo.test"

# --- uuencode / uudecode round trip on a binary file ---
build uuencode uuencode.c eprintf.c fshut.c
build uudecode uudecode.c eprintf.c fshut.c mode.c
head -c 8192 /dev/urandom > "$WORK/bin.orig"
"$WORK/uuencode" "$WORK/bin.orig" bin.orig > "$WORK/bin.uu"
( cd "$WORK" && "$WORK/uudecode" -o bin.out < bin.uu )
check "uuencode/uudecode traditional round trip" "$WORK/bin.out" "$WORK/bin.orig"

"$WORK/uuencode" -m "$WORK/bin.orig" bin.orig > "$WORK/bin.b64.uu"
( cd "$WORK" && "$WORK/uudecode" -o bin.b64.out < bin.b64.uu )
check "uuencode -m/uudecode base64 round trip" "$WORK/bin.b64.out" "$WORK/bin.orig"

# Cross-check against sharutils' uuencode/uudecode where installed,
# both the traditional and the -m base64 encoding in both directions:
# uudecode is the highest-priority tool because the console is how
# binaries reach the board, so what matters most is that our uudecode
# reads what a host's uuencode -m actually writes, not just what our
# own uuencode writes.
if command -v uuencode >/dev/null 2>&1 && command -v uudecode >/dev/null 2>&1; then
	uuencode "$WORK/bin.orig" bin.orig > "$WORK/bin.sys.uu"
	check "uuencode output matches system uuencode" "$WORK/bin.uu" "$WORK/bin.sys.uu"
	( cd "$WORK" && uudecode -o bin.sys.out < bin.uu )
	check "system uudecode reads our uuencode output" "$WORK/bin.sys.out" "$WORK/bin.orig"

	# The base64 payload is compared with the line breaks removed: RFC
	# 2045 allows any wrap up to 76 columns, sharutils and this uuencode
	# break at 60 and BSD's at 76, and every decoder reads both.
	uuencode -m "$WORK/bin.orig" bin.orig > "$WORK/bin.sys.b64.uu"
	tr -d '\n' < "$WORK/bin.b64.uu" > "$WORK/bin.b64.joined"
	tr -d '\n' < "$WORK/bin.sys.b64.uu" > "$WORK/bin.sys.b64.joined"
	check "uuencode -m payload matches system uuencode -m" \
		"$WORK/bin.b64.joined" "$WORK/bin.sys.b64.joined"
	( cd "$WORK" && "$WORK/uudecode" -o bin.fromsys.out < bin.sys.b64.uu )
	check "our uudecode reads system uuencode -m output" \
		"$WORK/bin.fromsys.out" "$WORK/bin.orig"
	( cd "$WORK" && uudecode -o bin.sys.b64.out < bin.b64.uu )
	check "system uudecode reads our uuencode -m output" \
		"$WORK/bin.sys.b64.out" "$WORK/bin.orig"
fi

if [ "$fail" -eq 0 ]; then
	echo "ALL TESTS PASSED"
else
	echo "SOME TESTS FAILED"
fi
exit "$fail"
