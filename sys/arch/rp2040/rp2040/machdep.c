/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)machdep.c	2.4 (2.11BSD) 1999/9/13
 */

#include <sys/param.h>
#include <sys/dir.h>
#include <sys/inode.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/fs.h>
#include <sys/map.h>
#include <sys/buf.h>
#include <sys/file.h>
#include <sys/clist.h>
#include <sys/callout.h>
#include <sys/reboot.h>
#include <sys/msgbuf.h>
#include <sys/namei.h>
#include <sys/mount.h>
#include <sys/systm.h>
#include <sys/config.h>
#include <sys/tty.h>

#include <machine/fault.h>
#include <machine/board.h>

#include <machine/intr.h>
#include <machine/mpuvar.h>
#include <machine/scb.h>
#include <machine/usercopy.h>
#include <machine/watchdog.h>

#ifdef CORE1
#include <rp2040/rp2040/core1.h>

#define	SYSCFG_BASE		0x40004000UL
#define	SYSCFG_PROC0_NMI_MASK	0x00
#endif

#include <rp2040/dev/uart.h>
#include <rp2040/dev/usb.h>
#include <rp2040/dev/flash.h>
#ifdef PICOCALC_ENABLED
#include <rp2040/dev/picocalc.h>
#endif
#ifdef PSRAM_ENABLED
#include <rp2040/dev/psram_xfer.h>
#endif
#ifdef SD_ENABLED
#include <sys/kernel.h>
#include <machine/dump.h>
#include <rp2040/dev/sd.h>
#endif

#define	MREG32(a)		(*(volatile u_int *)(a))

/*
 * Kernel-specific uses of LEDs and buttons provided by the
 * board support package and defined in the kernel Config.
 * LED activity indicators: TTY, SWAP, DISK, KERNEL
 * User Button: Enter single user mode when pressed during boot.
 */
#if defined(BSP) && defined(BSP_LED_TTY)
#define LED_TTY_INIT()		BSP_LED_Init(BSP_LED_TTY)
#define LED_TTY_ON()		BSP_LED_On(BSP_LED_TTY)
#define LED_TTY_OFF()		BSP_LED_Off(BSP_LED_TTY)
#else
#define LED_TTY_INIT()		/* Nothing. */
#define LED_TTY_ON()		/* Nothing. */
#define LED_TTY_OFF()		/* Nothing. */
#endif

#if defined(BSP) && defined(BSP_LED_SWAP)
#define LED_SWAP_INIT()		BSP_LED_Init(BSP_LED_SWAP)
#define LED_SWAP_ON()		BSP_LED_On(BSP_LED_SWAP)
#define LED_SWAP_OFF()		BSP_LED_Off(BSP_LED_SWAP)
#else
#define LED_SWAP_INIT()		/* Nothing. */
#define LED_SWAP_ON()		/* Nothing. */
#define LED_SWAP_OFF()		/* Nothing. */
#endif

#if defined(BSP) && defined(BSP_LED_DISK)
#define LED_DISK_INIT()		BSP_LED_Init(BSP_LED_DISK)
#define LED_DISK_ON()		BSP_LED_On(BSP_LED_DISK)
#define LED_DISK_OFF()		BSP_LED_Off(BSP_LED_DISK)
#else
#define LED_DISK_INIT()		/* Nothing. */
#define LED_DISK_ON()		/* Nothing. */
#define LED_DISK_OFF()		/* Nothing. */
#endif

#if defined(BSP) && defined(BSP_LED_KERNEL)
#define LED_KERNEL_INIT()	BSP_LED_Init(BSP_LED_KERNEL)
#define LED_KERNEL_ON()		BSP_LED_On(BSP_LED_KERNEL)
#define LED_KERNEL_OFF()	BSP_LED_Off(BSP_LED_KERNEL)
#else
#define LED_KERNEL_INIT()	/* Nothing. */
#define LED_KERNEL_ON()		/* Nothing. */
#define LED_KERNEL_OFF()	/* Nothing. */
#endif

/*
 * The Pico's only button is BOOTSEL, wired to the flash chip select, so
 * reading it means floating that pin for a moment; see bootsel_pressed.
 */
#define BUTTON_USER_INIT()	/* Nothing. */
#define BUTTON_USER_PRESSED()	bootsel_pressed()

char	machine[] = MACHINE;		/* from <machine/machparam.h> */
char	machine_arch[] = MACHINE_ARCH;	/* from <machine/machparam.h> */
/*
 * cpuidentify prints the chip ID. The read-only hw.model leaf names the
 * board when the kernel configuration does and is empty otherwise. The
 * configuration line is: options BOARD_MODEL="Vicharak Shrike Lite".
 * config(8) quotes that value for the shell, so the compiler receives the
 * words as tokens and the two macros make them a string.
 */
#ifdef BOARD_MODEL
#define	BOARD_MODEL_STRING(words)	#words
#define	BOARD_MODEL_EXPAND(words)	BOARD_MODEL_STRING(words)
char	cpu_model[] = BOARD_MODEL_EXPAND(BOARD_MODEL);
#else
char	cpu_model[] = "";
#endif

int	hz = HZ;
int	usechz = (1000000L + HZ - 1) / HZ;

#ifdef TIMEZONE
struct timezone		tz = { TIMEZONE, DST };
#else
struct timezone		tz = { 8 * 60, 1 };
#endif

int			nproc = NPROC;

struct namecache	namecache[NNAMECACHE];
/*
 * File-system code reads superblocks, inodes and directory entries out of
 * the buffer cache with word and doubleword loads, so its memory takes the
 * alignment of the widest of them; a character array alone would let the
 * link place it at any address.
 */
_Alignas(8) char	bufdata[NBUF * MAXBSIZE];
struct inode		inode[NINODE];
struct callout		callout[NCALL];
struct mount		mount[NMOUNT];
struct buf		buf[NBUF], bfreelist[BQUEUES];
#ifndef LINEAR_BUFFER_CACHE
struct bufhd		bufhash[BUFHSZ];
#endif
/* CROUND masks clist pointers, so cfree starts on a full block boundary. */
_Alignas(sizeof(struct cblock)) struct cblock cfree[NCLIST];
struct proc		proc[NPROC];
/* P_realtick and P_realitick occupy the alignment holes of p_alive. */
_Static_assert(sizeof(struct proc) == 100,
    "the ITIMER_REAL tick fields must not grow struct proc");
struct file		file[NFILE];

/*
 * Remove the ifdef/endif to run the kernel in unsecure mode even when in
 * a multiuser state.  Normally 'init' raises the security level to 1
 * upon transitioning to multiuser.  Setting the securelevel to -1 prevents
 * the secure level from being raised by init.
 */
#ifdef PERMANENTLY_INSECURE
int	securelevel = -1;
#else
int	securelevel = 0;
#endif

