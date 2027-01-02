/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 *   list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright notice,
 *   this list of conditions and the following disclaimer in the documentation
 *   and/or other materials provided with the distribution.
 * * Neither the name of the copyright holder nor the names of its
 *   contributors may be used to endorse or promote products derived from
 *   this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Trim order of the filesystem's block release against the flash root's
 * reset semantics.
 *
 * The production ufs_inode.c (itrunc, indirtrunc, iupdat, iget, iput),
 * ufs_alloc.c (alloc, free, ialloc), ufs_bmap.c, ufs_bio.c, ufs_subr.c and
 * ufs_syscalls2.c (ufs_sync, bdev_trim, bdev_checkpoint) run at the
 * target's width in the PICO configuration, TRIM_ON_FREE included. The
 * block device below them is the production flash driver: flstrategy(),
 * flioctl() and fl_trim() of dev/flash.c over the vendored Dhara map and a
 * NOR model (trim_flash.c). This file sits between the two and records
 * every request in submission order.
 *
 * Dhara restores, after a reset, the state of its last checkpoint, and a
 * checkpoint covers a prefix of the request order. Every prefix of a
 * recorded truncate is therefore a state a reset can leave; the test
 * rebuilds each one (restore the flash bytes from before the truncate,
 * replay the first k requests, checkpoint, reset) and requires every block
 * the restored inode references, directly or through its indirect block,
 * to read back the data written to it, never 0xff.
 *
 * The filesystem is an unpartitioned image tools/fsutil makes, loaded the
 * way tools/flashimg writes one (free blocks other than chain blocks left
 * unmapped). Usage: trim_order_test IMAGE.
 */

#include "hostkern.h"
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/disk.h>
#include <sys/errno.h>
#include <sys/fs.h>
#include <sys/inode.h>
#include <sys/kernel.h>
#include <sys/mount.h>
#include <sys/user.h>

#include "trim_flash.h"

/* Kernel state the linked sources name. */
struct buf buf[NBUF];
struct buf bfreelist[BQUEUES];
char bufdata[NBUF * MAXBSIZE];
struct inode inode[NINODE];
struct mount mount[NMOUNT];
struct timeval time;
const struct cdevsw cdevsw[1];
struct user u;
int lbolt;
daddr_t rablock;

int copyin(const caddr_t a, caddr_t b, u_int n) { (void)a; (void)b; (void)n; return EFAULT; }
int copyout(const caddr_t a, caddr_t b, u_int n) { (void)a; (void)b; (void)n; return EFAULT; }
struct file *getf(int fd) { (void)fd; return NULL; }
struct inode *getinode(int fd) { (void)fd; return NULL; }
struct inode *namei(struct nameidata *ndp) { (void)ndp; return NULL; }
int ufs_setattr(struct inode *ip, struct vattr *vap) { (void)ip; (void)vap; return EROFS; }
void uprintf(char *fmt, ...) { (void)fmt; }
void wakeup(caddr_t chan) { (void)chan; }
void log(int level, char *fmt, ...) { (void)level; (void)fmt; }
void cacheinval(struct inode *ip) { (void)ip; }
int chrtoblk(dev_t dev) { (void)dev; return NODEV; }
int blkdev_same_unit(dev_t a, dev_t b) { return a == b; }

/* One process runs and the device completes at once, so a sleep is a fault. */
void
sleep(caddr_t chan, int priority)
{
	(void)chan;
	(void)priority;
	panic("trim order: sleep");
}

/* The request log. */
#define	LOG_MAX		2048
#define	REQ_WRITE	1
#define	REQ_TRIM	2
static struct request {
	int	kind;
	daddr_t	blkno;
	u_char	data[DEV_BSIZE];
} reqlog[LOG_MAX];
static int nlog, log_on;
static daddr_t fail_write = -1;
static int fail_trim, refuse_trim;

static void
log_request(int kind, daddr_t blkno, const u_char *data)
{
	if (!log_on)
		return;
	HK_CHECK(nlog < LOG_MAX);
	if (nlog >= LOG_MAX)
		return;
	reqlog[nlog].kind = kind;
	reqlog[nlog].blkno = blkno;
	if (data != NULL)
		bcopy(data, reqlog[nlog].data, DEV_BSIZE);
	nlog++;
}

/* The blocks of the smallest truncate that trims. */
#define	LARGE		((int)(TRIM_RELEASE_MIN / DEV_BSIZE))

