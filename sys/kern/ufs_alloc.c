/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/fs.h>
#include <sys/dir.h>
#include <sys/inode.h>
#include <sys/buf.h>
#include <sys/user.h>
#include <sys/kernel.h>
#include <sys/mount.h>
#include <sys/proc.h>
#include <sys/systm.h>

typedef struct fblk *FBLKP;

/*
 * The second balloc() last reported a full file system in; -1, which the
 * clock does not show, until the first report.
 */
static long full_reported = -1;

/*
 * Allocate a block in the file system.
 *
 * alloc will obtain the next available free disk block from the
 * free list of the specified device.  The super block has up to
 * NICFREE remembered free blocks; the last of these is read to
 * obtain NICFREE more...
 */
struct buf *
balloc(struct inode *ip __unused, int flags)
{
    register struct fs *fs;
    register struct buf *bp;
    daddr_t bno;

    fs = INODE_FILESYSTEM(ip);

    while (fs->fs_flock)
        sleep((caddr_t)&fs->fs_flock, PINOD);
    do {
        if (fs->fs_nfree <= 0)
            goto nospace;
        if (fs->fs_nfree > FS_NICFREE(fs)) {
            fserr (fs, "bad free count");
            goto nospace;
        }
        bno = fs->fs_free[--fs->fs_nfree];
        if (bno == 0)
            goto nospace;
    } while (badblock(fs, bno));
    if (fs->fs_nfree <= 0) {
        fs->fs_flock++;
        bp = bread(INODE_DEVICE(ip), FSBTODB(fs, bno));
        if (((bp->b_flags&B_ERROR) == 0) && (FSRESID(fs, bp, bno)==0)) {
#ifdef V7FS
            if (FS_ISV7(fs))
                v7_fblk_load(fs, (u_char *)FSBADDR(fs, bp, bno));
            else
#endif
            {
            register struct fblk *fbp;

            fbp = (FBLKP) bp->b_addr;
            *((FBLKP)&fs->fs_nfree) = *fbp;
            }
        }
        brelse(bp);
        /*
         * Write the superblock back, synchronously if requested,
         * so that the free list pointer won't point at garbage.
         * We can still end up with dups in free if we then
         * use some of the blocks in this freeblock, then crash
         * without a sync.
         */
#ifdef V7FS
        if (FS_ISV7(fs))
#ifdef TRIM_ON_FREE
            (void) v7_sbwrite(fs_mount(fs), 1);
#else
            (void) v7_sbwrite(fs_mount(fs), !(fs->fs_flags & MNT_ASYNC));
#endif
        else
#endif
        {
        bp = getblk(INODE_DEVICE(ip), SUPERB);
        {
            register struct fs *fps;

            fps = (struct fs*) bp->b_addr;
            *fps = *fs;
            /*
             * fs_fmod and fs_time describe the image on the disk, so
             * they are set in the copy and the in-core superblock keeps
             * its own. Clearing fs_fmod in core would end the refill
             * with the superblock marked clean, although the allocation
             * completing below decrements fs_tfree after this copy;
             * ufs_sync() writes the superblock only while the flag is
             * set, so the flag has to survive this write.
             * Writing the flag set would instead leave a 1 on the disk,
             * which mountfs() keeps on a read-only mount and ufs_sync()
             * answers with its read-only panic (code K56).
             */
            fps->fs_fmod = 0;
            fps->fs_time = time.tv_sec;
        }
        /*
         * A kernel that trims writes the superblock through on every mount:
         * bno leaves the chain here, and a free() of it may trim it while a
         * delayed superblock on the device still named it.
         */
#ifndef TRIM_ON_FREE
        if (fs->fs_flags & MNT_ASYNC)
            bdwrite(bp);
        else
#endif
            bwrite(bp);
        }
        fs->fs_flock = 0;
        wakeup((caddr_t)&fs->fs_flock);
        if (fs->fs_nfree <=0)
            goto nospace;
    }
    bp = FSGETBLK(fs, INODE_DEVICE(ip), bno);
#ifdef V7FS
    /*
     * A failed read must not reach the disk as the other part's data,
     * and a part the device did not deliver is no block to hand out.
     * The block left the chain above; it is counted out of the free
     * total and stays out of service until a checker reclaims it, since
     * a block returned to the chain would fail every later allocation.
     */
    if ((bp->b_flags & B_ERROR) ||
        (FS_DBSHIFT(fs) && FSRESID(fs, bp, bno))) {
        brelse(bp);
        fs->fs_fmod = 1;
        FS_TALLY_DOWN(fs, fs_tfree);
        u.u_error = EIO;
        return(NULL);
    }
    fs_mount(fs)->m_lastalloc = bno;
#endif
    bp->b_resid = 0;
    if (flags & B_CLRBUF)
        bzero (FSBADDR(fs, bp, bno), FS_BSIZE(fs));
    fs->fs_fmod = 1;
    FS_TALLY_DOWN(fs, fs_tfree);
    return(bp);

nospace:
    /*
     * The counts are corrected in core, which is a superblock change like
     * any other: the flag carries it to ufs_sync()'s superblock write.
     */
    fs->fs_nfree = 0;
    fs->fs_tfree = 0;
    fs->fs_fmod = 1;
    /*
     * The caller holds the inode lock and may hold an indirect block, so
     * the refusal does not sleep. A program that repeats the write reaches
     * this point as fast as it can call, so one report a second goes out,
     * whichever file systems are full.
     */
    if (full_reported != time.tv_sec) {
        full_reported = time.tv_sec;
        fserr (fs, "file system full");
        uprintf("\n%s: write failed, file system full\n", fs->fs_fsmnt);
    }
    u.u_error = ENOSPC;
    return(NULL);
}