struct mapent	swapent[SMAPSIZ];
#ifdef COMPACT_SWAPMAP
_Static_assert(sizeof(struct mapent) == 4,
    "compact RP2040 swap descriptors must remain four bytes");
_Static_assert(FLASH_SWAP_BYTES / FLASH_UNIT_BYTES <= (u_short)-1,
    "RP2040 raw swap must fit compact descriptors");
#ifdef PSRAM_ENABLED
_Static_assert(PSRAM_BYTES / DEV_BSIZE <= (u_short)-1,
    "PSRAM swap must fit compact descriptors");
#endif
#endif
struct map	swapmap[1] = {
	{ swapent,
	  &swapent[SMAPSIZ - 1],
	  "swapmap", 0, 0, 0 },
};

int	waittime = -1;

#ifdef SD_ENABLED
/*
 * The crash dump of machine/dump.h: the panic message, kernel RAM from the
 * start of .data to the end of the SwapRAM pool, and both u areas, written
 * by sddump() to the dump partition of the SD card. sdprobe() sets dumpdev
 * on a PicoCalc; on any other board it stays NODEV and boot() never calls
 * this. __kernel_ram_used_end is kern.ldscript's end of bss or pool.
 */
extern char _sdata[], __kernel_ram_used_end[];

static int
dumpsys(dev_t dev)
{
	const char *msg = panicstr != NULL ? panicstr : "reboot";
	struct dump_span span[4];

	span[0].kind = DUMP_SEG_MESSAGE;
	span[0].addr = msg;
	span[0].bytes = strlen(msg);
	span[1].kind = DUMP_SEG_KERNEL_DATA;
	span[1].addr = _sdata;
	span[1].bytes = __kernel_ram_used_end - _sdata;
	span[2].kind = DUMP_SEG_UAREA;
	span[2].addr = &u0;
	span[2].bytes = USIZE;
	span[3].kind = DUMP_SEG_UAREA;
	span[3].addr = &u;
	span[3].bytes = USIZE;
	return sddump(dev, span, 4, image_crc, time.tv_sec);
}

int (*dump)(dev_t) = dumpsys;
#else
static int
nodump(dev_t dev __unused)
{
	printf("\ndumping to dev %o off %ld: not implemented\n",
	    dumpdev, dumplo);

	return 0;
}

int (*dump)(dev_t) = nodump;
#endif

dev_t	pipedev;
daddr_t	dumplo = (daddr_t)1024;


/*
 * RP2040 clock, reset, and pin hardware, datasheet chapters 2.14 to 2.19.
 */
#define	RESETS_BASE		0x4000c000UL
#define	RESETS_RESET		0x0
#define	RESETS_DONE		0x8
#define	RESETS_SET		0x2000		/* Atomic set alias. */
#define	RESETS_CLR		0x3000		/* Atomic clear alias. */
#define	RESETS_BUSCTRL		(1UL << 1)
#define	RESETS_PLL_SYS		(1UL << 12)
#define	RESETS_PLL_USB		(1UL << 13)
#define	RESETS_IO_BANK0		(1UL << 5)
#define	RESETS_PADS_BANK0	(1UL << 8)
#define	RESETS_SYSINFO		(1UL << 19)
#define	RESETS_TIMER		(1UL << 21)

/*
 * The watchdog block divides clk_ref down to the 1 MHz tick that both the
 * timer and SysTick's external clock count. Datasheet section 4.6.4: the
 * timer does not count until this tick runs. Twelve cycles of the 12 MHz
 * crystal make one microsecond.
 */
#define	WATCHDOG_TICK_ENABLE	(1UL << 9)
#define	WATCHDOG_TICK_CYCLES	12

#define	ROSC_BASE		0x40060000UL
#define	ROSC_RANDOMBIT		0x1c

/* "SWP" plus one sector index in the low byte. */
#define	SWAP_CURSOR_TAG		0x53575000UL
#define	SWAP_CURSOR_TAG_MASK	0xffffff00UL

/*
 * Watchdog scratch0 preserves the next-fit position across a software reset.
 * A cold boot rejects an untagged word and uses bounded ROSC rejection
 * sampling, spreading the first allocation without adding an SRAM table or
 * writing flash metadata.  Boot ROM custom reboot state occupies scratch4-7,
 * so scratch0 has a separate owner.
 */
void
swap_cursor_init(u_int blocks)
{
	u_int index, sample, sectors, scratch, tries;

	sectors = (blocks - SWAP_IMAGE_ALIGN) / SWAP_IMAGE_ALIGN;
	scratch = MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH0);
	index = scratch & 0xff;
	if ((scratch & SWAP_CURSOR_TAG_MASK) != SWAP_CURSOR_TAG ||
	    index >= sectors) {
		index = 0;
		for (tries = 0; tries < 8; tries++) {
			sample = 0;
			for (u_int bit = 0; bit < 7; bit++)
				sample = (sample << 1) |
				    (MREG32(ROSC_BASE + ROSC_RANDOMBIT) & 1);
			if (sample < sectors) {
				index = sample;
				break;
			}
		}
	}
	swapnext = SWAP_IMAGE_ALIGN + index * SWAP_IMAGE_ALIGN;
	swap_cursor_publish(swapnext);
}

void
swap_cursor_publish(size_t next)
{
	u_int index;

	if (next < SWAP_IMAGE_ALIGN || next > nswap ||
	    (next & (SWAP_IMAGE_ALIGN - 1)) != 0)
		index = 0;
	else if (next == nswap)
		index = 0;
	else
		index = (next - SWAP_IMAGE_ALIGN) / SWAP_IMAGE_ALIGN;
	/*
	 * The sector index is one byte of the scratch word. fl1 has 95
	 * sectors; the PSRAM and a card partition have more, and a folded
	 * index only moves where the next boot starts allocating.
	 */
	index &= 0xff;
	MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH0) = SWAP_CURSOR_TAG | index;
}

#define	XOSC_BASE		0x40024000UL
#define	XOSC_CTRL		0x00
#define	XOSC_STATUS		0x04
#define	XOSC_STARTUP		0x0c
#define	XOSC_CTRL_FREQ_1_15MHZ	0xaa0UL
#define	XOSC_CTRL_ENABLE	(0xfabUL << 12)
#define	XOSC_STATUS_STABLE	(1UL << 31)

#define	PLL_SYS_BASE		0x40028000UL
#define	PLL_USB_BASE		0x4002c000UL
#define	PLL_CS			0x00
#define	PLL_PWR			0x04
#define	PLL_FBDIV_INT		0x08
#define	PLL_PRIM		0x0c
#define	PLL_CS_LOCK		(1UL << 31)
#define	PLL_PWR_PD		(1UL << 0)
#define	PLL_PWR_POSTDIVPD	(1UL << 3)
#define	PLL_PWR_VCOPD		(1UL << 5)