static struct fs *fs;

/* Whether the in-core free list already offers blkno to alloc(). */
static int
on_free_list(daddr_t blkno)
{
	int i;

	for (i = 0; i < (int)fs->fs_nfree; i++)
		if ((daddr_t)fs->fs_free[i] == blkno)
			return 1;
	return 0;
}

static int
tdopen(dev_t dev, int flag, int mode)
{
	(void)dev; (void)flag; (void)mode;
	return 0;
}

static void
tdstrategy(struct buf *bp)
{
	bp->b_resid = 0;
	if (bp->b_flags & B_READ) {
		if (tf_read((unsigned)bp->b_blkno, (u_char *)bp->b_addr) < 0) {
			bp->b_error = EIO;
			bp->b_flags |= B_ERROR;
		}
	} else if (bp->b_blkno == fail_write) {
		fail_write = -1;
		bp->b_error = EIO;
		bp->b_flags |= B_ERROR;
	} else {
		log_request(REQ_WRITE, bp->b_blkno, (u_char *)bp->b_addr);
		if (tf_write((unsigned)bp->b_blkno, (u_char *)bp->b_addr) < 0) {
			bp->b_error = EIO;
			bp->b_flags |= B_ERROR;
		}
	}
	biodone(bp);
}

static daddr_t
tdsize(dev_t dev)
{
	(void)dev;
	return 0;
}

/*
 * Requests reach the production flioctl() with the caller's command and
 * flag. A trim must come before free() puts the block on the free list, and
 * fl_trim() must leave the block's sector unmapped. With fail_trim set the
 * flash refuses every command of the trim and the driver's answer goes back
 * unchecked: test_failed_trim() judges it by the mount's latch. With
 * refuse_trim set the driver is asked for a block past the partition's end.
 */
static int
tdioctl(dev_t dev, u_int cmd, caddr_t addr, int flag)
{
	daddr_t blkno;
	int error;

	(void)dev;
	if (cmd != DIOCTRIM)
		return tf_ioctl(cmd, addr, flag);
	blkno = *(daddr_t *)addr;
	HK_CHECK(!on_free_list(blkno));
	log_request(REQ_TRIM, blkno, NULL);
	if (refuse_trim) {
		blkno = 0x7ffffff;
		error = tf_ioctl(cmd, &blkno, flag);
		HK_CHECK(error == EINVAL);
		return error;
	}
	tf_refuse(fail_trim);
	error = tf_ioctl(cmd, addr, flag);
	tf_refuse(0);
	if (fail_trim)
		return error;
	HK_CHECK(error == 0);
	HK_CHECK(!tf_mapped((unsigned)blkno));
	return error;
}

const struct bdevsw bdevsw[] = {
	{ tdopen, tdopen, tdstrategy, tdsize, tdioctl, D_TRIM },
	{ 0 },
};

#define	DEV	makedev(0, 0)

/* binit() of sys/kern/init_main.c, which keeps it static. */
static void
init_buffers(void)
{
	struct buf *bp;
	int i;

	for (bp = bfreelist; bp < &bfreelist[BQUEUES]; bp++)
		bp->av_forw = bp->av_back = bp;
	for (i = 0; i < NBUF; i++) {
		bp = &buf[i];
		bp->b_dev = NODEV;
		bp->b_bcount = 0;
		bp->b_addr = bufdata + MAXBSIZE * i;
		bp->b_flags = B_BUSY | B_INVAL;
		brelse(bp);
	}
}

/* Boot over the device's current state: what mountfs() does for the root. */
static void
mount_root(int async)
{
	struct buf *bp;

	bzero(buf, sizeof(buf));
	bzero(inode, sizeof(inode));
	bzero(mount, sizeof(mount));
	ihinit();
	init_buffers();
	mount[0].m_dev = DEV;
	mount[0].m_inodp = (struct inode *)1;
	fs = &mount[0].m_filsys;
	bp = bread(DEV, SUPERB);
	HK_CHECK((bp->b_flags & B_ERROR) == 0);
	bcopy(bp->b_addr, (caddr_t)fs, sizeof(struct fs));
	brelse(bp);
	HK_CHECK(fs->fs_magic1 == FSMAGIC1 && fs->fs_magic2 == FSMAGIC2);
	fs->fs_ronly = 0;
	fs->fs_fmod = 1;
	fs->fs_ilock = fs->fs_flock = 0;
	fs->fs_nbehind = 0;
	fs->fs_lasti = 1;
	fs->fs_flags = async ? MNT_ASYNC : 0;
	mount[0].m_flags = fs->fs_flags;
	u.u_error = 0;
}

