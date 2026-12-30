"""Create calibrated mutations for temporary-swap ioctl contracts."""

import argparse
from pathlib import Path

RELEASE_SUCCESS = """\t\tif (*offtval == 0)
\t\t\treturn 0;
\t\tbreak;"""
RELEASE_FALLTHROUGH = """\t\tbreak;"""
MEDIA_SUCCESS = """\tcase DIOCGETMEDIASIZE:
\t\t*uival = swsize(dev);
\t\treturn 0;"""
MEDIA_FALLTHROUGH = """\tcase DIOCGETMEDIASIZE:
\t\t*uival = swsize(dev);
\t\tbreak;"""
SHORTAGE_OUTPUT = """\t\t\t*offtval = 0;
\t\t\tprintf("temp%d: failed to allocate %lu blocks\\n","""
SHORTAGE_SUPPRESSED = """\t\t\tprintf("temp%d: failed to allocate %lu blocks\\n","""
ROUNDED_FREE = """\t\t\tmfree(swapmap,
\t\t\t    (td[unit].t_size + SWAP_IMAGE_ALIGN - 1) &
\t\t\t    ~(SWAP_IMAGE_ALIGN - 1), td[unit].t_start);"""
UNROUNDED_FREE = """\t\t\tmfree(swapmap, td[unit].t_size,
\t\t\t    td[unit].t_start);"""
CLEARED_SIZE = """\t\t\ttd[unit].t_start = 0;
\t\t\ttd[unit].t_size = 0;
\t\t\ttd[unit].t_next = TD_APPEND_DISABLED;"""
MODE_CHECK = """\t\tif ((flag & FWRITE) == 0)
\t\t\treturn EBADF;
"""
ROOT_CHECK = """\t\tif (!suser())
\t\t\treturn EPERM;
"""
STALE_SIZE = """\t\t\ttd[unit].t_start = 0;
\t\t\ttd[unit].t_next = TD_APPEND_DISABLED;"""


def replace_once(source: str, old: str, new: str, label: str) -> str:
    if source.count(old) != 1:
        raise ValueError(label + " mutation does not match exactly once")
    return source.replace(old, new, 1)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument(
        "--mutation",
        choices=(
            "release-fallthrough",
            "media-size-fallthrough",
            "shortage-output-suppression",
            "unrounded-free",
            "stale-released-size",
            "ignore-descriptor-mode",
            "omit-root-check",
            "open-writes-live-swap",
            "transfer-writes-live-swap",
            "open-forwards-live-swap",
            "close-forwards-live-swap",
            "missing-unit-uncompleted",
            "unallocated-uncompleted",
            "past-end-uncompleted",
            "refused-residual-omitted",
        ),
        required=True,
    )
    arguments = parser.parse_args()
    source = arguments.source.read_text()

    if arguments.mutation == "release-fallthrough":
        source = replace_once(
            source,
            RELEASE_SUCCESS,
            RELEASE_FALLTHROUGH,
            arguments.mutation,
        )
    elif arguments.mutation == "media-size-fallthrough":
        source = replace_once(
            source,
            MEDIA_SUCCESS,
            MEDIA_FALLTHROUGH,
            arguments.mutation,
        )
    elif arguments.mutation == "shortage-output-suppression":
        source = replace_once(
            source,
            SHORTAGE_OUTPUT,
            SHORTAGE_SUPPRESSED,
            arguments.mutation,
        )
    elif arguments.mutation == "unrounded-free":
        source = replace_once(
            source,
            ROUNDED_FREE,
            UNROUNDED_FREE,
            arguments.mutation,
        )
    elif arguments.mutation == "ignore-descriptor-mode":
        source = replace_once(source, MODE_CHECK, "\t\t(void)flag;\n", arguments.mutation)
    elif arguments.mutation == "omit-root-check":
        source = replace_once(source, ROOT_CHECK, "", arguments.mutation)
    elif arguments.mutation == "open-writes-live-swap":
        source = replace_once(
            source,
            "if (swap_live_write_refused(unit, mode & FWRITE))",
            "if (swap_live_write_refused(unit, mode & 0))",
            arguments.mutation,
        )
    elif arguments.mutation == "open-forwards-live-swap":
        source = replace_once(
            source,
            "\t\treturn EPERM;\n\tif (unit >= NTMP && unit != 64)",
            "\t\treturn EPERM;\n\tif (unit == 64)\n"
            "\t\treturn bdevsw[major(swapdev)].d_open(swapdev, mode, flag);\n"
            "\tif (unit >= NTMP && unit != 64)",
            arguments.mutation,
        )
    elif arguments.mutation == "close-forwards-live-swap":
        source = replace_once(
            source,
            "swclose(dev_t dev, int mode __unused, int flag __unused)\n{\n"
            "\tint unit = minor(dev);\n",
            "swclose(dev_t dev, int mode __unused, int flag __unused)\n{\n"
            "\tint unit = minor(dev);\n\n\tif (unit == 64)\n"
            "\t\treturn bdevsw[major(swapdev)].d_close(swapdev, mode, flag);\n",
            arguments.mutation,
        )
    elif arguments.mutation == "missing-unit-uncompleted":
        source = replace_once(
            source,
            "\t\tif (unit >= NTMP)\n\t\t\tgoto refused;\n",
            "\t\tif (unit >= NTMP)\n\t\t\treturn;\n",
            arguments.mutation,
        )
    elif arguments.mutation == "unallocated-uncompleted":
        source = replace_once(
            source,
            "unallocated device\\n\",\n\t\t\t    unit);\n\t\t\tgoto refused;\n",
            "unallocated device\\n\",\n\t\t\t    unit);\n\t\t\treturn;\n",
            arguments.mutation,
        )
    elif arguments.mutation == "past-end-uncompleted":
        source = replace_once(
            source,
            "\t\t\terror = EINVAL;\n\t\t\tgoto refused;\n",
            "\t\t\treturn;\n",
            arguments.mutation,
        )
    elif arguments.mutation == "refused-residual-omitted":
        source = replace_once(
            source,
            "\tbp->b_resid = bp->b_bcount;\n",
            "",
            arguments.mutation,
        )
    elif arguments.mutation == "transfer-writes-live-swap":
        source = replace_once(
            source,
            "if (swap_live_write_refused(unit, !(bp->b_flags & B_READ))) {",
            "if (swap_live_write_refused(unit, 0)) {",
            arguments.mutation,
        )
    else:
        source = replace_once(
            source,
            CLEARED_SIZE,
            STALE_SIZE,
            arguments.mutation,
        )
    arguments.output.write_text(source)


if __name__ == "__main__":
    main()
