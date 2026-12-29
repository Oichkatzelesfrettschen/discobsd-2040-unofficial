/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)conf.c	3.2 (2.11BSD GTE) 1997/11/12
 */

#include <sys/param.h>
#include <sys/conf.h>
#include <sys/disk.h>
#include <sys/buf.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/inode.h>
#include <sys/proc.h>
#include <sys/clist.h>
#include <sys/tty.h>
#include <sys/systm.h>
#include <sys/errno.h>

#include <sys/swap.h>

#include <rp2040/dev/uart.h>
#include <rp2040/dev/usb.h>

/*
 * The flash block device is not optional here: it is the only disk, and the
 * root filesystem lives on it. The STM32 tree guards its SD card header with
 * SD_ENABLED because that board can boot without one.
 */
#include <rp2040/dev/flash.h>
#include <machine/gpio.h>

#ifdef PTY_ENABLED
#include <sys/pty.h>
#endif

#ifdef PICOCALC_ENABLED
#include <rp2040/dev/picocalc.h>
#include <rp2040/dev/picopcm.h>
#endif

#if defined(DEV_GPIO) && !(defined(PICOCALC_ENABLED) && defined(SD_ENABLED))
#error "DEV_GPIO numbers cdevsw 12 after the console and SD majors"
#endif
#if defined(DEV_PCM) && !(defined(PICOCALC_ENABLED) && defined(SD_ENABLED))
#error "DEV_PCM needs the PicoCalc board and cdevsw 13 after the SD major"
#endif
#if defined(DEV_LCDGFX) && !defined(PICOCALC_ENABLED)
#error "DEV_LCDGFX is a minor of the PicoCalc console"
#endif

#ifdef SD_ENABLED
#ifndef PICOCALC_ENABLED
#error "SD_ENABLED numbers cdevsw 11 after the PicoCalc console"
#endif
#include <rp2040/dev/sd.h>
#endif

#ifdef PSRAM_ENABLED
#include <rp2040/dev/psram.h>
#endif

#ifdef SDIO_ENABLED
#endif

int
nullopen(dev_t dev __unused, int flag __unused, int mode __unused)
{
	return 0;
}

int
nullclose(dev_t dev __unused, int flag __unused, int mode __unused)
{
	return 0;
}

int
noopen(dev_t dev __unused, int flag __unused, int mode __unused)
{
	return ENXIO;
}

int
noclose(dev_t dev __unused, int flag __unused, int mode __unused)
{
	return ENXIO;
}

int
norw(dev_t dev __unused, struct uio *uio __unused, int flag __unused)
{
	return 0;
}

int
noioctl(dev_t dev __unused, u_int cmd __unused, caddr_t data __unused,
    int flag __unused)
{
	return EIO;
}

int
nullstop(struct tty *tp __unused, int flag __unused)
{
	return 0;
}

/*
 * root attach routine.
 */
daddr_t
nosize(dev_t dev __unused)
{
	return 0;
}

#define NOBDEV \
		noopen,		noclose,	nostrategy, \
		nosize,		noioctl,	0

/*
 * The RetroDisks require the same master number as the disk entry in the
 * rdisk.c file.  A bit of a bind, but it means that the RetroDisk
 * devices must be numbered from master 0 upwards.
 */
const struct bdevsw bdevsw[] = {
	{	/* 0 - fl, the onboard QSPI flash */
		flopen,		flclose,	flstrategy,
#ifdef TRIM_ON_FREE
		flsize,		flioctl,	D_TRIM
#else
		flsize,		flioctl,	0
#endif
	},
	{	/* 1 - sramc */
		NOBDEV
	},
	{	/* 2 - sdramp */
		NOBDEV
	},
	{	/* 3 - psram, the PicoCalc's ESP-PSRAM64H */
#ifdef PSRAM_ENABLED
#if PSRAM_MAJOR != 3
#error Wrong PSRAM_MAJOR value!
#endif
		psramopen,	psramclose,	psramstrategy,
		psramsize,	noioctl,	0
#else
		NOBDEV
#endif
	},
	{	/* 4 - swap */
		swopen,		swclose,	swstrategy,
		swsize,		swcioctl,	0
	},
#ifdef SD_ENABLED
	{	/* 5 - sd, the PicoCalc's SD card on SPI0 */
#if SD_BMAJOR != 5
#error Wrong SD_BMAJOR value!
#endif
		sdopen,		sdclose,	sdstrategy,
		sdsize,		sdioctl,	0
	},
#endif
	/*
	 * End the list with a blank entry.
	 */
	{ 0 },
};

