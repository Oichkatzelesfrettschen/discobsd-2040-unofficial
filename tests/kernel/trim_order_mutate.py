#!/usr/bin/env python3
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
"""Generate and judge the mutations that calibrate trim_order_test.

Each mutation breaks one step of the block-release order by rewriting one
anchored fragment of ufs_inode.c, ufs_alloc.c or dev/flash.c. An anchor that
is missing or not unique stops the run, so a mutant never silently equals the
shipped source. The two inode orders are itrunc_order_mutate.py's own, so the
two gates share their anchors.

  --output FILE   write the mutated source
  --judge LOG     require the mutant's exit STATUS and LOG to show the named
                  assertion as the first failure
"""

import argparse
import re
from pathlib import Path

import itrunc_order_mutate

INODE_FIRST = "inode_write >= 0 && inode_write < first_trim"
CUT = "check_every_cut(ino) < 0"
TRIM = "error = bdev_trim(INODE_DEVICE(ip), FSBTODB(fs, bno));"
LATCH = "if (error == EIO)\n            mp->m_write_error = error;"
CALL = "#ifdef TRIM_ON_FREE\n    free_trim(ip, fs, bno);\n#endif\n"
PUSH = (
    "    fs->fs_free[fs->fs_nfree++] = bno;\n    fs->fs_tfree++;\n"
    "    fs->fs_fmod = 1;\n}"
)
REFILL = (
    "#ifndef TRIM_ON_FREE\n        if (fs->fs_flags & MNT_ASYNC)\n            bdwrite(bp);\n"
    "        else\n#endif\n            bwrite(bp);\n        }\n        fs->fs_flock = 0;"
)
NODE = (
    "         * flushing the cache first.\n         */\n#ifndef TRIM_ON_FREE\n"
)
ASYNC = "        if (fs->fs_flags & MNT_ASYNC)"
MAP_TRIM = "dhara_map_trim(&flmap, sector + i, &err) < 0"


def inode_edits(name):
    """Return one mutation of itrunc_order_mutate.py as (old, new) pairs."""
    flat = itrunc_order_mutate.MUTATIONS[name]
    return list(zip(flat[0::2], flat[1::2]))


# name -> (source, [(old, new), ...], first failed check, a later failed check)
MUTATIONS = {
    # The 2.11BSD order: the inode is written after the blocks are freed.
    "inode-after-frees": (
        "sys/kern/ufs_inode.c", inode_edits("inode-after-frees"), INODE_FIRST, CUT,
    ),
    # The inode write stays in the buffer cache while the frees run.
    "inode-write-delayed": (
        "sys/kern/ufs_inode.c", inode_edits("inode-write-delayed"), INODE_FIRST, CUT,
    ),
    # The trim follows the push and the chain write, so it erases the chain node.
    "trim-after-chain": (
        "sys/kern/ufs_alloc.c",
        [(CALL, ""), (PUSH, PUSH[:-1] + "    free_trim(ip, fs, bno);\n}")],
        "!on_free_list(blkno)",
        "!is_erased(block)",
    ),
    # free() skips the trim: freed blocks stay mapped.
    "trim-skipped": (
        "sys/kern/ufs_alloc.c",
        [(TRIM, "error = 0;\n        (void)bno;")],
        "trim >= 0",
        "live_end == live_start",
    ),
    # alloc() delays the superblock on an MNT_ASYNC mount, so the superblock on
    # the device still names the chain block a later free() trims.
    "refill-delayed": (
        "sys/kern/ufs_alloc.c",
        [(REFILL, REFILL.replace("#ifndef TRIM_ON_FREE", "#if 1"))],
        "bad == 0",
        "bad == 0",
    ),
    # free() delays the chain node on an MNT_ASYNC mount, so a refill writes a
    # superblock that names a trimmed block.
    "node-delayed": (
        "sys/kern/ufs_alloc.c",
        [(NODE, NODE.replace("#ifndef TRIM_ON_FREE", "#if 1"))],
        "!write_delayed(older)",
        "bad == 0",
    ),
    # free() delays the chain node of a small truncate alone.
    "small-node-delayed": (
        "sys/kern/ufs_alloc.c",
        [(NODE + ASYNC, NODE.replace("#ifndef TRIM_ON_FREE", "#if 1")
          + ASYNC.replace("(fs->", "(ip != trim_inode && fs->"))],
        "!write_delayed(node)",
        "bad == 0",
    ),
    # free() trims for every truncate, whatever it releases.
    "small-trimmed": (
        "sys/kern/ufs_inode.c",
        [("large = oip->i_size - length >= TRIM_RELEASE_MIN;", "large = 1;")],
        "count_requests(REQ_TRIM) == 0",
        "count_requests(REQ_TRIM) == 0",
    ),
    # free_trim() drops the driver's error, so the next free trims again.
    "trim-error-dropped": (
        "sys/kern/ufs_alloc.c",
        [(LATCH, "(void)error;")],
        "mount[0].m_write_error == EIO",
        "count_requests(REQ_TRIM) == 1",
    ),
    # free_trim() latches the driver's EINVAL, so the next free does not trim.
    "trim-refusal-latched": (
        "sys/kern/ufs_alloc.c",
        [(LATCH, LATCH.replace("== EIO", "!= 0"))],
        "mount[0].m_write_error == 0",
        "count_requests(REQ_TRIM) == LARGE + 1",
    ),
    # fl_trim() answers success and leaves the sector in the Dhara map.
    "map-trim-skipped": (
        "sys/arch/rp2040/dev/flash.c",
        [(MAP_TRIM, "0")],
        "!tf_mapped((unsigned)blkno)",
        "live_end == live_start",
    ),
}


def mutate(text: str, name: str, edits: list) -> str:
    for old, new in edits:
        count = text.count(old)
        if count != 1:
            raise SystemExit(f"{name}: expected one anchor, found {count}: {old!r}")
        text = text.replace(old, new, 1)
    return text


def judge(name: str, status: int, log: str) -> None:
    """Reject a mutant that fails for another reason than the one it names."""
    _, _, first, later = MUTATIONS[name]
    failed = re.findall(r"^FAIL [^\n]*?:\d+: (.*)$", log, re.MULTILINE)
    if status != 1 or "checks failed" not in log:
        raise SystemExit(f"{name}: exit {status}, not the gate's own verdict")
    if not failed or failed[0] != first:
        raise SystemExit(f"{name}: first failure {failed[:1]}, expected {first!r}")
    if later not in failed:
        raise SystemExit(f"{name}: {later!r} did not fail")
    print(f"PASS trim-order mutation {name} rejected first at: {first}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mutation", required=True, choices=sorted(MUTATIONS))
    parser.add_argument("--root", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--judge", type=Path)
    parser.add_argument("--status", type=int)
    arguments = parser.parse_args()
    if arguments.judge is not None:
        judge(arguments.mutation, arguments.status, arguments.judge.read_text())
        return
    source, edits, _, _ = MUTATIONS[arguments.mutation]
    text = (arguments.root / source).read_text(encoding="utf-8")
    arguments.output.write_text(mutate(text, arguments.mutation, edits), encoding="utf-8")


if __name__ == "__main__":
    main()