#define	CLOCKS_BASE		0x40008000UL
#define	CLK_GPOUT_CTRL(n)	(0x0c * (n))	/* clk_gpout0-3. */
#define	CLK_REF_CTRL		0x30
#define	CLK_REF_CTRL_SRC	(3UL << 0)	/* Glitchless mux source. */
#define	CLK_REF_CTRL_SRC_XOSC	(2UL << 0)
#define	CLK_REF_SELECTED	0x38
#define	CLK_SYS_CTRL		0x3c
#define	CLK_SYS_CTRL_SRC_AUX	(1UL << 0)	/* Glitchless mux: aux, not ref. */
#define	CLK_SYS_DIV		0x40
#define	CLK_DIV_INT_1		(1UL << 8)	/* Integer divisor 1, no fraction. */
#define	CLK_SYS_SELECTED	0x44
#define	CLK_PERI_CTRL		0x48
#define	CLK_PERI_ENABLE		(1UL << 11)
#define	CLK_USB_CTRL		0x54
#define	CLK_USB_ENABLE		(1UL << 11)	/* Aux source 0 is PLL_USB. */
#define	CLK_ADC_CTRL		0x60
#define	CLK_RTC_CTRL		0x6c
#define	CLK_ENABLE		(1UL << 11)	/* ENABLE of every aux-only clock. */

#define	IO_QSPI_BASE		0x40018000UL
#define	IO_QSPI_SS_CTRL		0x0c		/* GPIO_QSPI_SS control. */
#define	IO_QSPI_OEOVER_MASK	(3UL << 12)
#define	IO_QSPI_OEOVER_DISABLE	(2UL << 12)	/* Output disabled: floats. */
#define	SIO_GPIO_HI_IN		0x08
#define	SIO_QSPI_SS_BIT		(1UL << 1)

#define	SIO_BASE		0xd0000000UL
#define	SIO_GPIO_OUT_SET	0x14
#define	SIO_GPIO_OUT_CLR	0x18
#define	SIO_GPIO_OE_SET		0x24

#define	IO_BANK0_BASE		0x40014000UL
#define	IO_BANK0_CTRL(n)	(0x004 + 8 * (n))
#define	GPIO_FUNC_SIO		5

#define	PADS_BANK0_BASE		0x4001c000UL
#define	PADS_BANK0_GPIO(n)	(0x04 + 4 * (n))
#define	PADS_OD			(1UL << 7)

/*
 * The Pico carries one LED, on GP25. A kernel configuration for a board
 * whose LED sits on another pin names it (options "LED_GPIO=4").
 */
#ifndef LED_GPIO
#define	LED_GPIO		25
#endif

#define	SYSINFO_BASE		0x40000000UL
#define	SYSINFO_CHIP_ID		0x00

#define	AIRCR_VECTKEY		0x05fa0000UL	/* AIRCR write key. */
#define	AIRCR_SYSRESETREQ	(1UL << 2)

#define	TIMER_BASE		0x40054000UL
#define	TIMER_TIMERAWL		0x28		/* Free-running microseconds. */

static void
rp_reset(u_int mask)
{
	MREG32(RESETS_BASE + RESETS_SET + RESETS_RESET) = mask;
}

static void
rp_unreset(u_int mask)
{
	MREG32(RESETS_BASE + RESETS_CLR + RESETS_RESET) = mask;
	while ((MREG32(RESETS_BASE + RESETS_DONE) & mask) != mask)
		continue;
}

/*
 * SystemInit()
 *
 * Called from Reset_Handler in locore0.S before main, where the STM32 tree
 * reaches system_stm32f4xx.c in the ST HAL. Only one thing has to happen
 * this early on the RP2040: point the vector table at the kernel's own.
 *
 * The boot ROM's second stage already writes this register with the same
 * value when it vectors into a flash image, so the store is usually a
 * rewrite. It is done anyway, because an image entered any other way, by a
 * chain loader or loaded straight into SRAM, arrives with VTOR still naming
 * whatever the previous image left. Clocks are not touched here; startup()
 * raises them once the kernel is running.
 */
extern u_int g_pfnVectors[];

void
SystemInit(void)
{
	SCB_REG32(SCB_VTOR) = (u_int)g_pfnVectors;
	arm_dsb();
	arm_isb();
}

/*
 * Bring the system clock up to CPU_KHZ.
 *
 * The STM32 edition programs RCC: enable HSE, set flash latency, configure
 * the PLL, switch SYSCLK. The RP2040 sequence differs in kind, so this is
 * written against its register map rather than ported. The Pico carries a
 * 12 MHz crystal; multiplying by 125 gives a 1500 MHz VCO, and dividing by
 * six and then two gives the 125 MHz the SDK also selects.
 *
 * The sequence assumes nothing about the clocks it inherits. From cold reset
 * clk_sys runs from clk_ref and both PLLs are held in reset, but a kernel
 * started by another image (the PicoCalc UF2 loader's stage, a pico-sdk
 * program) or by a warm AIRCR reset, which leaves the clocks block running,
 * may find clk_sys on PLL_SYS and the aux-only clocks enabled. A PLL's
 * output may not be used while its dividers change (datasheet 2.15.2), so
 * every consumer leaves a PLL before the PLL is reset and reprogrammed by
 * the 2.18.3 sequence: clk_sys through its glitchless mux, polled through
 * SELECTED, and clk_peri, clk_usb, clk_adc, clk_rtc and clk_gpout0-3,
 * which have only an aux mux, by clearing ENABLE and waiting out two
 * source cycles (2.15.3.2). The kernel uses neither the ADC, the RTC nor a
 * GPOUT pin, so those stay stopped, as cold reset leaves them.
 */