/* Flush and checkpoint, as sync(2) does for the root. */
static void
sync_root(void)
{
	HK_CHECK(ufs_sync(&mount[0]) == 0);
}

/* A reset: the device returns to its last checkpoint and RAM is lost. */
static void
reset(int async)
{
	tf_reset();
	mount_root(async);
}

static void
pattern(u_char *data, ino_t ino, daddr_t lbn)
{
	int i;

	for (i = 0; i < DEV_BSIZE; i++)
		data[i] = (u_char)(ino * 7 + lbn * 13 + i);
	if (data[0] == 0xff)
		data[0] = 0;
}

/* A regular file of nblocks blocks, each holding pattern(ino, lbn). */
static struct inode *
make_file(int nblocks)
{
	struct inode *root, *ip;
	struct buf *bp;
	daddr_t bn;
	int lbn;

	root = iget(DEV, fs, ROOTINO);
	HK_CHECK(root != NULL);
	ip = ialloc(root);
	HK_CHECK(ip != NULL);
	iput(root);
	if (ip == NULL)
		return NULL;
	ip->i_mode = IFREG | 0644;
	ip->i_nlink = 1;
	ip->i_flag |= IUPD | ICHG;
	for (lbn = 0; lbn < nblocks; lbn++) {
		bn = bmap(ip, lbn, B_WRITE, 0);
		HK_CHECK(bn > 0 && u.u_error == 0);
		bp = getblk(DEV, bn);
		pattern((u_char *)bp->b_addr, ip->i_number, lbn);
		bwrite(bp);
	}
	ip->i_size = (off_t)nblocks * DEV_BSIZE;
	ip->i_flag |= IUPD | ICHG;
	iupdat(ip, &time, &time, 1);
	return ip;
}

static int
is_erased(const u_char *data)
{
	int i;

	for (i = 0; i < DEV_BSIZE; i++)
		if (data[i] != 0xff)
			return 0;
	return 1;
}

/*
 * Every block the device's copy of inode ino references reads back its
 * pattern. Returns the number of referenced blocks that do not.
 */
static int
check_references(ino_t ino)
{
	u_char block[DEV_BSIZE], want[DEV_BSIZE];
	const struct dinode *dp;
	const daddr_t *ind;
	daddr_t addr[NADDR];
	int i, bad = 0;

	if (tf_read((unsigned)itod(ino), block) < 0)
		return 1;
	dp = (const struct dinode *)block + itoo(ino);
	bcopy(dp->di_addr, addr, sizeof(addr));
	for (i = 0; i < NDADDR; i++) {
		if (addr[i] == 0)
			continue;
		if (tf_read((unsigned)addr[i], block) < 0)
			return bad + 1;
		pattern(want, ino, i);
		if (is_erased(block) || bcmp(block, want, DEV_BSIZE) != 0)
			bad++;
	}
	if (addr[NDADDR] != 0) {
		u_char indirect[DEV_BSIZE];

		if (tf_read((unsigned)addr[NDADDR], indirect) < 0)
			return bad + 1;
		if (is_erased(indirect))
			return bad + 1;
		ind = (const daddr_t *)indirect;
		for (i = 0; i < (int)NINDIR; i++) {
			if (ind[i] == 0)
				continue;
			if (tf_read((unsigned)ind[i], block) < 0)
				return bad + 1;
			pattern(want, ino, NDADDR + i);
			if (is_erased(block) || bcmp(block, want, DEV_BSIZE) != 0)
				bad++;
		}
	}
	return bad;
}

static int
first_index(int kind, daddr_t blkno)
{
	int i;

	for (i = 0; i < nlog; i++)
		if (reqlog[i].kind == kind && reqlog[i].blkno == blkno)
			return i;
	return -1;
}

static int
count_requests(int kind)
{
	int i, n = 0;

	for (i = 0; i < nlog; i++)
		if (reqlog[i].kind == kind)
			n++;
	return n;
}

