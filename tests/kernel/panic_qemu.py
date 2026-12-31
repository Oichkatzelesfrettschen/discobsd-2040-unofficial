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
"""Execute the rp2040 panic path as ARMv6-M code under qemu-user.

The fixture compiles the sources' own text: the stack switch and guard
release of rp2040/panic.c, the kernel-fault branches of
rp2040/fault.c, panic_body() of kern/subr_prf.c, boot() of
rp2040/machdep.c and fl_panic_checkpoint() of dev/flash.c, around stubs for
the console, the guards, the flash and the dump. boot() is built with and
without SD_ENABLED, which alone declares a dump routine. Each panic is raised with 256 bytes of
the render stack left, and printf() takes more than that. PRIMASK is read from
the built object; its effect, exception entry and the real print depth are
outside what qemu-user shows.
"""

import argparse
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

FLAGS = ("-std=gnu17", "-Wall", "-Wextra", "-Werror", "-ffreestanding",
         "-fno-builtin", "-fno-strict-aliasing", "-mcpu=cortex-m0plus",
         "-mthumb", "-mfloat-abi=soft", "-Os")

# Exit status of the fixture, by the assertion that failed.
REASONS = {0: "pass", 10: "panic message not printed", 11: "halted not printed",
           12: "sync called", 13: "checkpoint count",
           14: "guards not released before a print",
           15: "words below the stack overwritten", 16: "frame copy",
           17: "restart point of a kernel without the panel",
           18: "stack misaligned at a print", 19: "interrupts not masked at panic entry",
           20: "checkpoint before the panic message",
           21: "raising SP and LR not saved for the dump",
           22: "dump not taken once, between the message and the halt",
           23: "checkpoint failure report"}

SCENARIOS = ("flash root, scratch free", "scratch owned", "root not flash",
             "second panic", "kernel fault", "flash map not ready",
             "checkpoint fails")
# A kernel without FLASH_ROOT_FTL, its root on the card.
SD_SCENARIOS = ((0, "SD root"), (3, "SD root, second panic"),
                (4, "SD root, kernel fault"))

