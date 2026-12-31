"""Prove the waitpid and W* macro contracts reject known regressions."""

import pathlib
import shlex
import subprocess
import sys
import tempfile


def require(condition, message):
    if not condition:
        raise SystemExit(message)


ACCESSORS = ("WEXITSTATUS", "WTERMSIG", "WCOREDUMP", "WSTOPSIG")

# (label, header anchor, replacement, first check of wait_status_test.c to fail)
HEADER_MUTANTS = (
    (
        "status zero not exited",
        "__u.w_stopval != WSTOPPED && __u.w_termsig == 0;",
        "__u.w_stopval != WSTOPPED && __u.w_termsig == 0 && __s != 0;",
        "WIFEXITED(CLEAN) on an int rvalue",
    ),
    (
        "core dump for any signal",
        "(__WAIT_AS_UNION(x).w_coredump)",
        "(__WAIT_AS_UNION(x).w_termsig != 0)",
        "WCOREDUMP(NOCORE) on an int rvalue",
    ),
    (
        "exit status masked to seven bits",
        "(__WAIT_AS_UNION(x).w_retcode)",
        "(__WAIT_AS_UNION(x).w_retcode & 0x7f)",
        "WEXITSTATUS(EXITMAX) on an int rvalue",
    ),
    (
        "stopped status signaled",
        "return __u.w_stopval != WSTOPPED && __u.w_termsig != 0;",
        "return __u.w_termsig != 0;",
        "WIFSIGNALED(STOPPED) on an int rvalue",
    ),
    (
        "core bit kept in the signal",
        "(__WAIT_AS_UNION(x).w_termsig)",
        "(__WAIT_AS_UNION(x).w_status & 0xff)",
        "WTERMSIG(SIGNALED) on an int rvalue",
    ),
)

ASSIGN_UNIT = """#include <sys/types.h>
#include <sys/wait.h>

void probe(int status);

void
probe(int status)
{
#ifdef ASSIGN
\tASSIGN(status) = 1;
#endif
\t(void)status;
}
"""

PEDANTIC_UNIT = """#include <sys/types.h>
#include <sys/wait.h>

int probe(int s, union wait u);

int
probe(int s, union wait u)
{
\treturn WIFEXITED(s) + WIFSIGNALED(u) + WIFSTOPPED(s) + WEXITSTATUS(u) +
\t    WTERMSIG(s) + WCOREDUMP(u) + WSTOPSIG(s);
}
"""


def mutate_header(header, directory, anchor, replacement):
    require(header.count(anchor) == 1, f"wait.h anchor differs: {anchor}")
    (directory / "sys").mkdir(parents=True)
    (directory / "sys/wait.h").write_text(header.replace(anchor, replacement), encoding="utf-8")
    return directory


def syntax_check(compiler, flags, includes, source):
    # -I, not -isystem: gcc suppresses pedantic diagnostics in system headers.
    paths = [word for path in includes for word in ("-I", str(path))]
    return subprocess.run(
        compiler + flags + ["-nostdinc"] + paths + ["-fsyntax-only", str(source)],
        capture_output=True,
        text=True,
    )


def accepted_assignments(compiler, includes, source):
    # -ffreestanding: the tree's <time.h> under -I trips gcc's builtin check.
    flags = ["-std=c17", "-Wall", "-Wextra", "-Werror", "-ffreestanding"]
    result = syntax_check(compiler, flags, includes, source)
    require(result.returncode == 0, result.stdout + result.stderr)
    return [
        name
        for name in ACCESSORS
        if syntax_check(compiler, flags + [f"-DASSIGN={name}"], includes, source).returncode == 0
    ]


def check_header(root, compiler, directory, status_source, test_source, waitpid_object):
    header = (root / "sys/sys/wait.h").read_text(encoding="utf-8")
    include = root / "include"

    for number, (label, anchor, replacement, expected) in enumerate(HEADER_MUTANTS):
        mutant = directory / f"header{number}"
        mutate_header(header, mutant, anchor, replacement)
        status_object = mutant / "wait_status_contract.o"
        result = compile_source(root, compiler, status_source, status_object, first_include=mutant)
        require(result.returncode == 0, result.stdout + result.stderr)
        executable = mutant / "contract"
        result = link_test(compiler, test_source, waitpid_object, status_object, executable)
        require(result.returncode == 0, result.stdout + result.stderr)
        result = subprocess.run(executable, capture_output=True, text=True)
        require(result.returncode == 1, f"{label} mutant was accepted")
        first = result.stderr.partition("\n")[0]
        require(
            first == f"waitpid: {expected}",
            f"{label} mutant failed first at {first!r}, not {expected!r}",
        )

    assign = directory / "assign.c"
    assign.write_text(ASSIGN_UNIT, encoding="utf-8")
    accepted = accepted_assignments(compiler, [include], assign)
    require(not accepted, f"assignment to {accepted} compiles")
    # The union a function returns has no assignable field; a compound
    # literal is an object, and each accessor on it takes an assignment.
    mutant = mutate_header(
        header,
        directory / "lvalue",
        "#define __WAIT_AS_UNION(x) __wait_as_union(__WAIT_STATUS(x))",
        "#define __WAIT_AS_UNION(x) ((union wait){ .w_status = __WAIT_STATUS(x) })",
    )
    accepted = accepted_assignments(compiler, [mutant, include], assign)
    require(accepted == list(ACCESSORS), f"lvalue mutant accepted {accepted}")

    pedantic = directory / "pedantic.c"
    pedantic.write_text(PEDANTIC_UNIT, encoding="utf-8")
    flags = ["-std=c99", "-pedantic-errors", "-Wall", "-Wextra", "-Werror"]
    flags.append("-ffreestanding")
    result = syntax_check(compiler, flags, [include], pedantic)
    require(result.returncode == 0, result.stdout + result.stderr)
    mutant = mutate_header(header, directory / "pedantic", "__extension__ _Generic", "_Generic")
    result = syntax_check(compiler, flags, [mutant, include], pedantic)
    require(
        result.returncode != 0 and "_Generic" in result.stderr,
        "c99 pedantic mutant was not rejected at _Generic",
    )

    # A C90 unit takes the header: the helper builds its union by assignment.
    ansi = ["-ansi", "-pedantic-errors", "-Wall", "-Wextra", "-Werror"]
    ansi.append("-ffreestanding")
    result = syntax_check(compiler, ansi, [include], pedantic)
    require(result.returncode == 0, result.stdout + result.stderr)
    mutant = mutate_header(
        header,
        directory / "ansi",
        "    union wait __u;\n\n    __u.w_status = __s;\n",
        "    union wait __u = { .w_status = __s };\n\n",
    )
    result = syntax_check(compiler, ansi, [mutant, include], pedantic)
    require(
        result.returncode != 0 and "C90" in result.stderr,
        "C90 pedantic mutant was not rejected at the designated initializer",
    )