/*
 * a. The order the driver saw: the inode block written before the first
 * trim, a cleared indirect block, whether kept or freed, written before a
 * block it named is trimmed, and each freed block trimmed before any other
 * write of it.
 */
static void
check_order(ino_t ino, const daddr_t *freed, int nfreed, daddr_t indirect)
{
	int i, trim, cleared, inode_write, first_trim = nlog;

	for (i = 0; i < nlog; i++)
		if (reqlog[i].kind == REQ_TRIM) {
			first_trim = i;
			break;
		}
	inode_write = first_index(REQ_WRITE, itod(ino));
	HK_CHECK(nfreed > 0);
	for (i = 0; i < nfreed; i++) {
		trim = first_index(REQ_TRIM, freed[i]);
		HK_CHECK(trim >= 0);
		if (trim < 0) {
			hk_note("block %ld freed without a trim",
			    (long)freed[i]);
			continue;
		}
		/* The indirect block's own clearing write precedes its trim. */
		if (freed[i] == indirect)
			continue;
		if (indirect != 0) {
			cleared = first_index(REQ_WRITE, indirect);
			HK_CHECK(cleared >= 0 && cleared < trim);
		}
		HK_CHECK(first_index(REQ_WRITE, freed[i]) < 0 ||
		    first_index(REQ_WRITE, freed[i]) > trim);
	}
	HK_CHECK(inode_write >= 0 && inode_write < first_trim);
}

/* The blocks of ip, read from its in-core addresses. */
static int
file_blocks(struct inode *ip, daddr_t *out, daddr_t *indirect)
{
	struct buf *bp;
	int i, n = 0;

	for (i = 0; i < NDADDR; i++)
		if (IADDR(ip, i) != 0)
			out[n++] = IADDR(ip, i);
	*indirect = IADDR(ip, NDADDR);
	if (*indirect != 0) {
		out[n++] = *indirect;
		bp = bread(DEV, *indirect);
		for (i = 0; i < (int)NINDIR; i++)
			if (((daddr_t *)bp->b_addr)[i] != 0)
				out[n++] = ((daddr_t *)bp->b_addr)[i];
		brelse(bp);
	}
	return n;
}

/* The checkpoint request, as bdev_checkpoint() issues it. */
static int
checkpoint(void)
{
	int error = EIO;

	if (tf_ioctl(DIOCCHECKPOINT, &error, 0) != 0)
		return EIO;
	return error;
}

/*
 * b. Every prefix of the recorded requests, made durable by a checkpoint
 * and restored by a reset, leaves each block the inode references
 * readable. Returns the first failing cut, or -1.
 */
static int
check_every_cut(ino_t ino)
{
	int cut, i;

	for (cut = 0; cut <= nlog; cut++) {
		tf_restore();
		for (i = 0; i < cut; i++) {
			if (reqlog[i].kind == REQ_WRITE)
				HK_CHECK(tf_write((unsigned)reqlog[i].blkno,
				    reqlog[i].data) == 0);
			else
				HK_CHECK(tf_ioctl(DIOCTRIM, &reqlog[i].blkno, 0) == 0);
		}
		HK_CHECK(checkpoint() == 0);
		tf_reset();
		if (check_references(ino) != 0) {
			hk_note("cut %d of %d: a referenced block reads wrong",
			    cut, nlog);
			for (i = 0; i < nlog && i < 64; i++)
				hk_note("  %d %s %ld", i, reqlog[i].kind ==
				    REQ_WRITE ? "write" : "trim",
				    (long)reqlog[i].blkno);
			return cut;
		}
	}
	return -1;
}

static const char *image;

static void
fresh(int async)
{
	unsigned units, skipped;

	HK_CHECK(tf_load(image, &units, &skipped) == 0);
	mount_root(async);
	nlog = 0;
	log_on = 0;
}

/*
 * a and b: truncate to zero and to a partial length, on a mount with and
 * without MNT_ASYNC.
 */