PREFIX = r"""
typedef unsigned int u_int;
typedef unsigned short dev_t;
#define NULL ((void *)0)
#define __unused __attribute__((unused))
#define __dead __attribute__((noreturn))
#define RB_HALT 0x08
#define RB_NOSYNC 0x04
#define RB_DUMP 0x100
#define RB_BOOTLOADER 0x800
#define NODEV ((dev_t)-1)
#define major(d) ((d) >> 8)
#define minor(d) ((d) & 0xff)
#define DIOCCHECKPOINT 1u
typedef char *caddr_t;
#define FLS_FREE 0
#define FLS_MAP 2
#define ROM_CODE(a, b) 0
#define SCB_AIRCR 0
#define AIRCR_VECTKEY 0u
#define AIRCR_SYSRESETREQ 0u
#define SCB_REG32(r) (*(volatile u_int *)0)
#define arm_dsb() ((void)0)
#define arm_isb() ((void)0)
#define splhigh() 0

struct faultframe { u_int word[8]; };
struct buf;
static struct { void (*d_strategy)(struct buf *); } bdevsw[2];
static dev_t rootdev;
static int waittime = -1;
static struct { void *av_forw; } bfreelist[1] = { { (void *)1 } };
static char *panicstr;
static int flscratch_owner;

#define GUARD 128
#define WORDS 512
#define LOW 16                  /* The stack's lowest words, still painted. */
#define PAINT 0x5aa55aa5u
static struct { u_int guard[GUARD]; u_int stack[WORDS]; } area
    __attribute__((aligned(8)));
void *const lcd_render_sp = &area.stack[WORDS];

static char console[512];
static u_int console_len;
static int synced, checkpoints, released_usb, released_core1, released_lcd;
static int flmap_ready;

#define EIO 5
#define DHARA_E_NONE 0
#define STORAGE_CHECKPOINT_ATTEMPTS 0
#define STORAGE_CHECKPOINT_ERRORS 1
#define STORAGE_CHECKPOINT_SUCCESSES 2
typedef int dhara_error_t;
static int flmap;
static void call_on(void *sp, void (*fn)(void), u_int a, u_int b);

static __dead void
leave(int code)
{
    register int r0 __asm__("r0") = code;
    register int r7 __asm__("r7") = 1;

    __asm__ volatile ("svc #0" : : "r" (r0), "r" (r7));
    __builtin_unreachable();
}

static int printed(const char *want);
static void painted(void);

/* The console: keeps the format strings, and runs deep like prf(). */
static __attribute__((noinline)) void
printf(const char *format, ...)
{
    volatile char depth[1200];
    u_int i, sp;

    __asm__ volatile ("mov %0, sp" : "=r" (sp));
    if (sp % 8 != 0)
        leave(18);
    if (!released_usb || !released_core1 || !released_lcd)
        leave(14);

    for (i = 0; i < sizeof(depth); i++)
        depth[i] = 0;
    painted();
    while (*format != '\0' && console_len < sizeof(console) - 1)
        console[console_len++] = *format++;
}

static int
printed(const char *want)
{
    u_int i, j;

    for (i = 0; i < console_len; i++) {
        for (j = 0; want[j] != '\0' && console[i + j] == want[j]; j++)
            continue;
        if (want[j] == '\0')
            return 1;
    }
    return 0;
}

/*
 * A panic that stayed on the stack it was raised on runs down through the
 * painted words, and printf()'s deep frame carries the write past them into
 * the console text the later checks read. printf() therefore asks this as
 * soon as its frame is written, and every stub that gives a verdict asks
 * it first.
 */
static void
painted(void)
{
    /*
     * The words change through the stack pointer, which the compiler does
     * not see as a store into area; volatile makes it load each one.
     */
    const volatile u_int *guard = area.guard, *low = area.stack;
    u_int i;

    for (i = 0; i < GUARD; i++)
        if (guard[i] != PAINT)
            leave(15);
    for (i = 0; i < LOW; i++)
        if (low[i] != PAINT)
            leave(15);
}

static int dumps;
#ifdef SD_ENABLED
static int
dumpsys(dev_t dev __unused)
{
    painted();
    if (!printed("panic: %s\n") || printed("halted\n"))
        leave(22);
    dumps++;
    return 0;
}
static dev_t dumpdev = 1;
static int (*dump)(dev_t) __unused = dumpsys;
#endif

static int fl_checkpoint(void);
static __unused void flstrategy(struct buf *bp __unused) {}
static void other(struct buf *bp __unused) {}
static int splbio(void) { return 0; }
static void splx(int s __unused) {}
static void flscratch_take(int owner) { flscratch_owner = owner; }
static void clock_catchup(void) {}
static void storage_note(int counter __unused, int n __unused) {}
static int
dhara_map_sync(int *map __unused, dhara_error_t *err __unused)
{
    painted();
    if (!printed("panic: %s\n"))
        leave(20);
    checkpoints++;
    return SCENARIO == 6 ? -1 : 0;
}
static __unused int
flioctl(dev_t dev, u_int cmd, caddr_t addr, int flag)
{
    /* The driver refuses any other request: EBADF for a read-only flag. */
    if (dev != rootdev || cmd != DIOCCHECKPOINT || flag != 0)
        return 9;
    *(int *)addr = fl_checkpoint();
    return 0;
}
#ifndef FLASH_ROOT_FTL
/* A kernel without the FTL defines none: a call that survives is counted. */
static __unused void fl_panic_checkpoint(void) { checkpoints++; }
#endif
static void rp2040_shutdown_sync(int howto __unused) { synced++; }
void usbabandon(void) { released_usb = 1; }
void core1_park(void) { released_core1 = 1; }
void lcdabandon(void) { released_lcd = 1; }
static u_int lcdcons_render_stack_free(void) { return 0; }
static void (*rom_func_lookup(int code __unused))(u_int, u_int) { return NULL; }

/* The key wait after "halted": the end of every panic, and the verdict. */
static int
cngetc(void)
{
    painted();
    if (!printed("panic: %s\n"))
        leave(10);
    if (!printed("halted\n"))
        leave(11);
    if (synced != 0)
        leave(12);
#ifdef SD_ENABLED
    if (dumps != 1)
#else
    if (dumps != 0)
#endif
        leave(22);
#ifdef FLASH_ROOT_FTL
    if (checkpoints != (SCENARIO == 0 || SCENARIO == 4 || SCENARIO == 6))
#else
    if (checkpoints != 0)
#endif
        leave(13);
    if (printed("panic: flash checkpoint failed\n") != (SCENARIO == 6))
        leave(23);
    /* panic() was entered at area.stack[64], from the 32 bytes of call_on(). */
    if (SCENARIO != 4 && (area.stack[WORDS - 2] != (u_int)&area.stack[64] ||
        area.stack[WORDS - 1] - (u_int)call_on >= 32))
        leave(21);
    leave(0);
}

void panic_release(void);
__dead void panic(char *s);
__dead void boot(dev_t dev, int howto);
__dead void panic_body(char *s);
__dead void fault_restart(struct faultframe *frame, u_int fault_lr);
void arm_fault(struct faultframe *frame, u_int fault_lr);
"""

