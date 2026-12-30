#!/usr/bin/env python3
# Copyright (c) 2026 GizmoBSD
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its
#    contributors may be used to endorse or promote products derived from
#    this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
# DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
"""Write one lib/libc/stdio source with one defect of the asprintf contract."""

import argparse
import sys
from pathlib import Path

# name: (source, anchor, replacement)
MUTATIONS = {
    "strp-null-dropped": ("vasprintf.c", "\t*strp = NULL;\n", ""),
    "negative-unchecked": (
        "vasprintf.c",
        "\tif (len < 0) {\n\t\treturn (-1);\n\t}\n",
        "",
    ),
    "intmax-refused": (
        "vasprintf.c",
        "\tbuf = malloc(",
        "\tif (len == INT32_MAX) {\n\t\terrno = EOVERFLOW;\n\t\treturn (-1);\n\t}\n\tbuf = malloc(",
    ),
    "allocation-one-short": (
        "vasprintf.c",
        "malloc((size_t)len + 1)",
        "malloc((size_t)len)",
    ),
    "mismatch-leaked": (
        "vasprintf.c",
        "\t\tfree(buf);\n\t\terrno = EIO;\n",
        "\t\terrno = EIO;\n",
    ),
    "success-leaked": (
        "vdprintf.c",
        "\tfree(buf);\n\treturn (len);\n",
        "\treturn (len);\n",
    ),
    "write-error-success": (
        "vdprintf.c",
        "\t\t\terrno = saved;\n\t\t\treturn (-1);\n",
        "\t\t\terrno = saved;\n\t\t\treturn (len);\n",
    ),
    "single-write": ("vdprintf.c", "while (off < len)", "if (off < len)"),
    "eintr-retried": (
        "vdprintf.c",
        "\t\tif (n < 0) {\n",
        "\t\tif (n < 0) {\n\t\t\tif (errno == EINTR) {\n\t\t\t\tcontinue;\n\t\t\t}\n",
    ),
}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--mutation", choices=sorted(MUTATIONS), required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    name, anchor, replacement = MUTATIONS[args.mutation]
    source = (args.root / "lib/libc/stdio" / name).read_text(encoding="utf-8")
    if source.count(anchor) != 1:
        print(f"{args.mutation}: the anchor must occur once in {name}", file=sys.stderr)
        return 2
    mutant = source.replace(anchor, replacement)
    if args.mutation == "intmax-refused":
        mutant = "#include <stdint.h>\n" + mutant
    args.output.write_text(mutant, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