static void
test_truncate(int async, off_t length)
{
	daddr_t freed[NDADDR + NINDIR + 1], indirect;
	struct inode *ip;
	ino_t ino;
	int nfreed, keep, i, j;

	fresh(async);
	ip = make_file(LARGE + NDADDR + 20);
	if (ip == NULL)
		return;
	ino = ip->i_number;
	sync_root();
	HK_CHECK(check_references(ino) == 0);
	nfreed = file_blocks(ip, freed, &indirect);
	keep = (int)((length + DEV_BSIZE - 1) / DEV_BSIZE);
	/* The blocks a truncate to length keeps are not freed. */
	for (i = j = 0; i < nfreed; i++) {
		if (freed[i] == indirect && keep > NDADDR)
			continue;
		/* file_blocks() lists the indirect block before its children. */
		if (freed[i] != indirect &&
		    (indirect != 0 && i > NDADDR ? i - 1 : i) < keep)
			continue;
		freed[j++] = freed[i];
	}
	nfreed = j;
	tf_save();
	nlog = 0;
	log_on = 1;
	itrunc(ip, length, 0);
	log_on = 0;
	HK_CHECK(u.u_error == 0);
	check_order(ino, freed, nfreed, indirect);
	HK_CHECK(check_every_cut(ino) < 0);
	iput(ip);
}

/*
 * Follow the device's free list from its superblock to the end. Each chain
 * block must hold a valid count, never 0xff. Returns the chain blocks read.
 */
static u_int
walk_free_chain(void)
{
	u_char block[DEV_BSIZE];
	u_int nfree, chains = 0, entries[NICFREE + 1];
	struct fs *dfs;
	daddr_t link;

	HK_CHECK(tf_read(SUPERB, block) == 0);
	dfs = (struct fs *)block;
	nfree = dfs->fs_nfree;
	bcopy(dfs->fs_free, entries, sizeof(dfs->fs_free));
	while (nfree != 0) {
		HK_CHECK(nfree <= NICFREE);
		if (nfree > NICFREE)
			break;
		link = entries[0];
		if (link == 0)
			break;
		chains++;
		HK_CHECK(tf_read((unsigned)link, block) == 0);
		HK_CHECK(!is_erased(block));
		if (is_erased(block))
			break;
		nfree = *(u_int *)block;
		bcopy(block + sizeof(u_int), entries, NICFREE * sizeof(u_int));
	}
	return chains;
}

/*
 * c. Enough frees to fill the in-core list make a freed block a chain
 * node; after a checkpoint and reset the free list walks to its end and
 * every chain block holds a valid count.
 */
static void
test_chain(int async)
{
	struct inode *ip, *root;
	unsigned broken;

	fresh(async);
	ip = make_file(NDADDR + 230);
	if (ip == NULL)
		return;
	sync_root();
	nlog = 0;
	log_on = 1;
	itrunc(ip, 0, 0);
	log_on = 0;
	iput(ip);
	sync_root();
	reset(async);
	broken = hk_failures;
	HK_CHECK(walk_free_chain() > 0);
	if (hk_failures != broken)
		return;			/* balloc() would read a broken chain. */
	/* balloc() reads the chain: allocate everything the list holds. */
	root = iget(DEV, fs, ROOTINO);
	HK_CHECK(root != NULL);
	if (root == NULL)
		return;
	while (fs->fs_tfree > 0 && fs->fs_nfree > 0) {
		struct buf *bp = balloc(root, 0);

		if (bp == NULL)
			break;
		brelse(bp);
	}
	HK_CHECK(u.u_error == 0);
	iput(root);
}

/*
 * i. A truncate that releases less than TRIM_RELEASE_MIN bytes does not
 * trim, and the next one at that size trims every block it frees.
 */
static void
test_release_size(void)
{
	struct inode *ip;
	int blocks;

	for (blocks = LARGE - 1; blocks <= LARGE; blocks++) {
		fresh(1);
		ip = make_file(blocks);
		if (ip == NULL)
			return;
		sync_root();
		nlog = 0;
		log_on = 1;
		itrunc(ip, 0, 0);
		log_on = 0;
		if (blocks < LARGE)
			HK_CHECK(count_requests(REQ_TRIM) == 0);
		else
			/* The data blocks and the indirect block. */
			HK_CHECK(count_requests(REQ_TRIM) == LARGE + 1);
		HK_CHECK(trim_inode == NULL);
		iput(ip);
	}
}

/* Whether the device's free list walks to its end over valid chain blocks. */
static int
chain_reads(void)
{
	u_char block[DEV_BSIZE];
	const struct fs *dfs = (const struct fs *)block;
	u_int nfree, hops, link;

	if (tf_read(SUPERB, block) != 0)
		return 0;
	nfree = dfs->fs_nfree;
	link = dfs->fs_free[0];
	for (hops = 0; hops < 8; hops++) {
		if (nfree > NICFREE)
			return 0;
		if (nfree == 0 || link == 0)
			return 1;
		if (tf_read(link, block) != 0)
			return 0;
		nfree = ((u_int *)block)[0];
		link = ((u_int *)block)[1];
	}
	return 0;
}

