"""Extract exact fork, image-swap, scheduler and SwapRAM definitions for host gates."""

import argparse
from pathlib import Path

from swap_ioctl_extract import extract_function


def diagnostic_block(source: str, marker: str) -> str:
    """Return the "#ifdef DIAGNOSTIC" block that contains marker."""
    if source.count(marker) != 1:
        raise SystemExit(f"fork_swap_extract: {marker!r} is not unique")
    start = source.rindex("#ifdef DIAGNOSTIC\n", 0, source.index(marker))
    end = source.index("#endif\n", source.index(marker)) + len("#endif\n")
    return source[start:end]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    fork = (args.root / "sys/kern/kern_fork.c").read_text()
    swap = (args.root / "sys/kern/vm_swap.c").read_text()
    ram = (args.root / "sys/arch/rp2040/rp2040/swapram.c").read_text()
    text = (args.root / "sys/kern/exec_aout.c").read_text()
    sched_source = (args.root / "sys/kern/vm_sched.c").read_text()
    exit_source = (args.root / "sys/kern/kern_exit.c").read_text()
    # The allocator is compiled separately against the same kernel headers.
    # Codec and I/O boundaries are supplied by the fixture; fork and image
    # ownership definitions remain verbatim, including their preprocessor arms.
    swap = swap[swap.index("/*\n * The clean text") :]
    fork = fork[fork.index("int     mpid;") :]
    ram_state = ram[ram.index("#define SR_DATA") : ram.index("static int              sr_spools;")]
    offset_start = ram.index("#if SWAPRAM_KB * 1024 <= 65535")
    offset_end = ram.index("} sr_tab[NPROC];", offset_start) + len("} sr_tab[NPROC];")
    ram_state += ram[offset_start:offset_end]
    ram_state += "\nstatic int sr_admit, swapramdebug;\n"
    # The probe scan reads process bytes; the fixture keeps logical addresses,
    # so its pointer is taken through the fixture's translation.
    probe = ram[
        ram.index("#ifdef STORAGE_STATS\n/*\n * Admission probe") : ram.index(
            "/*\n * Claim pool space"
        )
    ]
    scan_pointer = "const u_char *p = (const u_char *) src;"
    if scan_pointer not in probe:
        raise SystemExit("fork_swap_extract: probe scan pointer line changed")
    ram_state += probe.replace(scan_pointer, "const u_char *p = fixture_logical_bytes (src, len);")
    ram_state += "static unsigned int sr_codec_owner;\n"
    ram_functions = "\n".join(
        extract_function(ram, signature, signature)
        for signature in (
            "static unsigned int\nsr_compressed_before (",
            "static unsigned int\nsr_compressed_size (",
            "static void\nsr_pool_init_once (",
            "static struct sr_ent *\nsr_slot(",
            "int\nswapram_reserve (",
            "void\nswapram_put (",
            "void\nswapram_commit (",
            "void\nswapram_cancel (",
            "int\nswapram_present (",
            "void\nswapram_in (",
        )
    )
    init = (args.root / "sys/kern/init_main.c").read_text()
    boot = init[
        init.index("fork_result = newproc();") : init.index("/* Child process with pid 1:")
    ]
    boot = "static void fork_swap_boot(void) { int fork_result; " + boot + "}\n"
    # The handler syscalls.master gives slot 66, vfork in the trace table.
    # check-kernel-metadata holds the generated dispatch table to the master.
    master = (args.root / "sys/kern/syscalls.master").read_text()
    handlers = [line.split("|")[2] for line in master.splitlines() if line.startswith("66|")]
    if len(handlers) != 1:
        raise SystemExit("fork_swap_extract: slot 66 is not unique")
    slot_66 = f"static void\ndispatch_slot_66(void)\n{{\n    {handlers[0]} ();\n}}\n"
    release = extract_function(text, "void\nexec_text_release(", "text release")
    # exit()'s zombie conversion, which swap_lost_retire() shares. Its one
    # caller in this file is the SDSWAP_ENABLED retirement path.
    zombie = extract_function(exit_source, "void\nproc_zombie(", "zombie conversion")
    zombie = "#ifdef SDSWAP_ENABLED\n" + zombie + "\n#endif\n"
    # The fixture keeps its own sched() for the boot path, which only needs to
    # stop the boot parent, so the production scheduler loop is renamed.
    sched = extract_function(sched_source, "void\nsched(void)", "scheduler loop")
    sched = sched.replace("void\nsched(void)", "void\nkernel_sched(void)", 1)
    # The DIAGNOSTIC holder tables, the functions that write them and the scan
    # sched() makes, each with its own preprocessor arm.
    holders = "\n".join(
        diagnostic_block((args.root / path).read_text(), marker)
        for path, marker in (
            ("sys/kern/ufs_inode.c", "u_char inode_holder[NINODE];"),
            ("sys/kern/ufs_bio.c", "u_char buf_holder[NBUF];"),
            ("sys/kern/vm_sched.c", "\nholds_inode_or_buf("),
        )
    )
    args.output.write_text(
        ram_state
        + "\n"
        + ram_functions
        + "\n"
        + swap
        + "\n"
        + holders
        + "\n"
        + sched
        + "\n"
        + fork
        + "\n"
        + slot_66
        + "\n"
        + release
        + "\n"
        + zombie
        + "\n"
        + boot
    )


if __name__ == "__main__":
    main()