const int nblkdev = sizeof(bdevsw) / sizeof(bdevsw[0]) - 1;

#define NOCDEV \
		noopen,		noclose,	norw,		norw, \
		noioctl,	nullstop,	0,		seltrue, \
		nostrategy,	0,		0,

const struct cdevsw cdevsw[] = {
	/*
	 * Static drivers - every system has these:
	 */
	{	/* 0 - console */
		cnopen,		cnclose,	cnread,		cnwrite,
		cnioctl,	nullstop,	cnttys,		cnselect,
		nostrategy,	0,		0,
	},
	{	/* 1 - mem, kmem, null, zero */
#if MEM_MAJOR != 1
#error Wrong MEM_MAJOR value!
#endif
		nullopen,	nullclose,	mmrw,		mmrw,
		noioctl,	nullstop,	0,		seltrue,
		nostrategy,	0,		0,
	},
	{	/* 2 - tty */
		syopen,		nullclose,	syread,		sywrite,
		syioctl,	nullstop,	0,		syselect,
		nostrategy,	0,		0,
	},
	{	/* 3 - fd */
		fdopen,		nullclose,	norw,		norw,
		noioctl,	nullstop,	0,		seltrue,
		nostrategy,	0,		0,
	},
	{	/* 4 - temp (temporary allocation in swap space) */
		swcopen,	swcclose,	swcread,	swcwrite,
		swcioctl,	nullstop,	0,		seltrue,
		nostrategy,	0,		0,
	},

	/*
	 * Optional drivers from here on:
	 */
	{	/* 5 - log */
#ifdef LOG_ENABLED
		logopen,	logclose,	logread,	norw,
		logioctl,	nullstop,	0,		logselect,
		nostrategy,	0,		0,
#else
		NOCDEV
#endif
	},
	{	/* 6 - tty uart */
#if UART_MAJOR != 6
#error Wrong UART_MAJOR value!
#endif
#if defined(UART_ENABLED) || defined(UART0_ENABLED) || \
    defined(UART1_ENABLED)
		uartopen,	uartclose,	uartread,	uartwrite,
		uartioctl,	nullstop,	uartttys,	uartselect,
		nostrategy,	uartgetc,	uartputc,
#else
		NOCDEV
#endif
	},
	{	/* 7 - tty usb */
#if UARTUSB_MAJOR != 7
#error Wrong UARTUSB_MAJOR value!
#endif
#ifdef UARTUSB_ENABLED
		usbopen,	usbclose,	usbread,	usbwrite,
		usbioctl,	nullstop,	usbttys,	usbselect,
		nostrategy,	usbgetc,	usbputc,
#else
		NOCDEV
#endif
	},
	{	/* 8, 9 - pty */
#ifdef PTY_ENABLED
		ptsopen,	ptsclose,	ptsread,	ptswrite,
		ptyioctl,	nullstop,	pt_tty,		ptcselect,
		nostrategy,	0,		0,
	},
	{
		ptcopen,	ptcclose,	ptcread,	ptcwrite,
		ptyioctl,	nullstop,	pt_tty,		ptcselect,
		nostrategy,	0,		0,
#else
		NOCDEV
	},
	{
		NOCDEV
#endif
	},
#ifdef PICOCALC_ENABLED
	{	/* 10 - PicoCalc panel and keyboard console */
#if LCDCONS_MAJOR != 10
#error Wrong LCDCONS_MAJOR value!
#endif
		lcdopen,	lcdclose,	lcdread,	lcdwrite,
		lcdioctl,	nullstop,	lcdttys,	lcdselect,
		nostrategy,	lcdgetc,	lcdputc,
	},
#endif
#ifdef SD_ENABLED
	{	/* 11 - raw sd */
#if SD_CMAJOR != 11
#error Wrong SD_CMAJOR value!
#endif
		sdopen,		sdclose,	sdread,		sdwrite,
		sdioctl,	nullstop,	0,		seltrue,
		sdstrategy,	0,		0,
	},
#endif
#if defined(PICOCALC_ENABLED) && defined(SD_ENABLED)
	/*
	 * The majors past 11 exist where 10 and 11 do, which fixes their
	 * numbers: the union kernel every board runs.
	 */
	/*
	 * A configuration without the device keeps the slot empty, so the
	 * majors after it keep their numbers.
	 */
	{	/* 12 - general-purpose pins, porta and portb */
#ifdef DEV_GPIO
#ifdef DEV_GPIO_PWM
		gpioopen,	gpioclose,	gpiorw,		gpiorw,
#else
		gpioopen,	nullclose,	gpiorw,		gpiorw,
#endif
		gpioioctl,	nullstop,	0,		seltrue,
		nostrategy,	0,		0,
#else
		NOCDEV
#endif
	},
	{	/* 13 - PicoCalc sample audio */
#ifdef DEV_PCM
		pcmopen,	pcmclose,	pcmread,	pcmwrite,
		noioctl,	nullstop,	0,		seltrue,
		nostrategy,	0,		0,
#else
		NOCDEV
#endif
	},
#endif
	/*
	 * End the list with a blank entry.
	 */
	{ 0 },
};