SUFFIX = r"""
#define FRAME_WORD(i) (0x11110000u + (i))

__dead void
arm_fault(struct faultframe *frame, u_int fault_lr)
{
    u_int i;

    for (i = 0; i < 8; i++)
        if (frame->word[i] != FRAME_WORD(i))
            leave(16);
    if ((u_int *)frame != &area.stack[WORDS - 8] || fault_lr != 0xfffffff1u)
        leave(16);
FAULT_BRANCHES
    leave(16);
}

/* Run fn(a, b) with the stack pointer at sp. */
static __attribute__((naked)) void
call_on(void *sp __unused, void (*fn)(void) __unused, u_int a __unused,
    u_int b __unused)
{
    __asm__ volatile (
        ".syntax unified\n"
        "mov sp, r0\n"
        "mov r4, r1\n"
        "mov r0, r2\n"
        "mov r1, r3\n"
        "blx r4\n");
}

int
main(void)
{
    u_int i;
    u_int *frame;

    for (i = 0; i < GUARD; i++)
        area.guard[i] = PAINT;
    for (i = 0; i < WORDS; i++)
        area.stack[i] = PAINT;
#ifdef FLASH_ROOT_FTL
    bdevsw[1].d_strategy = SCENARIO == 2 ? other : flstrategy;
#else
    bdevsw[1].d_strategy = other;
#endif
    bdevsw[0].d_strategy = other;
    rootdev = 1 << 8;
    flscratch_owner = SCENARIO == 1 ? FLS_MAP : FLS_FREE;
    flmap_ready = SCENARIO != 5;
    if (SCENARIO == 3)
        panicstr = "first";
    if (SCENARIO == 4) {
        /* A frame that overlaps the place its copy goes to. */
        frame = &area.stack[WORDS - 10];
        for (i = 0; i < 8; i++)
            frame[i] = FRAME_WORD(i);
        call_on(&area.stack[64], (void (*)(void))fault_restart,
            (u_int)frame, 0xfffffff1u);
    }
    call_on(&area.stack[64], (void (*)(void))panic, (u_int)"boom", 0);
    return 1;
}
"""

# A kernel without the panel restarts below the user frame u.u_frame names.
PICO = r"""
typedef unsigned int u_int;
#define __unused __attribute__((unused))
#define __dead __attribute__((noreturn))
struct faultframe { u_int word[8]; };
struct frame;
struct { struct frame *u_frame; } u;
extern char _estack[];
__asm__(".globl _estack\n.set _estack, 0x20002000");
#define FRAME_SPAN 256
void arm_fault(struct faultframe *frame, u_int fault_lr);
void panic_body(char *s);
"""

PICO_MAIN = r"""
void arm_fault(struct faultframe *frame __unused, u_int fault_lr __unused) {}
void panic_body(char *s __unused) {}

static int
at(u_int frame, u_int want)
{
    u.u_frame = (struct frame *)frame;
    return panic_stack_top() == want;
}

int
main(void)
{
    u_int top = (u_int)_estack;

    if (!at(top - 84, top - 88) || !at(top - 256, top - 256) ||
        !at(top - 260, top) || !at(0, top) || !at(top + 8, top))
        return 17;
    return 0;
}
"""

START = """\
.syntax unified
.thumb
.text
.globl _start
.thumb_func
_start:
    bl main
    movs r7, #1
    svc #0
"""


def cut(source, first, after, label):
    """The text from the anchor first up to the anchor after (None: the end)."""
    if source.count(first) != 1:
        raise SystemExit(f"FAIL panic-qemu: {label}: anchor {first!r}")
    start = source.index(first)
    if after is None:
        return source[start:]
    return source[start:source.index(after, start)]


