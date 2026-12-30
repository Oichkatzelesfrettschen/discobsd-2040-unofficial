/*
 * Simple proxy for swap partition.
 *
 * Forwards requests for /dev/swap on to the
 * device specified by swapdev.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/errno.h>
#include <sys/dk.h>
#include <sys/uio.h>
#include <sys/conf.h>
#include <sys/fcntl.h>
#include <sys/map.h>
#include <sys/swap.h>
#include <sys/disk.h>

#ifndef NTMP
#define NTMP 3
#endif

extern struct buf *getnewbuf(void);

/*
 * Raw flash has only 384 swap blocks.  Sixteen-bit extent fields therefore
 * retain the complete range while making room for an append high-water mark
 * in less SRAM than the former two u_int arrays used.  A newly allocated
 * temporary device may use erase-once append writes only in strict block
 * order from zero; any partial, duplicate, or out-of-order write permanently
 * switches the extent to ordinary copy-through-scratch rewrites.
 */
#define TD_APPEND_DISABLED 0xffffU
struct swtemp {
	u_short	t_start;
	u_short	t_size;
	u_short	t_next;
};
static struct swtemp td[NTMP];

static int
swtemp_write_flags(struct swtemp *temp, u_int block, u_int blocks)
{
	if (blocks == 0 || temp->t_next == TD_APPEND_DISABLED ||
	    block != temp->t_next || block > temp->t_size ||
	    blocks > temp->t_size - block) {
		temp->t_next = TD_APPEND_DISABLED;
		return B_WRITE;
	}
	temp->t_next += blocks;
	return B_WRITE | B_SWAPIMAGE;
}

extern dev_t	swapdev;

extern int	physio(void (*strat)(struct buf *),
    struct buf *bp, dev_t dev, int rw, struct uio *uio);

extern void	swap(size_t blkno, size_t coreaddr, int count, int rdflg);

/*
 * Minor 64 is the live swap device. At securelevel 1 and above it takes no
 * write from a process: openi() classifies its block major as a disk
 * (isdisk() in the port's conf.c), which refuses a write open only at
 * level 2, and a descriptor opened at level 0 survives the rise, so both
 * swopen() and every transfer in swstrategy() ask. The block name of the
 * same blocks (fl1 on a flash kernel) is refused a write open at level 1 by
 * openi() and a write through a descriptor held across the rise by rwip()
 * (kern/sys_inode.c). The kernel's own image traffic reaches
 * swapdev's strategy routine directly and never comes here.
 */
static int
swap_live_write_refused(int unit, int writing)
{
	return unit == 64 && writing && securelevel > 0;
}

/*
 * Minor 64, /dev/swap, opens and closes nothing below it. main() opened
 * swapdev for the boot and swap_lost_fallback() opens the device swap moves
 * to, so the device is open whenever swap uses it. A forwarded close would
 * end that open while the kernel still swaps on the device (the partition's
 * bit in sd_open, fl1's in openpart), or reach a device the open never
 * touched once swap has moved, leaving the first device counted open.
 */
int
swopen(dev_t dev, int mode, int flag __unused)
{
	int unit = minor(dev);

	if (swap_live_write_refused(unit, mode & FWRITE))
		return EPERM;
	if (unit >= NTMP && unit != 64)
		return ENODEV;

	return 0;
}

int
swclose(dev_t dev, int mode __unused, int flag __unused)
{
	int unit = minor(dev);

	if (unit >= NTMP && unit != 64)
		return ENODEV;

	return 0;
}

daddr_t
swsize(dev_t dev)
{
	int unit = minor(dev);

	if (unit == 64)
		return bdevsw[major(dev)].d_psize(dev);

	if (unit >= NTMP)
		return ENODEV;

	return td[unit].t_size;
}

int
swcopen(dev_t dev, int mode __unused, int flag __unused)
{
	int unit = minor(dev);

	if (unit >= NTMP) {
		printf("temp%d: Device number out of range\n", minor(dev));
		return ENODEV;
	}

	return 0;
}