static void
SystemClock_Config(void)
{
	volatile int i;

	/* Start the crystal oscillator and wait for it to settle. */
	MREG32(XOSC_BASE + XOSC_STARTUP) = 47;	/* About 1 ms. */
	MREG32(XOSC_BASE + XOSC_CTRL) =
	    XOSC_CTRL_FREQ_1_15MHZ | XOSC_CTRL_ENABLE;
	while ((MREG32(XOSC_BASE + XOSC_STATUS) & XOSC_STATUS_STABLE) == 0)
		continue;

	/*
	 * Run the reference clock from the crystal. Only the glitchless mux
	 * source changes, so an aux source an earlier image selected does
	 * not change under the generator while the mux leaves it.
	 */
	MREG32(CLOCKS_BASE + CLK_REF_CTRL) =
	    (MREG32(CLOCKS_BASE + CLK_REF_CTRL) & ~CLK_REF_CTRL_SRC) |
	    CLK_REF_CTRL_SRC_XOSC;
	while (MREG32(CLOCKS_BASE + CLK_REF_SELECTED) != (1UL << 2))
		continue;

	/* Start the microsecond tick, then the timer that counts it. */
	MREG32(WATCHDOG_BASE + WATCHDOG_TICK) =
	    WATCHDOG_TICK_ENABLE | WATCHDOG_TICK_CYCLES;
	/*
	 * BUSCTRL holds the bus performance counters machdep.bus_perfctr
	 * reads; its registers answer only out of reset.
	 */
	rp_unreset(RESETS_TIMER | RESETS_SYSINFO | RESETS_BUSCTRL);

	/*
	 * Run clk_sys from clk_ref, undivided, and stop the aux-only clocks,
	 * clk_gpout0-3 among them. The SRC bit alone changes first, so the aux
	 * source in use does not change under the generator. The wait spans
	 * at least 256 cycles of the 12 MHz clk_sys here (four or more per
	 * pass), about 21 us, which is two cycles of any source of 100 kHz or
	 * more: every internal source (the ring oscillator runs at about
	 * 1.8 MHz at its lowest) and any GPIN clock that fast. A slower GPIN
	 * source would need a longer wait; no GizmoBSD board drives one.
	 */
	MREG32(CLOCKS_BASE + CLK_SYS_CTRL) &= ~CLK_SYS_CTRL_SRC_AUX;
	while (MREG32(CLOCKS_BASE + CLK_SYS_SELECTED) != (1UL << 0))
		continue;
	MREG32(CLOCKS_BASE + CLK_SYS_DIV) = CLK_DIV_INT_1;
	MREG32(CLOCKS_BASE + CLK_PERI_CTRL) &= ~CLK_ENABLE;
	MREG32(CLOCKS_BASE + CLK_USB_CTRL) &= ~CLK_ENABLE;
	MREG32(CLOCKS_BASE + CLK_ADC_CTRL) &= ~CLK_ENABLE;
	MREG32(CLOCKS_BASE + CLK_RTC_CTRL) &= ~CLK_ENABLE;
	for (i = 0; i < 4; i++)
		MREG32(CLOCKS_BASE + CLK_GPOUT_CTRL(i)) &= ~CLK_ENABLE;
	for (i = 0; i < 64; i++)
		continue;

	/*
	 * Program the system PLL from reset: 12 * 125 / (6 * 2) == 125 MHz.
	 * The reset returns the PLL to its powered-down state whatever an
	 * earlier image left in it. Datasheet 2.18.3 order, for both PLLs:
	 * feedback divider, VCO power, lock, post dividers, their power.
	 */
	rp_reset(RESETS_PLL_SYS);
	rp_unreset(RESETS_PLL_SYS);
	MREG32(PLL_SYS_BASE + PLL_FBDIV_INT) = 125;
	MREG32(PLL_SYS_BASE + PLL_PWR) &= ~(PLL_PWR_PD | PLL_PWR_VCOPD);
	while ((MREG32(PLL_SYS_BASE + PLL_CS) & PLL_CS_LOCK) == 0)
		continue;
	MREG32(PLL_SYS_BASE + PLL_PRIM) = (6UL << 16) | (2UL << 12);
	MREG32(PLL_SYS_BASE + PLL_PWR) &= ~PLL_PWR_POSTDIVPD;

	/*
	 * Switch clk_sys onto the PLL. The aux source is set while the
	 * glitchless mux still selects clk_ref; source 1 then selects the
	 * auxiliary mux, whose source 0 is the system PLL.
	 */
	MREG32(CLOCKS_BASE + CLK_SYS_CTRL) = 0;
	MREG32(CLOCKS_BASE + CLK_SYS_CTRL) = CLK_SYS_CTRL_SRC_AUX;
	while (MREG32(CLOCKS_BASE + CLK_SYS_SELECTED) != (1UL << 1))
		continue;

	/*
	 * The peripheral clock, which the UART divides for its baud rate. The
	 * aux source (0, clk_sys) is set while the generator is stopped, and
	 * the generator is enabled after it.
	 */
	MREG32(CLOCKS_BASE + CLK_PERI_CTRL) = 0;
	MREG32(CLOCKS_BASE + CLK_PERI_CTRL) = CLK_PERI_ENABLE;

	/*
	 * The USB PLL: 12 * 100 / (5 * 5) == 48 MHz, the rate the USB
	 * controller requires of clk_usb (datasheet 4.1.2.1).
	 */
	rp_reset(RESETS_PLL_USB);
	rp_unreset(RESETS_PLL_USB);
	MREG32(PLL_USB_BASE + PLL_FBDIV_INT) = 100;
	MREG32(PLL_USB_BASE + PLL_PWR) &= ~(PLL_PWR_PD | PLL_PWR_VCOPD);
	while ((MREG32(PLL_USB_BASE + PLL_CS) & PLL_CS_LOCK) == 0)
		continue;
	MREG32(PLL_USB_BASE + PLL_PRIM) = (5UL << 16) | (5UL << 12);
	MREG32(PLL_USB_BASE + PLL_PWR) &= ~PLL_PWR_POSTDIVPD;
	MREG32(CLOCKS_BASE + CLK_USB_CTRL) = 0;
	MREG32(CLOCKS_BASE + CLK_USB_CTRL) = CLK_USB_ENABLE;

	/* The LED is a plain output driven from the single-cycle IO block. */
	rp_unreset(RESETS_IO_BANK0 | RESETS_PADS_BANK0);
	MREG32(PADS_BANK0_BASE + PADS_BANK0_GPIO(LED_GPIO)) &= ~PADS_OD;
	MREG32(IO_BANK0_BASE + IO_BANK0_CTRL(LED_GPIO)) = GPIO_FUNC_SIO;
	MREG32(SIO_BASE + SIO_GPIO_OE_SET) = 1UL << LED_GPIO;
}

/*
 * Read the BOOTSEL button. It is the flash chip select, pulled up on the
 * board and pulled low by the button, so the pad's output is disabled for
 * a moment and the level sampled through SIO. Flash is unreachable while
 * the select floats, which is why this runs from RAM with interrupts
 * masked and makes zero calls. startup() is its only caller, before core 1 is
 * launched; a caller after that point has to declare the window through
 * watchdog_site(), which withdraws the NMI route core 1 uses. The sequence
 * is the Pico SDK's picoboard/button example, written against the IO_QSPI
 * and SIO registers.
 */
static __ramfunc int
bootsel_pressed(void)
{
	volatile u_int *ctrl = (volatile u_int *)(IO_QSPI_BASE + IO_QSPI_SS_CTRL);
	volatile int i;
	u_int saved, level;
	int s;

	s = splhigh();
	saved = *ctrl;
	*ctrl = (saved & ~IO_QSPI_OEOVER_MASK) | IO_QSPI_OEOVER_DISABLE;
	for (i = 0; i < 1000; i++)
		continue;	/* Let the pull-up settle. */
	level = MREG32(SIO_BASE + SIO_GPIO_HI_IN);
	*ctrl = saved;
	splx(s);
	return (level & SIO_QSPI_SS_BIT) == 0;
}