const int nchrdev = sizeof(cdevsw) / sizeof(cdevsw[0]) - 1;

/*
 * Routine that identifies /dev/mem and /dev/kmem.
 *
 * A minimal stub routine can always return 0.
 */
int
iskmemdev(dev_t dev)
{
	if (major(dev) == 1 && (minor(dev) == 0 || minor(dev) == 1))
		return 1;

	return 0;
}

/*
 * Routine to determine if a device is a disk.
 *
 * A minimal stub routine can always return 0.
 */
int
isdisk(dev_t dev, int type)
{
#ifdef SD_ENABLED
	/* openi() refuses a write open of rsd0 at securelevel 2. */
	if (type == IFCHR)
		return major(dev) == SD_CMAJOR;
#endif
	if (type != IFBLK)
		return 0;

	switch (major(dev)) {
	case 0:				/* fl0, the onboard flash */
	case 4:				/* sw */
#ifdef SD_ENABLED
	case SD_BMAJOR:			/* sd0, the SD card */
#endif
		return 1;
	default:
		return 0;
	}
	/* NOTREACHED */
}

/*
 * Routine to convert from character to block device number.
 * A minimal stub routine can always return NODEV.
 */
int
chrtoblk(dev_t dev __unused)
{
#ifdef SD_ENABLED
	if (major(dev) == SD_CMAJOR)
		return makedev(SD_BMAJOR, minor(dev));
#endif
	return NODEV;
}

/* Partition setup and open masks belong to a unit before extents are known. */
int
blkdev_same_unit(dev_t a, dev_t b)
{
	if (a == b)
		return 1;
	if (major(a) != major(b) || (minor(a) >> 3) != (minor(b) >> 3))
		return 0;
	switch (major(a)) {
	case 0:
#ifdef SD_ENABLED
	case SD_BMAJOR:
#endif
		return 1;
	default:
		return 0;
	}
}

/*
 * Routine to determine whether two block devices address the same storage.
 *
 * ufs_mountedon() asks it for the device of each mounted filesystem against
 * the device of a write open. fl and sd number their minors with the unit in
 * bits 3 and up and the partition in the low three, partition 0 being the
 * whole unit, and each answers DIOCGETPART with the extent in 512-byte
 * sectors that its strategy routine addresses. Two nodes of one unit share
 * storage when those extents intersect, so a whole-device node overlaps
 * every partition and MBR entries that overlap each other overlap as
 * devices. A pair the driver cannot describe counts as overlapping. Every
 * other pair is the same device or a different one.
 */
int
blkoverlap(dev_t a, dev_t b)
{
	struct diskpart pa, pb;
	int maj = major(a);

	if (a == b)
		return 1;
	if (maj != major(b) || (minor(a) >> 3) != (minor(b) >> 3))
		return 0;
	switch (maj) {
	case 0:				/* fl0, the onboard flash */
#ifdef SD_ENABLED
	case SD_BMAJOR:			/* sd0, the SD card */
#endif
		break;
	default:
		return 0;
	}
	if ((*bdevsw[maj].d_ioctl)(a, DIOCGETPART, (caddr_t)&pa, 0) != 0 ||
	    (*bdevsw[maj].d_ioctl)(b, DIOCGETPART, (caddr_t)&pb, 0) != 0)
		return 1;
	if (pa.dp_nsectors == 0 || pb.dp_nsectors == 0)
		return 0;
	/* The later start lies inside the earlier extent; no sum can wrap. */
	return pa.dp_offset <= pb.dp_offset ?
	    pb.dp_offset - pa.dp_offset < pa.dp_nsectors :
	    pa.dp_offset - pb.dp_offset < pb.dp_nsectors;
}