int
swcclose(dev_t dev, int mode __unused, int flag __unused)
{
	int unit = minor(dev);

	if (unit >= NTMP)
		return ENODEV;

	return 0;
}

int
swcread(dev_t dev, struct uio *uio, int flag __unused)
{
	u_int		 block;
	u_int		 boff;
	struct buf	*bp;
	u_int		 rsize;
	u_int		 rlen;

	int unit = minor(dev);

	if (unit >= NTMP) {
		printf("temp%d: Device number out of range\n", minor(dev));
		return ENODEV;
	}

	if (td[unit].t_start == 0)
		return EIO;

	if (uio->uio_offset >= td[unit].t_size << 10)
		return EIO;

	bp = getnewbuf();

	block = uio->uio_offset >> 10;
	boff = uio->uio_offset - (block << 10);

	rlen = uio->uio_iov->iov_len;

	while ((rlen > 0) && (block < td[unit].t_size)) {
		rsize = MIN(DEV_BSIZE - boff, rlen);
		swap(td[unit].t_start + block, (size_t)bp->b_addr,
		    DEV_BSIZE, B_READ);
		if (swap_lost)
			break;
		uiomove(bp->b_addr + boff, rsize, uio);
		boff = 0;
		block++;
		rlen -= rsize;
	}

	brelse(bp);

	/* swap() moved nothing once the swap device left. */
	return swap_lost ? EIO : 0;
}

int
swcwrite(dev_t dev, struct uio *uio, int flag __unused)
{
	u_int		 block;
	u_int		 boff;
	struct buf	*bp;
	u_int		 rsize;
	u_int		 rlen;

	int unit = minor(dev);

	if (unit >= NTMP) {
		printf("temp%d: Device number out of range\n", minor(dev));
		return ENODEV;
	}

	if (td[unit].t_start == 0) {
		printf("temp%d: attempt to write with no allocation\n",
		    unit);
		return EIO;
	}

	if (uio->uio_offset >= td[unit].t_size << 10) {
		printf("temp%d: attempt to write past end of allocation\n",
		    unit);
		return EIO;
	}

	bp = getnewbuf();

	block = uio->uio_offset >> 10;
	boff = uio->uio_offset - (block << 10);

	rlen = uio->uio_iov->iov_len;

	while (rlen > 0 && block < td[unit].t_size) {
		rsize = MIN(DEV_BSIZE - boff, rlen);
		if (boff != 0 || rsize != DEV_BSIZE) {
			td[unit].t_next = TD_APPEND_DISABLED;
			swap(td[unit].t_start + block, (size_t)bp->b_addr,
			    DEV_BSIZE, B_READ);
		}
		uiomove(bp->b_addr + boff, rsize, uio);
		swap(td[unit].t_start + block, (size_t)bp->b_addr,
		    DEV_BSIZE, boff == 0 && rsize == DEV_BSIZE ?
		    swtemp_write_flags(&td[unit], block, 1) : B_WRITE);
		if (swap_lost) {
			/*
			 * The swap device left before this block was written
			 * (during the read of a partial block, during the write,
			 * or earlier), so swap() moved nothing. The block's
			 * bytes go back to the caller, and the file offset
			 * counts only what reached the device.
			 */
			uio->uio_iov->iov_base -= rsize;
			uio->uio_iov->iov_len += rsize;
			uio->uio_resid += rsize;
			uio->uio_offset -= rsize;
			break;
		}
		boff = 0;
		block++;
		rlen -= rsize;
	}

	brelse(bp);

	return swap_lost ? EIO : 0;
}

