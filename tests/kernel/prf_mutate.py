"""Create formatter mutants: a dropped log-to-console replay, a waiting uprintf()."""

import argparse
from pathlib import Path

MUTATIONS = {
    "log-replay-dropped": (
        "prf (fmt, console_arguments, TOCONS, (struct tty *)0);",
        'prf ("", console_arguments, TOCONS, (struct tty *)0);',
    ),
    # uprintf() waits for the terminal to drain.
    "uprintf-waits": (
        "if (ttycheckoutq (tp, 0)) {",
        "if (ttycheckoutq (tp, 1)) {",
    ),
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--mutation", choices=sorted(MUTATIONS), required=True)
    args = parser.parse_args()
    source = args.source.read_text(encoding="utf-8")
    before, after = MUTATIONS[args.mutation]
    if source.count(before) != 1:
        raise SystemExit(f"{args.mutation} mutation anchor is not unique")
    args.output.write_text(source.replace(before, after, 1), encoding="utf-8")


if __name__ == "__main__":
    main()