def link_test(compiler, test_source, waitpid_object, status_object, executable):
    return subprocess.run(
        compiler
        + [
            "-std=c17",
            "-pedantic-errors",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Wstrict-prototypes",
            "-Wold-style-definition",
            "-Wmissing-prototypes",
            str(test_source),
            str(waitpid_object),
            str(status_object),
            "-o",
            str(executable),
        ],
        capture_output=True,
        text=True,
    )


def compile_source(root, compiler, source, output, first_include=None):
    first = ["-isystem", str(first_include)] if first_include else []
    return subprocess.run(
        compiler
        + [
            "-std=c17",
            "-pedantic-errors",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Wstrict-prototypes",
            "-Wold-style-definition",
            "-Wmissing-prototypes",
            "-nostdinc",
            *first,
            "-isystem",
            str(root / "include"),
            "-Dwaitpid=db_waitpid",
            "-Dwait4=test_wait4",
            "-c",
            str(source),
            "-o",
            str(output),
        ],
        capture_output=True,
        text=True,
    )


def main():
    require(
        len(sys.argv) == 5,
        "usage: waitpid_contract_mutate.py ROOT CC TEST STATUS_TEST",
    )
    root = pathlib.Path(sys.argv[1]).resolve()
    compiler = shlex.split(sys.argv[2])
    test_source = pathlib.Path(sys.argv[3]).resolve()
    status_source = pathlib.Path(sys.argv[4]).resolve()
    source = (root / "lib/libc/gen/waitpid.c").read_text(encoding="utf-8")
    signature = "waitpid(pid_t pid, int *istat, int options)"
    forwarding = "return (wait4(pid, istat, options, (struct rusage *)0));"
    require(source.count(signature) == 1, "waitpid signature anchor differs")
    require(source.count(forwarding) == 1, "waitpid forwarding anchor differs")

    with tempfile.TemporaryDirectory(prefix="waitpid-contract-") as name:
        directory = pathlib.Path(name)
        baseline_object = directory / "waitpid_baseline.o"
        result = compile_source(
            root,
            compiler,
            root / "lib/libc/gen/waitpid.c",
            baseline_object,
        )
        require(result.returncode == 0, result.stdout + result.stderr)

        old_style = directory / "waitpid_old_style.c"
        old_style.write_text(
            source.replace(
                signature,
                "waitpid(pid, istat, options)\n\tpid_t pid;\n\tint *istat;\n\tint options;",
            ),
            encoding="utf-8",
        )
        result = compile_source(root, compiler, old_style, directory / "waitpid_old_style.o")
        require(result.returncode != 0, "waitpid old-style mutant was accepted")

        wrong_selector = directory / "waitpid_wrong_selector.c"
        wrong_selector.write_text(
            source.replace(
                forwarding,
                "return (wait4(pid + 1, istat, options, (struct rusage *)0));",
            ),
            encoding="utf-8",
        )
        mutant_object = directory / "waitpid_wrong_selector.o"
        result = compile_source(root, compiler, wrong_selector, mutant_object)
        require(result.returncode == 0, result.stdout + result.stderr)
        status_object = directory / "wait_status_contract.o"
        result = compile_source(root, compiler, status_source, status_object)
        require(result.returncode == 0, result.stdout + result.stderr)
        executable = directory / "waitpid_wrong_selector"
        result = link_test(compiler, test_source, mutant_object, status_object, executable)
        require(result.returncode == 0, result.stdout + result.stderr)
        result = subprocess.run(executable, capture_output=True, text=True)
        require(result.returncode == 1, "waitpid selector mutant was accepted")
        require(
            "forwards the process selector" in result.stderr,
            "waitpid selector mutant failed for an unexpected reason",
        )

        check_header(
            root,
            compiler,
            directory,
            status_source,
            test_source,
            baseline_object,
        )

    print(
        "PASS waitpid contract: old-style and selector mutants, "
        f"{len(HEADER_MUTANTS)} W* value mutants, the lvalue mutant "
        "and the c99 and C90 pedantic mutants rejected"
    )


if __name__ == "__main__":
    main()