def sources():
    def read(name):
        return (ROOT / name).read_text(encoding="utf-8")

    prf = read("sys/kern/subr_prf.c")
    boot = cut(read("sys/arch/rp2040/rp2040/machdep.c"),
               "void\nboot(dev_t dev __unused", "\n}\n", "boot") + "\n}\n"
    disk = read("sys/arch/rp2040/dev/flash.c")
    ready = cut(disk, "static int\nfl_checkpoint(void)\n{", "\n}\n", "map sync") + "\n}\n"
    flash = cut(disk, "#ifdef FLASH_ROOT_FTL\n/*\n * The checkpoint panic() forces",
                "\n}\n#endif\n", "checkpoint") + "\n}\n#endif\n"
    body = cut(prf, "#ifdef PANIC_ENTRY\n", "#else\nvoid\npanic(", "panic_body")
    body = body.removeprefix("#ifdef PANIC_ENTRY\n")
    switch = cut(read("sys/arch/rp2040/rp2040/panic.c"),
                 "__attribute__((used)) static u_int", None, "switch")
    fault = read("sys/arch/rp2040/rp2040/fault.c")
    release = cut(fault, "\tif (fault_lr != 0xfffffffdUL)\n\t\tpanic_release();", "\n\n",
                  "fault release").lstrip() + "\n"
    report = cut(fault, "\tif (fault_lr != 0xfffffffdUL)\n\t\tpanic_body(", "\n\n",
                 "fault panic").lstrip() + "\n"
    return {"release": release, "report": report, "switch": switch, "body": body,
            "boot": boot, "ready": ready, "flash": flash}


GUARD = "#ifdef FLASH_ROOT_FTL\n"
CHECKPOINT = GUARD + "    if (first)\n        fl_panic_checkpoint();\n#endif\n"
MESSAGE = '    printf ("panic: %s\\n", s);\n'
CPSID = '"\tcpsid\ti\t\t\\n\\t"\n'
PUSH = '"\tpush\t{r5, r6}\t\\n\\t"\n'
RELEASE = '"\tbl\tpanic_release\t\\n\\t"\n'

