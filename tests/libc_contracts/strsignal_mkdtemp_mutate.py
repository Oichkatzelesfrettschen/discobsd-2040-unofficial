"""Write lib/libc/gen/mktemp.c with one named defect for the mkdtemp contract."""

# Copyright (c) 2026 GizmoBSD
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# Redistributions of source code must retain the above copyright notice, this
# list of conditions and the following disclaimer.
# Redistributions in binary form must reproduce the above copyright notice,
# this list of conditions and the following disclaimer in the documentation
# and/or other materials provided with the distribution.
# Neither the name of the copyright holder nor the names of its contributors
# may be used to endorse or promote products derived from this software
# without specific prior written permission.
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

import argparse
from pathlib import Path

# Each mutant breaks one rule of _gettemp() that the contract states.
MUTATIONS = {
    # The scan for X's runs past the first byte of the template.
    "scan-unbounded": (
        "\twhile (trv > as && trv[-1] == 'X') {\n",
        "\twhile (trv[-1] == 'X') {\n",
    ),
    # A name mkdir() reports as existing ends the search.
    "exists-ends-search": (
        "\t\t    if (mkdir(as, 0700) == 0)\n\t\t\treturn(YES);\n"
        "\t\t    if (errno != EEXIST)\n\t\t\treturn(NO);\n",
        "\t\t    if (mkdir(as, 0700) == 0)\n\t\t\treturn(YES);\n"
        "\t\t    return(NO);\n",
    ),
    # A parent that is a file fails without an errno.
    "notdir-errno-unset": ("\t\t\terrno = ENOTDIR;\n", ""),
    # A failed lookup of the parent leaves the template cut at its slash.
    "parent-left-cut": (
        "\t\t\trv = stat(as, &sbuf);\n\t\t\t*trv = '/';\n",
        "\t\t\trv = stat(as, &sbuf);\n\t\t\tif (rv == 0)\n\t\t\t\t*trv = '/';\n",
    ),
    # A template in the root directory looks up an empty parent name.
    "root-parent-unhandled": ("\t\tif (trv == as)\n", "\t\tif (0)\n"),
}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mutation", choices=sorted(MUTATIONS), required=True)
    arguments = parser.parse_args()

    source = (arguments.root / "lib/libc/gen/mktemp.c").read_text()
    before, after = MUTATIONS[arguments.mutation]
    if source.count(before) != 1:
        raise SystemExit(arguments.mutation + ": expected one production pattern")
    arguments.output.write_text(source.replace(before, after, 1))


if __name__ == "__main__":
    main()