/*
 * Report the chip. The STM32 edition reads a device and revision id from the
 * debug block and prints a part name. The RP2040 publishes one identifier in
 * SYSINFO holding a manufacturer, a part number, and a revision, so the
 * fields are reported as the hardware defines them.
 */
static void
cpuidentify(void)
{
	u_int chip_id, part, rev, mfr;

	chip_id = MREG32(SYSINFO_BASE + SYSINFO_CHIP_ID);
	mfr  = chip_id & 0x00000fff;
	part = (chip_id >> 12) & 0x0000ffff;
	rev  = (chip_id >> 28) & 0x0000000f;

	printf("cpu: RP%04x rev %u, manufacturer 0x%03x\n", part, rev, mfr);
	printf("cpu: Cortex-M0+, ARMv6-M, no MMU\n");
	printf("cpu: %u MHz core, %u MHz peripheral\n",
	    (u_int)CPU_KHZ / 1000, (u_int)BUS_KHZ / 1000);
	mpu_identify();
}

u_int	watchdog_last_reason;
u_int	watchdog_last_site;
u_int	watchdog_last_arg;
u_int	watchdog_last_arg2;

#ifdef WATCHDOG_MEASURE
#define	TIMER_BASE		0x40054000UL
#define	TIMER_TIMERAWL		0x28
#endif

/*
 * Read what a reset left behind; watchdog_init() reports it and leaves the
 * counter disabled. startup() calls the capture before anything declares a
 * section, because a declared section overwrites the scratch pair.
 *
 * REASON distinguishes a watchdog fire from a forced one (datasheet 4.7.6),
 * and SCRATCH1 and SCRATCH2 hold the section the previous kernel was inside
 * with interrupts masked, if any. The scratch pair is cleared after it is
 * read so the next boot reports its own reset rather than this one's.
 *
 * WATCHDOG_MEASURE, which no configuration sets, measures the counter's
 * reach: arm at the full load, read CTRL twice across a gap the free-running
 * microsecond timer measures, disable, and report the decrement rate. The
 * armed window is those two reads, hundreds of microseconds against a load
 * of seconds, so the counter cannot reach zero inside it. That rate is what
 * a reload would have to exceed before the counter could be armed for real.
 */
void
watchdog_capture(void)
{
	watchdog_last_reason = MREG32(WATCHDOG_BASE + WATCHDOG_REASON) &
	    (WATCHDOG_REASON_TIMER | WATCHDOG_REASON_FORCE);
	watchdog_last_site = MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH1);
	watchdog_last_arg = MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH2);
	if (watchdog_last_site == WD_SITE_STALL)
		watchdog_last_arg2 = MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH3);
	MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH1) = WD_SITE_NONE;
	MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH2) = 0;
}

/* Report the captured record and disable the counter. */
void
watchdog_init(void)
{
	u_int ctrl;
#ifdef WATCHDOG_MEASURE
	u_int t0, t1, c0, c1, us, counts;
#endif

	ctrl = MREG32(WATCHDOG_BASE + WATCHDOG_CTRL);
	MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) = ctrl & ~WATCHDOG_CTRL_ENABLE;
	printf("watchdog: reason %x, last masked site %u arg %x\n",
	    watchdog_last_reason, watchdog_last_site, watchdog_last_arg);
	if (watchdog_last_site == WD_SITE_STALL)
		printf("watchdog: core 0 stalled at pc %x lr %x\n",
		    watchdog_last_arg, watchdog_last_arg2);

#ifdef WATCHDOG_MEASURE
	MREG32(PSM_BASE + PSM_WDSEL) = PSM_WDSEL_ALL_BUT_OSC;
	MREG32(WATCHDOG_BASE + WATCHDOG_LOAD) = WATCHDOG_LOAD_MAX;
	MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) = WATCHDOG_CTRL_ENABLE |
	    WATCHDOG_CTRL_PAUSE_DBG0 | WATCHDOG_CTRL_PAUSE_DBG1 |
	    WATCHDOG_CTRL_PAUSE_JTAG;
	t0 = MREG32(TIMER_BASE + TIMER_TIMERAWL);
	c0 = MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) & WATCHDOG_LOAD_MAX;
	while (MREG32(TIMER_BASE + TIMER_TIMERAWL) - t0 < 1000)
		continue;
	c1 = MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) & WATCHDOG_LOAD_MAX;
	t1 = MREG32(TIMER_BASE + TIMER_TIMERAWL);
	MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) =
	    MREG32(WATCHDOG_BASE + WATCHDOG_CTRL) & ~WATCHDOG_CTRL_ENABLE;
	us = t1 - t0;
	counts = c0 - c1;
	printf("watchdog: %u counts in %u us, load %x reaches %u ms\n",
	    counts, us, WATCHDOG_LOAD_MAX,
	    counts ? (u_int)(WATCHDOG_LOAD_MAX / counts) * us / 1000 : 0);
#endif
}

/*
 * Name the section about to mask interrupts, and clear the name on its
 * return. A reset taken between the two reports the section.
 *
 * The declared sections are the ones that take execute-in-place down, and
 * the NMI core 1 raises (rp2040/core1.c) vectors through flash, so the
 * route that makes its interrupt an NMI is withdrawn for the section and
 * restored after it. Both calls run with execute-in-place up. Core 0 is
 * the register's only writer.
 */
void
watchdog_site(u_int site, u_int arg)
{
	MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH1) = site;
	MREG32(WATCHDOG_BASE + WATCHDOG_SCRATCH2) = arg;
#ifdef CORE1
	if (core1_nmi_mask != 0)
		MREG32(SYSCFG_BASE + SYSCFG_PROC0_NMI_MASK) =
		    site != WD_SITE_NONE ? 0 : core1_nmi_mask;
#endif
}


/*
 * Machine dependent startup code.
 */
