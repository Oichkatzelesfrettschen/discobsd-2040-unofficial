# Copyright (c) 2026 GizmoBSD
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its contributors
#    may be used to endorse or promote products derived from this software
#    without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
"""Differential test of usr.bin/cliffordt against the exact Python oracle.

The checks run in this order: "single" (every gate from each basis state),
"known" (circuits with known results), "random" (2000 seeded circuits of 1
to 40 gates, every intermediate state), "bound" (the denominator exponent
limit) and "refusal" (bad input).

The oracle has no Y gate. Y = S X S^-1 builds it from s, x and s three
times, and the "single" check first holds that composition to the matrix.
"""

import argparse
import itertools
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import exact_clifford_t_2q as ex  # noqa: E402

EXPONENT_MAX = 60
RANDOM_CIRCUITS = 2000
ONE_QUBIT = ("h", "x", "y", "z", "s", "t", "tdg")
GATES = [(n, q) for n in ONE_QUBIT for q in (0, 1)] + [
    (n, c, 1 - c) for n in ("cnot", "cx", "cz") for c in (0, 1)
]


class Failed(Exception):
    """The program disagrees with the oracle or the stated behavior."""


def require(condition, what):
    if not condition:
        raise Failed(what)


def apply(state, gate):
    name = gate[0]
    if name in ("cnot", "cx"):
        state.cx(gate[1], gate[2])
    elif name == "cz":
        state.cz()
    elif name == "y":
        for part in ("s", "s", "s", "x", "s"):
            getattr(state, part)(gate[1])
    else:
        getattr(state, name)(gate[1])


def words(circuit):
    return [str(w) for gate in circuit for w in gate]


def run(program, args, text=""):
    return subprocess.run([program, *args], input=text, capture_output=True, text=True, timeout=60)


def expected(circuit):
    """The output lines of the oracle and the number of gates it accepts."""
    state = ex.ExactState()
    lines = []
    for number, gate in enumerate(circuit, 1):
        apply(state, gate)
        if state.k > EXPONENT_MAX:
            return lines, number - 1
        flat = [c for amplitude in state.v for c in amplitude]
        require(max(c * c for c in flat) <= 2**state.k, "oracle breaks the bound")
        lines.append(" ".join(map(str, ["state", number, state.k, *flat])))
    pairs, k = state.probabilities()
    lines.append(" ".join(map(str, ["prob", k, *itertools.chain(*pairs)])))
    return lines, len(circuit)


def compare(program, circuit, stdin=False):
    lines, accepted = expected(circuit)
    if stdin:
        result = run(program, [], " \n".join(words(circuit)) + "\n")
    else:
        require(circuit, "an empty circuit needs standard input")
        result = run(program, words(circuit))
    label = " ".join(words(circuit))
    if len(label) > 80:
        label = "%d gates, %s ..." % (len(circuit), label[:60])
    got = result.stdout.splitlines()
    require(got == lines, "output differs: %s" % label)
    if accepted == len(circuit):
        require(result.returncode == 0 and not result.stderr, "status: %s" % label)
    else:
        message = "cliffordt: gate %d: denominator exponent exceeds" % (accepted + 1)
        require(result.returncode == 1, "status at the bound: %s" % label)
        require(result.stderr.startswith(message), "message at the bound: %s" % label)


def basis(index):
    return [("x", q) for q in (0, 1) if (index >> q) & 1]


def check_single(program):
    for start, amplitude in ((0, (1, (0, 0, 1, 0))), (1, (0, (0, 0, -1, 0)))):
        state = ex.ExactState()
        if start:
            state.x(0)
        apply(state, ("y", 0))
        require(state.v[amplitude[0]] == amplitude[1], "the Y composition is not Y")
    for index in range(4):
        for gate in GATES:
            compare(program, [*basis(index), gate])
    return 4 * len(GATES)


def final(program, circuit):
    result = run(program, words(circuit))
    require(result.returncode == 0, "status: %s" % " ".join(words(circuit)))
    state, prob = result.stdout.splitlines()[-2:]
    return state.split()[2:], prob.split()[1:]


def check_known(program):
    zero = ["0", "1"] + ["0"] * 15
    bell = [("h", 0), ("cnot", 0, 1)]
    hth = [("h", 0), ("t", 0), ("h", 0)]
    fixed = [
        (bell, None, "1 1 0 0 0 0 0 1 0"),
        (hth, None, "2 2 1 2 -1 0 0 0 0"),
        ([("t", 0)] * 8, zero, None),
        ([("t", 1)] * 8, zero, None),
        ([("h", 0), ("h", 0)], zero, None),
        ([("h", 1), ("h", 1)], zero, None),
        ([("h", 0), ("s", 0), ("s", 0), ("h", 0)], None, "0 0 0 1 0 0 0 0 0"),
    ]
    for circuit, state, prob in fixed:
        got_state, got_prob = final(program, circuit)
        label = " ".join(words(circuit))
        require(state is None or got_state == state, "known state: %s" % label)
        require(prob is None or got_prob == prob.split(), "known prob: %s" % label)
        compare(program, circuit)
    compare(program, [], stdin=True)
    return len(fixed)


def check_random(program):
    rng = random.Random(0x43545153)
    states = 0
    for number in range(RANDOM_CIRCUITS):
        circuit = [
            ("h", rng.randrange(2)) if rng.random() < 0.3 else rng.choice(GATES)
            for _ in range(rng.randrange(1, 41))
        ]
        compare(program, circuit, stdin=number % 2 == 1)
        states += len(circuit)
    return states