/*
 * Allocate an inode in the file system.
 *
 * Allocate an unused I node on the specified device.  Used with file
 * creation.  The algorithm keeps up to NICINOD spare I nodes in the
 * super block.  When this runs out, a linear search through the I list
 * is instituted to pick up NICINOD more.
 */
struct inode *
ialloc(struct inode *pip __unused)
{
    register struct fs *fs;
    register struct buf *bp;
    register struct inode *ip;
    int i;
    struct dinode *dp;
    ino_t ino;
    daddr_t adr;
    ino_t inobas;
    int first;
    char    *emsg = "no inodes free";

    fs = INODE_FILESYSTEM(pip);
    if (fs->fs_ninode < 0 || fs->fs_ninode > NICINOD) {
        fs->fs_ninode = 0;
        u.u_error = EIO;
        return(NULL);
    }
    /* The new inode takes the caller's user ID, which the format must hold. */
    if (FS_WIDE16(fs, u.u_uid)) {
        u.u_error = EOVERFLOW;
        return(NULL);
    }
    while (fs->fs_ilock)
        sleep((caddr_t)&fs->fs_ilock, PINOD);
loop:
    if (fs->fs_ninode > 0) {
        ino = fs->fs_inode[--fs->fs_ninode];
        if (ino <= ROOTINO)
            goto loop;
        ip = iget(INODE_DEVICE(pip), fs, ino);
        if (ip == NULL)
            return(NULL);
        if (ip->i_mode == 0) {
            bzero((caddr_t)ip->i_addr,sizeof(ip->i_addr));
            ip->i_flags = 0;
            fs->fs_fmod = 1;
            FS_TALLY_DOWN(fs, fs_tinode);
            return(ip);
        }
        /*
         * Inode was allocated after all.
         * Look some more.
         */
        iput(ip);
        goto loop;
    }
    fs->fs_ilock++;
    if (fs->fs_nbehind < 4 * NICINOD) {
        first = 1;
        ino = fs->fs_lasti;
#ifdef DIAGNOSTIC
        if (FS_ITOO(fs, ino))
            panic("K38");
#endif
        adr = FS_ITOD(fs, ino);
    } else {
fromtop:
        first = 0;
        ino = 1;
        adr = FS_SUPERB(fs)+1;
        fs->fs_nbehind = 0;
    }
    inobas = 0;
    for (; (u_long)adr < fs->fs_isize; adr++) {
        inobas = ino;
        bp = bread(INODE_DEVICE(pip), FSBTODB(fs, adr));
        if ((bp->b_flags & B_ERROR) || FSRESID(fs, bp, adr)) {
            brelse(bp);
            ino += FS_INOPB(fs);
            continue;
        }
        dp = (struct dinode*) FSBADDR(fs, bp, adr);
        for (i = 0;i < FS_INOPB(fs);i++) {
            if (dp->di_mode != 0)
                goto cont;
            if (ifind(INODE_DEVICE(pip), ino))
                goto cont;
            fs->fs_inode[fs->fs_ninode++] = ino;
            if (fs->fs_ninode >= NICINOD)
                break;
        cont:
            ino++;
            dp++;
        }
        brelse(bp);
        if (fs->fs_ninode >= NICINOD)
            break;
    }
    if (fs->fs_ninode < NICINOD && first) {
        /*
         * fs_inode[0 .. fs_ninode) holds distinct inode numbers: neither
         * ifree()'s append nor the pop at loop: tests for membership, so
         * a number recorded twice is handed out, found allocated by
         * iget(), put back and read again. This pass covers
         * [1, fs_isize) where the first covered [fs_lasti, fs_isize), a
         * superset, so it reaches every entry the first pass recorded;
         * keeping the count appends each of them a second time, and
         * discarding it loses no inode for that same reason.
         * tests/kernel/ialloc_test.c is the oracle.
         */
        fs->fs_ninode = 0;
        goto fromtop;
    }
    fs->fs_lasti = inobas;
    fs->fs_ilock = 0;
    wakeup((caddr_t)&fs->fs_ilock);
    if (fs->fs_ninode > 0)
        goto loop;
    fserr (fs, emsg);
    uprintf("\n%s: %s\n", fs->fs_fsmnt, emsg);
    u.u_error = ENOSPC;
    return(NULL);
}