/* After a reset at every cut the free list on the device walks to its end. */
static void
check_chain_cuts(void)
{
	int cut, i, bad = 0;

	for (cut = 0; cut <= nlog; cut++) {
		tf_restore();
		for (i = 0; i < cut; i++) {
			if (reqlog[i].kind == REQ_WRITE)
				HK_CHECK(tf_write((unsigned)reqlog[i].blkno,
				    reqlog[i].data) == 0);
			else
				HK_CHECK(tf_ioctl(DIOCTRIM, &reqlog[i].blkno, 0) == 0);
		}
		HK_CHECK(checkpoint() == 0);
		tf_reset();
		if (!chain_reads()) {
			if (bad++ == 0)
				hk_note("cut %d of %d: the free list does not walk",
				    cut, nlog);
		}
	}
	HK_CHECK(bad == 0);
}

/*
 * j. On an MNT_ASYNC mount one file takes the chain block that empties the
 * in-core list, and two large truncates free that block and enough others to
 * write a new chain node. After a reset at every cut the free list on the
 * device walks to its end. The first file is sparse and has direct blocks
 * alone: reading an indirect block would push a delayed superblock out of
 * the cache ahead of the trim.
 */
static void
test_async_chain(void)
{
	struct inode *ip, *filler;
	daddr_t lbn, chain;

	fresh(1);
	ip = make_file(1);
	lbn = NDADDR + 1;
	filler = make_file((int)lbn);
	if (ip == NULL || filler == NULL)
		return;
	/* The indirect block exists, so each bmap() allocates one block. */
	for (; fs->fs_nfree > 1 && u.u_error == 0; lbn++)
		HK_CHECK(bmap(filler, lbn, B_WRITE, 0) > 0);
	filler->i_size = (off_t)lbn * DEV_BSIZE;
	filler->i_flag |= IUPD | ICHG;
	sync_root();
	HK_CHECK(checkpoint() == 0);
	tf_save();
	nlog = 0;
	log_on = 1;
	chain = fs->fs_free[0];
	HK_CHECK(bmap(ip, 1, B_WRITE, 0) == chain);
	ip->i_size = (off_t)(LARGE + 1) * DEV_BSIZE;
	itrunc(ip, 0, 0);
	itrunc(filler, 0, 0);
	sync_root();
	log_on = 0;
	HK_CHECK(u.u_error == 0);
	HK_CHECK(first_index(REQ_TRIM, chain) >= 0);
	check_chain_cuts();
}

/* Whether the buffer cache holds a delayed write of blkno. */
static int
write_delayed(daddr_t blkno)
{
	struct buf *bp;

	for (bp = buf; bp < &buf[NBUF]; bp++)
		if (bp->b_dev == DEV && bp->b_blkno == fsbtodb(blkno) &&
		    (bp->b_flags & (B_DELWRI | B_INVAL)) == B_DELWRI)
			return 1;
	return 0;
}

/*
 * k. On an MNT_ASYNC mount one truncate writes two chain nodes, the younger
 * with its last free, so the next allocation takes that node and writes a
 * superblock that names the older one. The frees between the two nodes do not
 * touch the buffer cache, so a delayed write of the older one stays in it.
 */
static void
test_async_nodes(void)
{
	struct inode *ip, *big;
	struct buf *bp;
	daddr_t older, younger;
	int frees = NDADDR + NINDIR + 1;	/* the indirect block too */

	fresh(1);
	ip = make_file(1);
	big = make_file(NDADDR + NINDIR);
	if (ip == NULL || big == NULL)
		return;
	/* The last of the frees is the one that writes the second node. */
	while ((int)fs->fs_nfree != 2 * NICFREE + 1 - frees && u.u_error == 0) {
		bp = balloc(ip, 0);
		if (bp == NULL)
			break;
		brelse(bp);
	}
	sync_root();
	HK_CHECK(checkpoint() == 0);
	tf_save();
	nlog = 0;
	log_on = 1;
	itrunc(big, 0, 0);
	HK_CHECK(u.u_error == 0 && fs->fs_nfree == 1);
	younger = fs->fs_free[0];
	bp = bread(DEV, younger);
	older = ((daddr_t *)bp->b_addr)[1];
	brelse(bp);
	HK_CHECK(first_index(REQ_TRIM, older) >= 0);
	HK_CHECK(!write_delayed(older));
	HK_CHECK(bmap(ip, 1, B_WRITE, 0) == younger);
	log_on = 0;
	check_chain_cuts();
}