def exponent_after(circuit):
    state = ex.ExactState()
    for gate in circuit:
        apply(state, gate)
    return state.k


def check_bound(program):
    circuit = []
    for gate in itertools.cycle((("h", 0), ("t", 0))):
        circuit.append(gate)
        if exponent_after(circuit) > EXPONENT_MAX:
            break
    require(exponent_after(circuit[:-1]) == EXPONENT_MAX, "no circuit reaches the bound")
    compare(program, circuit[:-1])
    compare(program, circuit)
    compare(program, [*circuit, ("x", 0)], stdin=True)
    return len(circuit)


def check_refusal(program):
    cases = [
        (["foo", "0"], "unknown gate"),
        (["H", "0"], "unknown gate"),
        (["hadamard", "0"], "unknown gate"),
        (["h000000000", "0"], "unknown gate"),
        (["h"], "bad qubit index"),
        (["h", "2"], "bad qubit index"),
        (["h", "-1"], "bad qubit index"),
        (["h", "01"], "bad qubit index"),
        (["h", "00000000000"], "bad qubit index"),
        (["cnot", "0"], "bad qubit index"),
        (["cnot", "0", "0"], "bad qubit index"),
        (["cz", "1", "1"], "bad qubit index"),
        (["cz"], "bad qubit index"),
    ]
    for args, message in cases:
        for result in (run(program, args), run(program, [], " ".join(args))):
            require(result.returncode == 1, "status: %s" % args)
            require(result.stdout == "", "output: %s" % args)
            require(
                result.stderr == "cliffordt: gate 1: %s\n" % message,
                "message: %s" % args,
            )
    # A NUL byte on standard input must not end a word early.
    nul_cases = (("h\0zz 0", "unknown gate"), ("h 0\0", "bad qubit index"))
    for text, message in nul_cases:
        result = run(program, [], text)
        require(result.returncode == 1, "status: NUL in %r" % text)
        require(result.stdout == "", "output: NUL in %r" % text)
        require(
            result.stderr == "cliffordt: gate 1: %s\n" % message,
            "message: NUL in %r" % text,
        )
    return len(cases) + len(nul_cases)


CHECKS = (
    ("single", check_single),
    ("known", check_known),
    ("random", check_random),
    ("bound", check_bound),
    ("refusal", check_refusal),
)

# (name, check that fails first, fragment that occurs exactly once, replacement)
MUTANTS = (
    ("T applies w^2", "single", '{ "t", PHASE, 1, 1 }', '{ "t", PHASE, 2, 1 }'),
    ("Y drops a sign", "single", "rotate(s->v[i], 6);", "rotate(s->v[i], 2);"),
    (
        "CNOT control and target swapped",
        "single",
        "if (apply(&s, g, q0, q1) != 0)",
        "if (apply(&s, g, g->kind == CNOT ? q1 : q0, g->kind == CNOT ? q0 : q1) != 0)",
    ),
    ("normalization skipped", "known", "while (k > 0) {", "while (k < 0) {"),
    ("bound one too high", "bound", "k > EXPONENT_MAX)", "k > EXPONENT_MAX + 1)"),
    ("bound one too low", "bound", "k > EXPONENT_MAX)", "k >= EXPONENT_MAX)"),
    ("NUL ends a word", "refusal", "if (c == '\\0')", "if (c == '\\1')"),
)


def build(cc, source, out):
    command = [cc, "-std=c17", "-Wall", "-Wextra", "-Werror", "-O2", "-o", out, source]
    subprocess.run(command, check=True)
    if os.path.getsize(out) == 0:
        raise OSError("empty executable: %s" % out)


def first_failure(program):
    """Run the checks in order; the name of the first that fails, or None."""
    for name, check in CHECKS:
        try:
            check(program)
        except Failed as failure:
            return name, str(failure)
    return None, ""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cc", required=True)
    ap.add_argument("--source", required=True)
    ap.add_argument("--mutants", action="store_true")
    args = ap.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        program = os.path.join(tmp, "cliffordt")
        if not args.mutants:
            build(args.cc, args.source, program)
            for name, check in CHECKS:
                try:
                    count = check(program)
                except Failed as failure:
                    print("FAIL %s: %s" % (name, failure))
                    return 1
                print("cliffordt %-8s ok (%d)" % (name, count))
            return 0

        text = Path(args.source).read_text(encoding="utf-8")
        bad = 0
        for number, (name, want, old, new) in enumerate(MUTANTS):
            if text.count(old) != 1:
                print("ERROR: mutant %r fragment occurs %d times" % (name, text.count(old)))
                return 2
            source = os.path.join(tmp, "mutant%d.c" % number)
            Path(source).write_text(text.replace(old, new), encoding="utf-8")
            build(args.cc, source, program)
            got, detail = first_failure(program)
            if got != want:
                bad += 1
            verdict = "rejected" if got == want else "WRONG"
            print("mutant %-32s %s at %s (want %s): %s" % (name, verdict, got, want, detail))
        if bad:
            print("FAIL: %d mutants did not fail at their named check" % bad)
            return 1
        print("cliffordt: all %d mutants rejected" % len(MUTANTS))
        return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, subprocess.SubprocessError) as error:
        print("ERROR: %s" % error)
        sys.exit(2)