void
startup(void)
{
	SystemClock_Config();

	/*
	 * Before the first declared section: usbinit() reads the flash
	 * chip's identity, which names its own section in the scratch pair.
	 */
	watchdog_capture();

#ifdef UARTUSB_ENABLED
	/* The console first, so everything after it can be read. */
	usbinit();
#endif

	/*
	 * The STM32 edition enables the MemManage, BusFault, and UsageFault
	 * handlers here. ARMv6-M lacks all of them: HardFault is the only
	 * fault exception, and it is always enabled.
	 *
	 * System exception priorities live in SHPR2 and SHPR3 rather than the
	 * NVIC array, so they are set through arm_set_exception_priority.
	 */
	arm_set_exception_priority(EXC_PENDSV, IPLTOREG(IPL_PENDSV));
	arm_set_exception_priority(EXC_SVCALL, IPLTOREG(IPL_SVCALL));

	/* SysTick is a system exception, not an NVIC interrupt. */
	arm_set_exception_priority(EXC_SYSTICK, IPLTOREG(IPL_SYSTICK));

	physmem = 264 * 1024;		/* Six SRAM banks, 264 kbytes. */

	/*
	 * conf/RP2040.ld's USERRAM and machparam.h's USER_DATA_SIZE state the
	 * user window once each; exec admits images against the latter and
	 * the linker laid out kernel data by the former, so a mismatch would
	 * let a process overrun the kernel's own bss.
	 */
	if ((size_t)__user_data_end - (size_t)__user_data_start !=
	    USER_DATA_SIZE)
		panic("R04");

	/*
	 * The window the check above confirmed is what the MPU admits to
	 * unprivileged code; mpu.c states the map. Programmed here, before
	 * locore0.S drops to nPRIV for icode, so no user instruction runs
	 * unchecked.
	 */
	mpu_init();

	/*
	 * Configure LED pins.
	 */
	LED_TTY_INIT();			/* Green.   Terminal i/o */
	LED_SWAP_INIT();		/* Orange.  Auxiliary swap */
	LED_DISK_INIT();		/* Red.	    Disk i/o */
	LED_KERNEL_INIT();		/* Blue.    Kernel activity */

	LED_TTY_ON();
	LED_SWAP_ON();
	LED_DISK_ON();
	LED_KERNEL_ON();

	LED_TTY_OFF();
	LED_SWAP_OFF();
	LED_DISK_OFF();
	LED_KERNEL_OFF();

	led_control(LED_ALL, 1);
	led_control(LED_ALL, 0);

	/*
	 * Configure User Button.
	 */
	BUTTON_USER_INIT();

	/*
	 * Early setup for console devices.
	 */
#if defined(UART_ENABLED) || defined(UART0_ENABLED)
	uartinit(0);
#endif

	/*
	 * Fix the writable flash end from the PicoCalc loader's stamp, and
	 * restore the XIP clock divider its second stage lowered, before any
	 * device can write flash.
	 */
	flash_limit_init();

	/*
	 * When User button is pressed - boot to single user mode.
	 */
	boothowto = 0;
	if (BUTTON_USER_PRESSED()) {
		boothowto |= RB_SINGLE;
	}

	board_report();
}


/*
 * Check whether the controller has been successfully initialized.
 */
static int
is_controller_alive(struct controller_driver *driver, int unit)
{
	struct conf_ctlr *ctlr;

	/* No controller - that's OK. */
	if (driver == 0)
		return 1;

	for (ctlr = conf_ctlr_init; ctlr->ctlr_driver; ctlr++) {
		if (ctlr->ctlr_driver == driver &&
		    ctlr->ctlr_unit == unit && ctlr->ctlr_alive) {
			return 1;
		}
	}

	return 0;
}

/*
 * Configure all controllers and devices as specified
 * in the kernel configuration file.
 */
void
config(void)
{
	struct conf_ctlr *ctlr;
	const struct conf_device *dev;

	cpuidentify();
	watchdog_init();

	/* Probe and initialize controllers first. */
	for (ctlr = conf_ctlr_init; ctlr->ctlr_driver; ctlr++) {
		if ((*ctlr->ctlr_driver->d_init)(ctlr)) {
			ctlr->ctlr_alive = 1;
		}
	}

	/* Probe and initialize devices. */
	for (dev = conf_device_init; dev->dev_driver; dev++) {
		if (is_controller_alive(dev->dev_cdriver, dev->dev_ctlr)) {
			(void)(*dev->dev_driver->d_init)(dev);
		}
	}
}

/*
 * Sit and wait for something to happen...
 */
void
idle(void)
{
	/* Indicate that no process is running. */
	noproc = 1;

	/* Set SPL low so we can be interrupted. */
	int x = spl0();

	led_control(LED_KERNEL, 0);

	/* Wait for something to happen. */
	arm_dsb();
	arm_isb();
	__asm__ volatile ("wfi" ::: "memory");

	/* Restore previous SPL. */
	splx(x);
}

void
boot(dev_t dev __unused, int howto)
{
	if ((howto & RB_NOSYNC) == 0 && waittime < 0 &&
	    bfreelist[0].av_forw != NULL)
		rp2040_shutdown_sync(howto);
	(void)splhigh();
#ifdef CORE1
	/*
	 * Nothing below takes a clock tick again, and the reset this ends in
	 * would leave core 1 running.
	 */
	core1_park();
#endif
#ifdef PICOCALC_ENABLED
	printf("lcd0: render stack %u of 2048 bytes never used\n",
	    lcdcons_render_stack_free());
#endif
	if (howto & RB_BOOTLOADER) {
		/*
		 * Enter the boot ROM's USB loader (datasheet 2.8.3.1,
		 * reset_usb_boot): the board reappears as the RPI-RP2
		 * mass-storage device and takes a UF2, on any host with no
		 * driver and no tool. Argument 0 keeps every interface and
		 * lights no LED. The USB cable is about to drop, so the
		 * console is drained first. The ROM never returns.
		 */
		void (*rom_reset)(u_int, u_int);

#ifdef UARTUSB_ENABLED
		usbdrain();
#endif
		rom_reset = (void (*)(u_int, u_int))
		    rom_func_lookup(ROM_CODE('U', 'B'));
		rom_reset(0, 0);
		/* NOTREACHED */
	}
	/*
	 * panic_body() (kern/subr_prf.c) asks for RB_HALT | RB_DUMP |
	 * RB_NOSYNC, so the dump comes before the halt test and a halted
	 * panic leaves its dump too.
	 */
	if ((howto & RB_DUMP) && dumpdev != NODEV) {
		/*
		 * Take a dump of memory by calling (*dump)(),
		 * which must correspond to dumpdev.
		 * It should dump from dumplo blocks to the end
		 * of memory or to the end of the logical device.
		 */
		(*dump)(dumpdev);
	}
	if (!(howto & RB_HALT)) {
		/* Restart from dev, howto. */

		/*
		 * Reset the microcontroller. AIRCR carries a write key in its
		 * high half and rejects the write without it.
		 */
#ifdef UARTUSB_ENABLED
		usbdrain();
#endif
		arm_dsb();
		SCB_REG32(SCB_AIRCR) = AIRCR_VECTKEY | AIRCR_SYSRESETREQ;
		arm_dsb();
		for (;;)
			continue;
		/* NOTREACHED */
	}
#if defined(HALTREBOOT) && defined(UARTUSB_ENABLED)
	/*
	 * The halt messages below reach usbputc, which services the controller
	 * and would hand a key typed meanwhile to the open tty's queue; the
	 * key wait must find it in the ring.
	 */
	usbpollc(1);
#endif
	printf("halted\n");

#ifdef HALTREBOOT
	printf("press any key to reboot...\n");
	cngetc();

	/*
	 * Reset the microcontroller. AIRCR carries a write key in its high
	 * half and rejects the write without it.
	 */
#ifdef UARTUSB_ENABLED
	usbdrain();
#endif
	arm_dsb();
	SCB_REG32(SCB_AIRCR) = AIRCR_VECTKEY | AIRCR_SYSRESETREQ;
	arm_dsb();
	/* NOTREACHED */
#endif

	printf("reboot failed; spinning\n");
	for (;;) {
		arm_dsb();
		arm_isb();
		__asm__ volatile ("wfi" ::: "memory");
	}
	/* NOTREACHED */
}