/*
 * l. On an MNT_ASYNC mount a small file takes a block a large truncate
 * trimmed, its data write still delayed, and a small truncate makes that
 * block a chain node. Later frees write a younger node, and the next
 * allocation writes a superblock that names the first one. Small truncates
 * do not trim, and the node they write is still an unmapped block.
 */
static void
test_async_small_node(void)
{
	static daddr_t spare[2 * NICFREE + 50];
	struct inode *ip, *big, *small;
	struct buf *bp;
	daddr_t node, younger;
	int n, used = 0;

	fresh(1);
	ip = make_file(1);
	small = make_file(0);
	big = make_file(LARGE);
	if (ip == NULL || small == NULL || big == NULL)
		return;
	for (n = 0; n < 2 * NICFREE + 50; n++) {
		bp = balloc(ip, 0);
		if (bp == NULL)
			break;
		spare[n] = dbtofsb(bp->b_blkno);
		brelse(bp);
	}
	itrunc(big, 0, 0);
	sync_root();
	HK_CHECK(checkpoint() == 0);
	tf_save();
	nlog = 0;
	log_on = 1;
	node = fs->fs_free[fs->fs_nfree - 1];
	HK_CHECK(!tf_mapped((unsigned)node));
	HK_CHECK(bmap(small, 0, B_WRITE, 0) == node);
	small->i_size = DEV_BSIZE;
	while ((int)fs->fs_nfree < NICFREE && used < n)
		free(ip, spare[used++]);
	itrunc(small, 0, 0);
	HK_CHECK(fs->fs_nfree == 1 && (daddr_t)fs->fs_free[0] == node);
	while ((int)fs->fs_nfree < NICFREE && used < n)
		free(ip, spare[used++]);
	HK_CHECK(used < n);
	younger = spare[used];
	free(ip, younger);
	HK_CHECK(!write_delayed(node));
	HK_CHECK(bmap(ip, 1, B_WRITE, 0) == younger);
	log_on = 0;
	check_chain_cuts();
}

/* d. A trimmed block allocated again and written survives a reset. */
static void
test_reuse(void)
{
	struct inode *ip;
	daddr_t freed, again;
	u_char block[DEV_BSIZE], want[DEV_BSIZE];
	ino_t ino;

	fresh(0);
	ip = make_file(LARGE);
	if (ip == NULL)
		return;
	freed = IADDR(ip, 0);
	sync_root();
	nlog = 0;
	log_on = 1;
	itrunc(ip, 0, 0);
	HK_CHECK(first_index(REQ_TRIM, freed) >= 0);
	again = bmap(ip, 0, B_WRITE, 0);
	log_on = 0;
	HK_CHECK(again == freed);
	ino = ip->i_number;
	{
		struct buf *bp = getblk(DEV, again);

		pattern((u_char *)bp->b_addr, ino, 0);
		bwrite(bp);
	}
	ip->i_size = DEV_BSIZE;
	ip->i_flag |= IUPD | ICHG;
	iupdat(ip, &time, &time, 1);
	iput(ip);
	sync_root();
	reset(0);
	HK_CHECK(tf_read((unsigned)again, block) == 0);
	pattern(want, ino, 0);
	HK_CHECK(bcmp(block, want, DEV_BSIZE) == 0);
	HK_CHECK(check_references(ino) == 0);
}

/*
 * e. Create and delete files in a loop on the sparse image: with trim the
 * map's live count returns to its starting value.
 */
static unsigned live_start, live_end;

static void
test_live_share(void)
{
	struct inode *ip;
	int round;

	fresh(0);
	sync_root();
	live_start = tf_live();
	for (round = 0; round < 10; round++) {
		ip = make_file(LARGE + 12);
		if (ip == NULL)
			return;
		ip->i_nlink = 0;
		iput(ip);
		sync_root();
	}
	live_end = tf_live();
	HK_CHECK(live_end == live_start);
}