#ifdef TRIM_ON_FREE
/*
 * Trim a block free() is about to return to the free list. The option
 * TRIM_ON_FREE selects it (sys/arch/rp2040/doc/STORAGE.md).
 *
 * The flash root's Dhara journal keeps one request order and a reset
 * restores a prefix of it, so a restored trim comes with every request
 * submitted before it. A block may be trimmed once the write that removes
 * its last reference is submitted and until the allocator can hand it out
 * again. Each caller of free() submits that write first: itrunc() writes
 * the inode and indirtrunc() the cleared indirect block before they free,
 * and bmap() frees a block that no pointer names. The trim precedes the
 * push and the chain write in free(), so a block that becomes a free-list
 * chain node is mapped again by that write.
 *
 * A write error latched in the mount means a releasing write may have
 * failed, so the block stays mapped. The driver's EIO latches there too: a
 * trim that fails inside Dhara can leave the journal in recovery or live
 * sectors unreadable, so later frees stop trimming and ufs_sync() reports
 * the error. Its EINVAL refuses a block or unit outside its map before it
 * writes to the flash, so it does not latch. balloc() writes the superblock
 * through when it takes a chain block, on an MNT_ASYNC mount as well, so the
 * superblock on the device does not name a block that free() trims. A
 * block smaller than the device block (V7FS) shares it with a neighbor and
 * is left alone.
 *
 * A trim programs the flash as a write does and pays only for space that
 * stays free, so the blocks of a truncate that releases less than
 * TRIM_RELEASE_MIN bytes (itrunc()) stay mapped: short-lived files reuse
 * them at once. trim_inode names the inode of the large truncate. A second
 * large truncate that starts while the first sleeps takes it over, which
 * leaves the rest of the first one's blocks mapped.
 */
struct inode *trim_inode;

static void
free_trim(struct inode *ip, struct fs *fs, daddr_t bno)
{
    struct mount *mp;
    int error;

#ifdef V7FS
    if (FS_DBSHIFT(fs) != 0)
        return;
#endif
    mp = (struct mount *)((caddr_t)fs - offsetof(struct mount, m_filsys));
    if (mp->m_write_error == 0 && ip == trim_inode) {
        error = bdev_trim(INODE_DEVICE(ip), FSBTODB(fs, bno));
        if (error == EIO)
            mp->m_write_error = error;
    }
}
#endif

/*
 * Free a block or fragment.
 *
 * Place the specified disk block back on the free list of the
 * specified device.
 */
void
free(struct inode *ip, daddr_t bno)
{
    register struct fs *fs;
    register struct buf *bp;
    struct fblk *fbp;

    fs = INODE_FILESYSTEM(ip);
    if (badblock (fs, bno)) {
        printf("bad block %ld, ino %d\n", bno, ip->i_number);
        return;
    }
#ifdef TRIM_ON_FREE
    free_trim(ip, fs, bno);
#endif
    while (fs->fs_flock)
        sleep((caddr_t)&fs->fs_flock, PINOD);
    if (fs->fs_nfree <= 0) {
        fs->fs_nfree = 1;
        fs->fs_free[0] = 0;
    }
    if (fs->fs_nfree >= FS_NICFREE(fs)) {
        fs->fs_flock++;
        bp = FSGETBLK(fs, INODE_DEVICE(ip), bno);
#ifdef V7FS
        if (FS_ISV7(fs)) {
            if (bp->b_flags & B_ERROR) {
                /* The chain cannot take the block; it stays allocated. */
                brelse(bp);
                fs->fs_flock = 0;
                wakeup((caddr_t)&fs->fs_flock);
                return;
            }
            v7_fblk_store(fs, (u_char *)FSBADDR(fs, bp, bno));
        } else
#endif
        {
        fbp = (FBLKP) bp->b_addr;
        *fbp = *((FBLKP)&fs->fs_nfree);
        }
        fs->fs_nfree = 0;
        /*
         * Written through where free() trims: bno is unmapped until this
         * write, and balloc() can write a superblock that names it without
         * flushing the cache first.
         */
#ifndef TRIM_ON_FREE
        if (fs->fs_flags & MNT_ASYNC)
            bdwrite(bp);
        else
#endif
            bwrite(bp);
        fs->fs_flock = 0;
        wakeup((caddr_t)&fs->fs_flock);
    }
    fs->fs_free[fs->fs_nfree++] = bno;
    fs->fs_tfree++;
    fs->fs_fmod = 1;
}

/*
 * Free an inode.
 *
 * Free the specified I node on the specified device.  The algorithm
 * stores up to NICINOD I nodes in the super block and throws away any more.
 */
void
ifree(struct inode *ip __unused, ino_t ino)
{
    register struct fs *fs;

    fs = INODE_FILESYSTEM(ip);
    fs->fs_tinode++;
    if (fs->fs_ilock)
        return;
    if (fs->fs_ninode >= NICINOD) {
        if (fs->fs_lasti > ino)
            fs->fs_nbehind++;
        return;
    }
    fs->fs_inode[fs->fs_ninode++] = ino;
    fs->fs_fmod = 1;
}

/*
 * Fserr prints the name of a file system with an error diagnostic.
 *
 * The form of the error message is:
 *  fs: error message
 */
void
fserr(struct fs *fp, char *cp)
{
    printf ("%s: %s\n", fp->fs_fsmnt, cp);
}