int
swcioctl(dev_t dev, u_int cmd, caddr_t addr, int flag)
{
	u_int		*uival;
	off_t		*offtval;
	off_t		 requested;
#ifdef SWAP_IMAGE_ALIGN
	size_t		 extent[3];
#endif

	int unit = minor(dev);

	if (unit >= NTMP) {
		printf("temp%d: Device number out of range\n", minor(dev));
		return ENODEV;
	}

	uival = (u_int *)addr;
	offtval = (off_t *)addr;

	switch (cmd) {
	case TFALLOC:
		/*
		 * An extent outlives the descriptor that allocated it, so
		 * allocation, replacement and release take raw swap away
		 * from process images until the next TFALLOC on the unit.
		 * Only the superuser holding the unit open for writing may
		 * change it; the boot-time fsck opens temp0 that way.
		 */
		if ((flag & FWRITE) == 0)
			return EBADF;
		if (!suser())
			return EPERM;
		if (td[unit].t_start > 0) {
#ifdef SWAP_IMAGE_ALIGN
			mfree(swapmap,
			    (td[unit].t_size + SWAP_IMAGE_ALIGN - 1) &
			    ~(SWAP_IMAGE_ALIGN - 1), td[unit].t_start);
#else
			mfree(swapmap, td[unit].t_size, td[unit].t_start);
#endif
			td[unit].t_start = 0;
			td[unit].t_size = 0;
			td[unit].t_next = TD_APPEND_DISABLED;
		}

		if (*offtval > 0) {
			requested = *offtval;
#ifdef SWAP_IMAGE_ALIGN
			extent[0] = extent[1] = extent[2] = 0;
			if (malloc3_contiguous_next(swapmap,
			    (size_t)requested, 0, 0, SWAP_IMAGE_ALIGN,
			    &swapnext, extent) != 0)
				td[unit].t_start = extent[0];
#else
			td[unit].t_start = malloc(swapmap, requested);
#endif
			if (td[unit].t_start > 0) {
				td[unit].t_size = requested;
				td[unit].t_next = 0;
#ifdef SWAP_IMAGE_ALIGN
				swap_cursor_publish(swapnext);
#endif
				/* printf("temp%d: allocated %lu blocks\n",
				    unit, td[unit].t_size); */

				return 0;
			}
			td[unit].t_start = 0;
			td[unit].t_next = TD_APPEND_DISABLED;
			*offtval = 0;
			printf("temp%d: failed to allocate %lu blocks\n",
			    unit, (u_long)requested);

			return 0;
		}
		if (*offtval == 0)
			return 0;
		break;

	case DIOCGETMEDIASIZE:
		*uival = swsize(dev);
		return 0;
	}

	return EINVAL;
}

/*
 * Every request completes here or in the strategy routine of swapdev: the
 * caller sleeps in biowait() or physio() with the buffer busy until
 * biodone(), and only this device can end that sleep.
 */
void
swstrategy(struct buf *bp)
{
	int unit = minor(bp->b_dev);
	int error;

	if (swap_live_write_refused(unit, !(bp->b_flags & B_READ))) {
		error = EPERM;
		goto refused;
	}
	if (unit == 64) {
		dev_t od = bp->b_dev;
		bp->b_dev = swapdev;
		bdevsw[major(swapdev)].d_strategy(bp);
		bp->b_dev = od;
	} else {
		error = ENXIO;
		if (unit >= NTMP)
			goto refused;

		if (td[unit].t_start == 0) {
			printf("swap%d: attempt to access unallocated device\n",
			    unit);
			goto refused;
		}

		if (bp->b_blkno >= td[unit].t_size ||
		    btod(bp->b_bcount) > (u_long)(td[unit].t_size - bp->b_blkno)) {
			printf("swap%d: attempt to access past end of allocation\n",
			    unit);
			error = EINVAL;
			goto refused;
		}

		if (bp->b_flags & B_READ) {
			swap(td[unit].t_start + bp->b_blkno, (size_t)bp->b_addr,
			    bp->b_bcount, B_READ);
		} else {
			swap(td[unit].t_start + bp->b_blkno, (size_t)bp->b_addr,
			    bp->b_bcount,
			    (bp->b_bcount & (DEV_BSIZE - 1)) == 0 ?
			    swtemp_write_flags(&td[unit], bp->b_blkno,
			    btod(bp->b_bcount)) :
			    (td[unit].t_next = TD_APPEND_DISABLED, B_WRITE));
		}
		if (swap_lost) {
			error = EIO;
			goto refused;
		}

		biodone(bp);
	}
	return;

refused:
	bp->b_error = error;
	bp->b_resid = bp->b_bcount;
	bp->b_flags |= B_ERROR;
	biodone(bp);
}