/*
 * Millisecond delay routine.
 *
 * Uses SysTick, which must be configured to a 1ms timebase.
 * This is a busy-wait blocking delay, so be wise with use.
 */
void
mdelay(u_int msec)
{
	/*
	 * The STM32 edition calls the ST HAL's delay, which counts a tick the
	 * HAL maintains. Nothing here keeps one, so this spins on the
	 * always-running microsecond timer, which runs without setup.
	 */
	u_int start = MREG32(TIMER_BASE + TIMER_TIMERAWL);
	u_int usec = msec * 1000;

	while ((u_int)(MREG32(TIMER_BASE + TIMER_TIMERAWL) - start) < usec)
		continue;
}

/*
 * Control LEDs, installed on the board.
 */
/*
 * The Pico has a single LED on GP25, so every activity class lights the same
 * one. The STM32 boards carry four and map one class to each.
 */
void
led_control(int mask, int on)
{
	if (mask == 0)
		return;

	if (on)
		MREG32(SIO_BASE + SIO_GPIO_OUT_SET) = 1UL << LED_GPIO;
	else
		MREG32(SIO_BASE + SIO_GPIO_OUT_CLR) = 1UL << LED_GPIO;
}

/*
 * Increment user profiling counters.
 */
void
addupc(caddr_t pc, struct uprof *pbuf, int ticks)
{
	u_int indx;
	u_short *counter;

	if (pc < (caddr_t)pbuf->pr_off)
		return;

	indx = pc - (caddr_t)pbuf->pr_off;
	indx = (indx * pbuf->pr_scale) >> 16;
	indx &= ~1U;
	if (indx > pbuf->pr_size || pbuf->pr_size - indx < sizeof(*counter))
		return;
	counter = (u_short *)((caddr_t)pbuf->pr_base + indx);
	if (baduaddr_span((caddr_t)counter, sizeof(*counter)))
		return;

	*counter += ticks;
}

/*
 * ffs -- vax ffs instruction
 */
int
ffs(u_long mask)
{
	int cnt;

	if (mask == 0)
		return 0;
	for (cnt = 1; !(mask & 1); cnt++)
		mask >>= 1;

	return cnt;
}

/*
 * Copy a null terminated string from one point to another.
 * Returns zero on success, ENOENT if maxlength exceeded.
 * If lencopied is non-zero, *lencopied gets the length of the copy
 * (including the null terminating byte).
 */
int
copystr(caddr_t src, caddr_t dest, u_int maxlength, u_int *lencopied)
{
	caddr_t dest0 = dest;
	int error = ENOENT;

	if (maxlength != 0) {
		while ((*dest++ = *src++) != '\0') {
			if (--maxlength == 0) {
				/* Failed. */
				goto done;
			}
		}
		/* Succeeded. */
		error = 0;
	}
done:
	if (lencopied != 0)
		*lencopied = dest - dest0;

	return error;
}

/*
 * Calculate the length of a string.
 */
size_t
strlen(const char *s)
{
	const char *s0 = s;

	while (*s++ != '\0')
		;

	return s - s0 - 1;
}

/* Return nonzero unless the complete non-wrapping span is user-accessible. */
int
baduaddr_span(caddr_t addr, u_int nbytes)
{
	return !rp2040_user_span_contains((u_int)__user_data_start,
	    (u_int)USER_TOP(u.u_procp), (u_int)addr, nbytes);
}

/* Return 0 when one byte at addr is user-accessible. */
int
baduaddr(caddr_t addr)
{
	return baduaddr_span(addr, 1);
}

/*
 * Return nonzero unless the complete span is user-readable: the window, or
 * one read-only region the MPU map grants to unprivileged code
 * (mpu_user_rospan). Only transfers that read user memory may use this.
 */
int
baduaddr_rspan(caddr_t addr, u_int nbytes)
{
	if (!baduaddr_span(addr, nbytes))
		return 0;
	return !mpu_user_rospan((u_int)addr, nbytes);
}

/*
 * Return nonzero unless the complete non-wrapping span lies inside one
 * kernel region. Kernel RAM and kernel flash are separate intervals.
 */
int
badkaddr_span(caddr_t addr, u_int nbytes)
{
	if (rp2040_user_span_contains((u_int)__kernel_data_start,
	    (u_int)__kernel_data_end, (u_int)addr, nbytes))
		return 0;
	if (rp2040_user_span_contains((u_int)__kernel_flash_start,
	    (u_int)__kernel_flash_end, (u_int)addr, nbytes))
		return 0;

	return 1;
}

/* Return 0 when one byte at addr is kernel-accessible. */
int
badkaddr(caddr_t addr)
{
	return badkaddr_span(addr, 1);
}

/*
 * Insert the specified element into a queue immediately after
 * the specified predecessor element.
 */
void
insque(void *element, void *predecessor)
{
	struct que {
		struct que *q_next;
		struct que *q_prev;
	};

	struct que *e = (struct que *)element;
	struct que *prev = (struct que *)predecessor;

	e->q_prev = prev;
	e->q_next = prev->q_next;
	prev->q_next->q_prev = e;
	prev->q_next = e;
}

/*
 * Remove the specified element from the queue.
 */
void
remque(void *element)
{
	struct que {
		struct que *q_next;
		struct que *q_prev;
	};

	struct que *e = (struct que *)element;

	e->q_prev->q_next = e->q_next;
	e->q_next->q_prev = e->q_prev;
}

/*
 * Compare strings.
 */
int
strncmp(const char *s1, const char *s2, size_t n)
{
	int ret, tmp;

	if (n == 0)
		return 0;

	do {
		ret = *s1++ - (tmp = *s2++);
	} while ((ret == 0) && (tmp != 0) && --n);

	return ret;
}

/* Nonzero if pointer is not aligned on a "sz" boundary. */
#define UNALIGNED(p, sz)	((u_int)(p) & ((sz) - 1))

