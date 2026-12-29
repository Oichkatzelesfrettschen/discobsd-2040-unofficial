/*
 * Ioctl definitions for skeleton driver.
 *
 * Copyright (C) 2015 Serge Vakulenko
 *
 * Permission to use, copy, modify, and distribute this software
 * and its documentation for any purpose and without fee is hereby
 * granted, provided that the above copyright notice appear in all
 * copies and that both that the copyright notice and this
 * permission notice and warranty disclaimer appear in supporting
 * documentation, and that the name of the author not be used in
 * advertising or publicity pertaining to distribution of the
 * software without specific, written prior permission.
 *
 * The author disclaim all warranties with regard to this
 * software, including all implied warranties of merchantability
 * and fitness.  In no event shall the author be liable for any
 * special, indirect or consequential damages or any damages
 * whatsoever resulting from loss of use, data or profits, whether
 * in an action of contract, negligence or other tortious action,
 * arising out of or in connection with the use or performance of
 * this software.
 */
#ifndef _SYS_DISK_H_
#define _SYS_DISK_H_

#include <sys/ioctl.h>

/*
 * IBM PC compatible partition table.
 */
#define MAXPARTITIONS   4
#define MBR_MAGIC       0xAA55

struct diskpart {                   /* the partition table */
    u_char      dp_status;          /* active (bootable) flag */
#define DP_ACTIVE 0x80
    u_char      dp_start_chs[3];    /* ignored */
    u_char      dp_type;            /* type of partition */
    u_char      dp_end_chs[3];      /* ignored */
    u_int       dp_offset;          /* starting sector */
    u_int       dp_nsectors;        /* number of sectors in partition */
};

/*
 * Partition types.
 */
#define PTYPE_UNUSED    0           /* unused */
#define PTYPE_BSDFFS    0xb7        /* 4.2BSD fast file system */
#define PTYPE_SWAP      0xb8        /* swap */
#define PTYPE_TMP       0xba        /* /tmp scratch file system (sd.c) */

/*
 * Disk-specific ioctls.
 */
#define DIOCGETMEDIASIZE _IOR('d', 1, int)              /* get size in kbytes */
#define DIOCREINIT       _IO ('d', 2)                   /* re-initialize device */
#define DIOCGETPART      _IOR('d', 3, struct diskpart)  /* get partition */
/*
 * DIOCMEDIAGONE stores nonzero when the medium behind the device was removed
 * or replaced, so that writes queued for it can never be delivered.
 * unmount(2) asks after a failed write-back and, on a nonzero answer,
 * releases the mount without it. A driver that does not implement the
 * command (any errno) keeps a failed write-back fatal to unmount.
 */
#define DIOCMEDIAGONE    _IOR('d', 4, int)              /* media removed? */
/*
 * DIOCCHECKPOINT makes every write the driver has completed survive a reset
 * and stores the result, zero or an errno, in its int argument. ufs_sync()
 * issues it after its own writes, so sync(2), fsync(2), synchronous writes,
 * unmount and shutdown reach it. A driver whose completed writes are already
 * durable does not implement the command; any errno the ioctl itself returns
 * means the device has no checkpoint to take.
 */
#define DIOCCHECKPOINT   _IOR('d', 5, int)              /* make writes durable */
/*
 * DIOCTRIM tells the driver that the contents of the DEV_BSIZE block whose
 * partition-relative number the argument holds are dead, so a translation
 * layer may stop keeping them. It is kernel-internal: free() in
 * sys/kern/ufs_alloc.c issues it through bdev_trim() to a driver whose
 * bdevsw row sets D_TRIM (sys/conf.h), with a flag argument of 0. ioctl(2)
 * hands the driver this command with the descriptor's open flags and an
 * unchecked user pointer, so the driver refuses a nonzero flag before it
 * reads the argument.
 */
#define DIOCTRIM         _IOW('d', 6, daddr_t)          /* contents dead */

#endif /* _SYS_DISK_H_ */