/* f. Unlink of an open file: the truncate waits for the last reference. */
static void
test_unlink_open(void)
{
	daddr_t freed[NDADDR + NINDIR + 1], indirect;
	struct inode *ip;
	ino_t ino;
	int nfreed;

	fresh(0);
	ip = make_file(LARGE + 3);
	if (ip == NULL)
		return;
	ino = ip->i_number;
	sync_root();
	nfreed = file_blocks(ip, freed, &indirect);
	ip->i_count++;
	ip->i_nlink = 0;
	ip->i_flag |= ICHG;
	tf_save();
	nlog = 0;
	log_on = 1;
	iput(ip);
	HK_CHECK(first_index(REQ_TRIM, freed[0]) < 0);
	iput(ip);
	log_on = 0;
	check_order(ino, freed, nfreed, indirect);
	HK_CHECK(check_every_cut(ino) < 0);
}

/*
 * g. A failed initialization write rolls the allocation back through
 * free(); the failed write latched in the mount, so the block is not
 * trimmed, and it is back on the free list.
 */
static void
test_failed_allocation(void)
{
	struct inode *ip;
	daddr_t bn, next;

	fresh(0);
	ip = make_file(1);
	if (ip == NULL)
		return;
	sync_root();
	next = fs->fs_free[fs->fs_nfree - 1];
	fail_write = next;
	nlog = 0;
	log_on = 1;
	bn = bmap(ip, 1, B_WRITE, B_SYNC);
	log_on = 0;
	HK_CHECK(bn < 0 && u.u_error == EIO);
	HK_CHECK(mount[0].m_write_error == EIO);
	HK_CHECK(first_index(REQ_TRIM, next) < 0);
	HK_CHECK(fs->fs_free[fs->fs_nfree - 1] == next);
	u.u_error = 0;
	mount[0].m_write_error = 0;
	iput(ip);
}

/*
 * h. A trim that fails in the flash latches its error in the mount, so the
 * next free of the same truncate does not trim. Both blocks reach the free
 * list. The journal after the failure is not used again: the mount keeps its
 * error until the reset that the next case starts with.
 */
static void
test_failed_trim(void)
{
	daddr_t freed[NDADDR + NINDIR + 1], indirect;
	struct inode *ip;
	int i, nfreed;

	fresh(0);
	ip = make_file(LARGE);
	if (ip == NULL)
		return;
	sync_root();
	nfreed = file_blocks(ip, freed, &indirect);
	HK_CHECK(nfreed == LARGE + 1);
	nlog = 0;
	log_on = 1;
	fail_trim = 1;
	itrunc(ip, 0, 0);
	fail_trim = 0;
	log_on = 0;
	HK_CHECK(mount[0].m_write_error == EIO);
	HK_CHECK(count_requests(REQ_TRIM) == 1);
	for (i = 0; i < nfreed; i++)
		HK_CHECK(on_free_list(freed[i]));
}

/*
 * j. The driver's EINVAL refuses a trim it has not started: the mount's
 * write error stays clear and the next free of the truncate asks again.
 */
static void
test_refused_trim(void)
{
	struct inode *ip;

	fresh(0);
	ip = make_file(LARGE);
	if (ip == NULL)
		return;
	sync_root();
	nlog = 0;
	log_on = 1;
	refuse_trim = 1;
	itrunc(ip, 0, 0);
	refuse_trim = 0;
	log_on = 0;
	HK_CHECK(mount[0].m_write_error == 0);
	HK_CHECK(count_requests(REQ_TRIM) == LARGE + 1);
	sync_root();
	iput(ip);
}

int
main(int argc, char **argv)
{
	if (argc != 2) {
		hk_note("usage: trim_order_test IMAGE");
		return 2;
	}
	image = argv[1];
	test_truncate(0, 0);
	test_truncate(1, 0);
	test_truncate(0, 2 * DEV_BSIZE + 100);
	test_truncate(1, (NDADDR + 5) * DEV_BSIZE);
	test_chain(0);
	test_chain(1);
	test_release_size();
	test_async_chain();
	test_async_nodes();
	test_async_small_node();
	test_reuse();
	test_live_share();
	test_unlink_open();
	test_failed_trim();
	test_refused_trim();
	test_failed_allocation();
	HK_CHECK(tf_faults() == 0);
	return hk_verdict("trim order");
}