/*
 * The boot ROM's memcpy (MC) and memset (MS), which run 1.4 to 3.7 times
 * faster than the word loops here (docs/research/noreturn-and-rom-copy-
 * footprint.md, measured on a bare Pico). rom_fn() reads the function table
 * slot where ROM version 3, that of RP2040 B2 silicon, keeps code's entry:
 * when the slot holds code, the halfword after it is the routine's address;
 * any other ROM finds the routine through rom_func_lookup(). Both read only
 * the ROM, so the copies need neither RAM nor setup and work before
 * startup() and on either core.
 */
#define	ROM_SLOT_MS	0x8aU		/* ROM version 3 table: MS at 0x26b9. */
#define	ROM_SLOT_MC	0x92U		/* ROM version 3 table: MC at 0x261d. */
#ifndef ROM_HALF
#define	ROM_HALF(a)	(*(volatile u_short *)(a))
#endif

/*
 * Out of line, so the slot stays a parameter: GCC reports a read through a
 * constant small address as out of bounds (see rom_func_lookup() in
 * dev/flash.c), and one copy serves bcopy() and bzero().
 */
static void *rom_fn(u_int slot, u_int code) __attribute__((noinline));

static void *
rom_fn(u_int slot, u_int code)
{
	if (ROM_HALF(slot) == code)
		return (void *)(u_int)ROM_HALF(slot + 2);
	return rom_func_lookup(code);
}

/*
 * Copy data from the memory region pointed to by src0 to the memory
 * region pointed to by dst0. Overlapping regions copy as memmove copies
 * them: when dst0 starts inside the source, the copy runs backward byte by
 * byte, so namei()'s shift of a path within its own buffer keeps the bytes
 * it has not read yet. Disjoint ranges go to the boot ROM's memcpy. That
 * routine copies forward in words when both pointers share an alignment but
 * byte by byte from the end when they do not or below 8 bytes, so a source
 * that starts inside the destination stays on the forward loops here.
 */
void
bcopy(const void *src0, void *dst0, size_t nbytes)
{
	u_char		*dst = dst0;
	const u_char	*src = src0;
	u_int		*aligned_dst;
	const u_int	*aligned_src;

	/* dst inside (src, src + nbytes): an unsigned distance below nbytes. */
	if ((u_int)dst - (u_int)src < nbytes && dst != src) {
		dst += nbytes;
		src += nbytes;
		while (nbytes--)
			*--dst = *--src;
		return;
	}
	/* src outside [dst, dst + nbytes): the ranges are disjoint. */
	if ((u_int)src - (u_int)dst >= nbytes) {
		((void *(*)(void *, const void *, u_int))
		    rom_fn(ROM_SLOT_MC, ROM_CODE('M', 'C')))(dst0, src0, nbytes);
		return;
	}
	/* printf("bcopy (%08x, %08x, %d)\n", src0, dst0, nbytes); */
	/* If the size is small, or either SRC or DST is unaligned,
	 * then punt into the byte copy loop.  This should be rare. */
	if (nbytes >= 4 * sizeof(u_int) &&
	    !UNALIGNED(src, sizeof(u_int)) &&
	    !UNALIGNED(dst, sizeof(u_int))) {
		aligned_dst = (u_int *)dst;
		aligned_src = (const u_int *)src;

		/* Copy 4X unsigned words at a time if possible. */
		while (nbytes >= 4 * sizeof(u_int)) {
			*aligned_dst++ = *aligned_src++;
			*aligned_dst++ = *aligned_src++;
			*aligned_dst++ = *aligned_src++;
			*aligned_dst++ = *aligned_src++;
			nbytes -= 4 * sizeof(u_int);
		}

		/* Copy one unsigned word at a time if possible. */
		while (nbytes >= sizeof(u_int)) {
			*aligned_dst++ = *aligned_src++;
			nbytes -= sizeof(u_int);
		}

		/* Pick up any residual with a byte copier. */
		dst = (u_char *)aligned_dst;
		src = (const u_char *)aligned_src;
	}

	while (nbytes--)
		*dst++ = *src++;
}

void *
memcpy(void *dst, const void *src, size_t nbytes)
{
	bcopy(src, dst, nbytes);

	return dst;
}

/* ARM EABI structure copies use the generic or four-byte-aligned entry. */
void
__aeabi_memcpy(void *dst, const void *src, size_t nbytes)
{
	bcopy(src, dst, nbytes);
}

void
__aeabi_memcpy4(void *dst, const void *src, size_t nbytes)
{
	bcopy(src, dst, nbytes);
}

/*
 * Fill the array with zeroes.
 */
void
bzero(void *dst0, size_t nbytes)
{
	/* The ROM's memset returns at once for a length of zero. */
	((void *(*)(void *, int, u_int))
	    rom_fn(ROM_SLOT_MS, ROM_CODE('M', 'S')))(dst0, 0, nbytes);
}

/*
 * Compare not more than nbytes of data pointed to by m1 with
 * the data pointed to by m2.
 * Return an integer greater than, equal to or less than zero
 * according to whether the object pointed to by m1 is greater
 * than, equal to or less than the object pointed to by m2.
 */
int
bcmp(const void *m1, const void *m2, size_t nbytes)
{
	const u_char *s1 = (const u_char *)m1;
	const u_char *s2 = (const u_char *)m2;
	const u_int *aligned1, *aligned2;

	/*
	 * If the size is too small, or either pointer is unaligned,
	 * then we punt to the byte compare loop.
	 * Hopefully this will not turn up in inner loops.
	 */
	if (nbytes >= 4 * sizeof(u_int) &&
	    !UNALIGNED(s1, sizeof(u_int)) &&
	    !UNALIGNED(s2, sizeof(u_int))) {
		/* Otherwise, load and compare the blocks of memory one
		   word at a time. */
		aligned1 = (const u_int *)s1;
		aligned2 = (const u_int *)s2;
		while (nbytes >= sizeof(u_int)) {
			if (*aligned1 != *aligned2)
				break;
			aligned1++;
			aligned2++;
			nbytes -= sizeof(u_int);
		}

		/* Check remaining characters. */
		s1 = (const u_char *)aligned1;
		s2 = (const u_char *)aligned2;
	}
	while (nbytes--) {
		if (*s1 != *s2)
			return *s1 - *s2;
		s1++;
		s2++;
	}

	return 0;
}

int
copyout(caddr_t from, caddr_t to, u_int nbytes)
{
	/* printf("copyout(from=%p, to=%p, nbytes=%u)\n", from, to, nbytes); */
	if (nbytes == 0)
		return 0;
	if (baduaddr_span(to, nbytes))
		return EFAULT;
	bcopy(from, to, nbytes);

	return 0;
}

int
copyin(caddr_t from, caddr_t to, u_int nbytes)
{
	if (nbytes == 0)
		return 0;
	if (baduaddr_rspan(from, nbytes))
		return EFAULT;
	bcopy(from, to, nbytes);

	return 0;
}