# name, ((source, old, new), ...), scenario, the status the mutant must give
MUTANTS = (
    ("dump dropped", (("boot", "(*dump)(dumpdev);", ";"),), 0, 22),
    ("dump after the halt message",
     (("boot", "(*dump)(dumpdev);", ";"),
      ("boot", 'printf("halted\\n");', 'printf("halted\\n");\n    (*dump)(dumpdev);')), 0, 22),
    ("sync restored",
     (("body", "RB_HALT | RB_DUMP | RB_NOSYNC", "RB_HALT | RB_DUMP"),), 0, 12),
    ("checkpoint with the scratch owned",
     (("flash", " ||\n\t    flscratch_owner != FLS_FREE", ""),), 1, 13),
    ("checkpoint asked with open flags",
     (("flash", "(caddr_t)&error, 0)", "(caddr_t)&error, 1)"),), 0, 13),
    ("map not ready checkpoints",
     (("ready", "\tif (!flmap_ready)\n\t\treturn 0;\n", ""),), 5, 13),
    ("guard release dropped", (("switch", RELEASE, ""),), 0, 14),
    ("guard release after the message",
     (("switch", RELEASE, ""),
      ("body", MESSAGE, MESSAGE + "    panic_release();\n")), 0, 14),
    ("fault release dropped",
     (("release", "panic_release();", "(void)0;"),), 4, 14),
    ("checkpoint failure unreported",
     (("flash", "if (flioctl(", "(void)(flioctl("),
      ("flash", '== 0 &&\n\t    error != 0)\n\t\tprintf("panic: flash checkpoint failed\\n");',
       "== 0 && error != 0);")), 6, 23),
    ("second panic checkpoints",
     (("body", CHECKPOINT, GUARD + "    fl_panic_checkpoint();\n#endif\n"),), 3, 13),
    ("checkpoint before the message",
     (("body", MESSAGE + CHECKPOINT, CHECKPOINT + MESSAGE),), 0, 20),
    ("restart dropped",
     (("switch", '"\tmov\tsp, r0\t\t\\n\\t"\n' + PUSH, PUSH),), 0, 15),
    ("stack misaligned",
     (("switch", PUSH, PUSH + '"\tsub\tsp, #4\t\\n\\t"\n'),), 0, 18),
    ("interrupts left unmasked", (("switch", CPSID, ""),), 0, 19),
    ("raising SP and LR dropped", (("switch", PUSH, ""),), 0, 21),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gcc", required=True)
    parser.add_argument("--qemu", default="qemu-arm")
    args = parser.parse_args()
    good = sources()
    objdump = subprocess.run([args.gcc, "-print-prog-name=objdump"], check=True,
                             capture_output=True, text=True).stdout.strip()
    with tempfile.TemporaryDirectory(prefix="gizmobsd-panic-qemu-") as temporary:
        directory = Path(temporary)
        (directory / "start.S").write_text(START, encoding="utf-8")

        def run(text, scenario):
            (directory / "panic.c").write_text(text, encoding="utf-8")
            binary = directory / "panic"
            subprocess.run([args.gcc, *FLAGS, f"-DSCENARIO={scenario}", "-nostdlib",
                            "-static", "-Wl,--build-id=none", "-Wl,-z,noexecstack",
                            "-Wl,--fatal-warnings", "-Wl,-Ttext=0x20000",
                            str(directory / "start.S"), str(directory / "panic.c"),
                            "-lgcc", "-o", str(binary)], check=True)
            # qemu-user ignores CPSID, so the masking is read from the object.
            if "PANIC_ENTRY" in text and not masked(binary):
                return 19
            return subprocess.run([args.qemu, "-cpu", "cortex-m0", str(binary)],
                                  check=False, timeout=30).returncode

        def masked(binary):
            listing = subprocess.run(
                [objdump, "-d", "--no-show-raw-insn", "--disassemble=panic", str(binary)],
                check=True, capture_output=True, text=True).stdout
            lines = listing.split("<panic>:\n", 1)[1].splitlines()
            return lines[0].split(":", 1)[1].split() == ["cpsid", "i"]

        def panel(parts, ftl=True, sd=True):
            defines = ("#define PICOCALC_ENABLED\n#define UARTUSB_ENABLED\n"
                       "#define CORE1\n")
            # boot() is compiled without the USB console and with the key wait.
            option = (("#define FLASH_ROOT_FTL\n" if ftl else "") +
                      ("#define SD_ENABLED\n" if sd else ""))
            return (option + PREFIX + "#define HALTREBOOT\n#define PICOCALC_ENABLED\n" +
                    parts["boot"] + defines + "#define PANIC_ENTRY\n" +
                    parts["ready"] + parts["flash"] + parts["body"] + parts["switch"] +
                    SUFFIX.replace("FAULT_BRANCHES\n", "    " + parts["release"] +
                                   "    " + parts["report"]))

        def check(label, got, want):
            if got != want:
                raise SystemExit(f"FAIL panic-qemu: {label}: exit {got} "
                                 f"({REASONS.get(got, 'crash')}), expected {want} "
                                 f"({REASONS[want]})")

        for scenario, label in enumerate(SCENARIOS):
            check(label, run(panel(good), scenario), 0)
            check(f"{label}, no SD driver", run(panel(good, sd=False), scenario), 0)
        for scenario, label in SD_SCENARIOS:
            check(label, run(panel(good, ftl=False), scenario), 0)
        check("restart point", run(PICO + good["switch"] + PICO_MAIN, 0), 0)
        unguarded = dict(good, body=good["body"].replace(
            CHECKPOINT, "    if (first)\n        fl_panic_checkpoint();\n", 1))
        if unguarded["body"] == good["body"]:
            raise SystemExit("FAIL panic-qemu: mutant SD root checkpoints: boundary")
        check("mutant SD root checkpoints", run(panel(unguarded, ftl=False), 0), 13)
        print(f"rejected: SD root checkpoints: {REASONS[13]}")
        for name, edits, scenario, want in MUTANTS:
            mutant = dict(good)
            for part, old, new in edits:
                if mutant[part].count(old) != 1:
                    raise SystemExit(f"FAIL panic-qemu: mutant {name}: boundary")
                mutant[part] = mutant[part].replace(old, new, 1)
            check(f"mutant {name}", run(panel(mutant), scenario), want)
            print(f"rejected: {name}: {REASONS[want]}")
    print("PASS panic-qemu: scenarios and mutants")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
