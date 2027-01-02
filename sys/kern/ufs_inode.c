/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/inode.h>
#include <sys/fs.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/kernel.h>
#include <sys/buf.h>
#include <sys/systm.h>
#include <sys/syslog.h>
#include <sys/capacity.h>

#ifdef COMPACT_INODE_FIELDS
_Static_assert (IXMOD <= 0xffffU,
    "transient inode flags must fit i_flag");
_Static_assert ((UF_SETTABLE | SF_SETTABLE) <= 0xffffU,
    "persistent inode flags must fit i_flags");
_Static_assert ((NPROC * (NFILE + 3)) <= 0xffffU,
    "fixed references must fit i_count");
#endif

u_int nextinodeid;
struct inode *rootdir;

#ifndef LINEAR_INODE_CACHE
#define INOHSZ              16      /* must be power of two */
#define INOHASH(dev,ino)    (((dev)+(ino))&(INOHSZ-1))

union ihead {                       /* inode LRU cache, stolen */
    union  ihead *ih_head[2];
    struct inode *ih_chain[2];
} ihead[INOHSZ];
#endif

struct inode *ifreeh, **ifreet;

#ifdef DIAGNOSTIC
/* The proc slot of the process that holds each locked inode (sys/inode.h). */
u_char inode_holder[NINODE];
_Static_assert (NPROC <= 256, "a proc slot fits a holder entry");

void
inode_hold(struct inode *ip)
{
    ip->i_flag |= ILOCKED;
    inode_holder[ip - inode] = u.u_procp - proc;
}
#endif

/*
 * Initialize hash links for inodes
 * and build inode free list.
 */
void
ihinit(void)
{
    register int i;
    register struct inode *ip = inode;
#ifndef LINEAR_INODE_CACHE
    register union  ihead *ih = ihead;

    for (i = INOHSZ; --i >= 0; ih++) {
        ih->ih_head[0] = ih;
        ih->ih_head[1] = ih;
    }
#endif
    ifreeh = ip;
    ifreet = &ip->i_freef;
    ip->i_freeb = &ifreeh;
#ifndef LINEAR_INODE_CACHE
    ip->i_forw = ip;
    ip->i_back = ip;
#endif
    for (i = NINODE; --i > 0; ) {
        ++ip;
#ifndef LINEAR_INODE_CACHE
        ip->i_forw = ip;
        ip->i_back = ip;
#endif
        *ifreet = ip;
        ip->i_freeb = ifreet;
        ifreet = &ip->i_freef;
    }
    ip->i_freef = NULL;
}

/*
 * Find an inode if it is incore.
 */
struct inode *
ifind(register dev_t dev, register ino_t ino)
{
    register struct inode *ip;
#ifndef LINEAR_INODE_CACHE
    union ihead *ih;

    ih = &ihead[INOHASH(dev, ino)];
    for (ip = ih->ih_chain[0]; ip != (struct inode *)ih; ip = ip->i_forw)
#else
    for (ip = inode; ip < &inode[NINODE]; ip++)
#endif
        if (ino == ip->i_number && dev == INODE_DEVICE(ip))
            return(ip);
    return((struct inode *)NULL);
}

/*
 * Look up an inode by device,inumber.
 * If it is in core (in the inode structure),
 * honor the locking protocol.
 * If it is not in core, read it in from the
 * specified device.
 * If the inode is mounted on, perform
 * the indicated indirection.
 * In all cases, a pointer to a locked
 * inode structure is returned.
 *
 * panic: no imt -- if the mounted file
 *  system is not in the mount table.
 *  "cannot happen"
 */
struct inode *
iget(dev_t dev, register struct fs *fs, ino_t ino)
{
    register struct inode *ip;
#ifndef LINEAR_INODE_CACHE
    union ihead *ih;
#endif
    struct buf *bp;
    struct dinode *dp;

    /* Before the number selects a device block. */
    if (FS_BADINO(fs, ino))
        return(NULL);
loop:
#ifndef LINEAR_INODE_CACHE
    ih = &ihead[INOHASH(dev, ino)];
    for (ip = ih->ih_chain[0]; ip != (struct inode *)ih; ip = ip->i_forw)
#else
    for (ip = inode; ip < &inode[NINODE]; ip++)
#endif
        if (ino == ip->i_number && dev == INODE_DEVICE(ip)) {
            /*
             * Following is essentially an inline expanded
             * copy of igrab(), expanded inline for speed,
             * and so that the test for a mounted on inode
             * can be deferred until after we are sure that
             * the inode isn't busy.
             */
            if ((ip->i_flag&ILOCKED) != 0) {
                ip->i_flag |= IWANT;
                sleep((caddr_t)ip, PINOD);
                goto loop;
            }
            if ((ip->i_flag&IMOUNT) != 0) {
                register struct mount *mp;

                for (mp = &mount[0]; mp < &mount[NMOUNT]; mp++)
                    if(mp->m_inodp == ip) {
                        dev = mp->m_dev;
                        fs = &mp->m_filsys;
                        ino = ROOTINO;
                        goto loop;
                    }
                panic("K42");
            }
            if (ip->i_count == 0) {     /* ino on free list */
                register struct inode *iq;

                ip->i_wsel = NULL;
                iq = ip->i_freef;
                if (iq)
                    iq->i_freeb = ip->i_freeb;
                else
                    ifreet = ip->i_freeb;
                *ip->i_freeb = iq;
                ip->i_freef = NULL;
                ip->i_freeb = NULL;
            }
            ip->i_count++;
            capacity_note(CAPACITY_INODE, 0);
            inode_hold(ip);
            return(ip);
        }

    ip = ifreeh;
    if (ip == NULL) {
        log(LOG_ERR, "inode: table full\n");
        capacity_note(CAPACITY_INODE, 1);
        u.u_error = ENFILE;
        return(NULL);
    }
    if (ip->i_count)
        panic("K43");
    {
    register struct inode *iq;

    iq = ip->i_freef;
    if (iq)
        iq->i_freeb = &ifreeh;
    ifreeh = iq;
    }
    ip->i_freef = NULL;
    ip->i_freeb = NULL;
#ifndef LINEAR_INODE_CACHE
    /* Move the reused inode to the chain for its new (ino, dev) pair. */
    remque(ip);
    insque(ip, ih);
#endif
#ifdef SINGLE_UFS_ROOT
    if (dev != mount[0].m_dev || fs != &mount[0].m_filsys)
        panic("K44");
#else
    ip->i_dev = dev;
    ip->i_fs = fs;
#endif
    ip->i_number = ino;
    cacheinval(ip);
    ip->i_flag = 0;
    inode_hold(ip);
    ip->i_count++;
    capacity_note(CAPACITY_INODE, 0);
    ip->i_lastr = 0;
    ip->i_wsel = NULL;
    /* A slot awaiting disk input cannot identify its former device alias. */
    ip->i_mode = 0;
    /*
     * The link count is the previous occupant's, or zero in an unused
     * slot, until the read replaces it. Every error exit below releases
     * the slot, and irele() truncates and frees an inode whose count is
     * zero.
     */
    ip->i_nlink = 1;
    bp = bread(dev, FSBTODB(fs, FS_ITOD(fs, ino)));
    /*
     * Check I/O errors
     */
    if ((bp->b_flags&B_ERROR) != 0) {
        brelse(bp);
#ifndef LINEAR_INODE_CACHE
        /* Remove the failed inode from its hash chain. */
        remque(ip);
        ip->i_forw = ip;
        ip->i_back = ip;
#endif
        /*
         * we also loose its inumber, just in case (as iput
         * doesn't do that any more) - but as it isn't on its
         * hash chain, I doubt if this is really necessary .. kre
         * (probably the two methods are interchangable)
         */
        ip->i_number = 0;
        iput(ip);
        return(NULL);
    }
#ifdef V7FS
    if (FS_ISV7(fs)) {
        int bad = v7_iread(ip, (u_char *)FSBADDR(fs, bp, FS_ITOD(fs, ino)) +
            FS_ITOO(fs, ino) * sizeof(struct dinode));

        brelse(bp);
        if (bad) {
            u.u_error = bad;
#ifndef LINEAR_INODE_CACHE
            remque(ip);
            ip->i_forw = ip;
            ip->i_back = ip;
#endif
            ip->i_number = 0;
            iput(ip);
            return (NULL);
        }
        return (ip);
    }
#endif
    dp = (struct dinode*) bp->b_addr;
    dp += itoo(ino);
#ifdef COMPACT_INODE_FIELDS
    if (!INODE_PERSISTENT_FLAGS_SUPPORTED(dp->di_flags)) {
        brelse(bp);
        u.u_error = EIO;
#ifndef LINEAR_INODE_CACHE
        remque(ip);
        ip->i_forw = ip;
        ip->i_back = ip;
#endif
        ip->i_number = 0;
        iput(ip);
        return(NULL);
    }
#endif
    ip->i_ic1 = dp->di_ic1;
    ip->i_flags = dp->di_flags;
    ip->i_ic2 = dp->di_ic2;
    bcopy(dp->di_addr, ip->i_addr, NADDR * sizeof (daddr_t));
    brelse(bp);
    return (ip);
}

/*
 * Convert a pointer to an inode into a reference to an inode.
 *
 * This is basically the internal piece of iget (after the
 * inode pointer is located) but without the test for mounted
 * filesystems.  It is caller's responsibility to check that
 * the inode pointer is valid.
 */
void
igrab(register struct inode *ip)
{
    while ((ip->i_flag&ILOCKED) != 0) {
        ip->i_flag |= IWANT;
        sleep((caddr_t)ip, PINOD);
    }
    if (ip->i_count == 0) {     /* ino on free list */
        register struct inode *iq;

        ip->i_wsel = NULL;
        iq = ip->i_freef;
        if (iq)
            iq->i_freeb = ip->i_freeb;
        else
            ifreet = ip->i_freeb;
        *ip->i_freeb = iq;
        ip->i_freef = NULL;
        ip->i_freeb = NULL;
    }
    ip->i_count++;
    capacity_note(CAPACITY_INODE, 0);
    inode_hold(ip);
}

/*
 * Decrement reference count of
 * an inode structure.
 * On the last reference,
 * write the inode out and if necessary,
 * truncate and deallocate the file.
 */
void
iput(register struct inode *ip)
{
#ifdef notnow
    /*
     * This code requires a lot of workarounds, you have to change
     * lots of places to gratuitously lock just so we can unlock it.
     * Not worth it.  -- KB
     */
    if ((ip->i_flag & ILOCKED) == 0)
        panic("K45");
#endif
    IUNLOCK(ip);
    irele(ip);
}

void
irele(register struct inode *ip)
{
    if (ip->i_count == 1) {
        inode_hold(ip);
        if (ip->i_nlink <= 0 && INODE_FILESYSTEM(ip)->fs_ronly == 0) {
            itrunc (ip, (off_t) 0, 0);
            ip->i_mode = 0;
            ip->i_rdev = 0;
            ip->i_flag |= IUPD|ICHG;
            ifree(ip, ip->i_number);
        }
        IUPDAT(ip, &time, &time, 0);
        IUNLOCK(ip);
        ip->i_flag = 0;
        ip->i_wsel = NULL;
        /*
         * Put the inode on the end of the free list.
         * Possibly in some cases it would be better to
         * put the inode at the head of the free list,
         * (eg: where i_mode == 0 || i_number == 0)
         * but I will think about that later .. kre
         * (i_number is rarely 0 - only after an i/o error in iget,
         * where i_mode == 0, the inode will probably be wanted
         * again soon for an ialloc, so possibly we should keep it)
         */
        if (ifreeh) {
            *ifreet = ip;
            ip->i_freeb = ifreet;
        } else {
            ifreeh = ip;
            ip->i_freeb = &ifreeh;
        }
        ip->i_freef = NULL;
        ifreet = &ip->i_freef;
    } else if (!(ip->i_flag & ILOCKED))
        ITIMES(ip, &time, &time);
    ip->i_count--;
}

/*
 * Check accessed and update flags on
 * an inode structure.
 * If any are on, update the inode
 * with the current time.
 * If waitfor set, then must insure
 * i/o order so wait for the write to complete.
 */
int
iupdat(struct inode *ip, struct timeval *ta, struct timeval *tm, int waitfor)
{
    register struct buf *bp;
    register struct dinode *dp;
    register struct inode *tip = ip;
    int dirty_flags, io_error;

    dirty_flags = tip->i_flag & (IUPD|IACC|ICHG|IMOD);
    if (dirty_flags == 0)
        return (0);
    if (INODE_FILESYSTEM(tip)->fs_ronly)
        return (0);
    bp = bread(INODE_DEVICE(tip), FSBTODB(INODE_FILESYSTEM(tip),
        FS_ITOD(INODE_FILESYSTEM(tip), tip->i_number)));
    if (bp->b_flags & B_ERROR) {
        int read_error = geterror(bp);

        brelse(bp);
        return (read_error);
    }
    if (tip->i_flag&IACC)
        tip->i_atime = ta->tv_sec;
    if (tip->i_flag&IUPD)
        tip->i_mtime = tm->tv_sec;
    if (tip->i_flag&ICHG)
        tip->i_ctime = time.tv_sec;
    tip->i_flag &= ~(IUPD|IACC|ICHG|IMOD);
#ifdef V7FS
    if (FS_ISV7(INODE_FILESYSTEM(tip))) {
        io_error = v7_iwrite(tip, (u_char *)FSBADDR(INODE_FILESYSTEM(tip),
            bp, FS_ITOD(INODE_FILESYSTEM(tip), tip->i_number)) +
            FS_ITOO(INODE_FILESYSTEM(tip), tip->i_number) *
            sizeof(struct dinode));
        if (io_error) {
            brelse(bp);
            tip->i_flag |= dirty_flags;
            return (io_error);
        }
    } else
#endif
    {
    dp = (struct dinode*) bp->b_addr + itoo (tip->i_number);
    dp->di_ic1 = tip->i_ic1;
    dp->di_flags = tip->i_flags;
    dp->di_ic2 = tip->i_ic2;
    bcopy(ip->i_addr, dp->di_addr, NADDR * sizeof (daddr_t));
    }
    if (waitfor) {
        io_error = bwrite(bp);
        if (io_error)
            tip->i_flag |= dirty_flags;
        return (io_error);
    }
    bdwrite(bp);
    return (0);
}

#define SINGLE  0   /* index of single indirect block */
#define DOUBLE  1   /* index of double indirect block */
#define TRIPLE  2   /* index of triple indirect block */

static void
trsingle(register struct inode *ip, struct buf *bp, daddr_t last)
{
    register const daddr_t *bstart, *bstop;
    const daddr_t *blarray = (const daddr_t*) bp->b_addr;

    bstart = &blarray[FS_NINDIR(INODE_FILESYSTEM(ip)) - 1];
    bstop = &blarray[last];
    for (; bstart > bstop; --bstart)
        if (*bstart)
            free (ip, *bstart);
}

/*
 * Release blocks associated with the inode ip and
 * stored in the indirect block bn.  Blocks are free'd
 * in LIFO order up to (but not including) lastbn.  If
 * level is greater than SINGLE, the block is an indirect
 * block and recursive calls to indirtrunc must be used to
 * cleanse other indirect blocks.
 *
 * NB: triple indirect blocks are untested.
 */
void
indirtrunc(struct inode *ip, daddr_t bn, daddr_t lastbn, int level, int aflags)
{
    register struct buf *bp;
    daddr_t nb, last;
    long factor;

    /*
     * Calculate index in current block of last
     * block to be kept.  -1 indicates the entire
     * block so we need not calculate the index.
     */
    switch (level) {
    default:
    case SINGLE:
        factor = 1;
        break;
    case DOUBLE:
        factor = FS_NINDIR(INODE_FILESYSTEM(ip));
        break;
    case TRIPLE:
        factor = FS_NINDIR(INODE_FILESYSTEM(ip)) * FS_NINDIR(INODE_FILESYSTEM(ip));
        break;
    }
    last = lastbn;
    if (lastbn > 0)
        last = last / factor;
    /* Before the address selects a block to read, clear and write. */
    if (FS_BADADDR(INODE_FILESYSTEM(ip), bn)) {
        u.u_error = EIO;
        return;
    }
    /*
     * Get buffer of block pointers, zero those
     * entries corresponding to blocks to be free'd,
     * and update on disk copy first.
     */
    {
        register daddr_t *bap;
        register struct buf *cpy;

        bp = bread(INODE_DEVICE(ip), FSBTODB(INODE_FILESYSTEM(ip), bn));
        if (bp->b_flags&B_ERROR) {
            brelse(bp);
            return;
        }
        cpy = geteblk();
        bcopy (FSBADDR(INODE_FILESYSTEM(ip), bp, bn), cpy->b_addr,
            FS_BSIZE(INODE_FILESYSTEM(ip)));
        bap = (daddr_t*) FSBADDR(INODE_FILESYSTEM(ip), bp, bn);
        bzero((caddr_t)&bap[last + 1],
            (u_int)(FS_NINDIR(INODE_FILESYSTEM(ip)) - (last + 1)) * sizeof(daddr_t));
        if ((aflags & B_SYNC) || lastbn >= 0) {
            /*
             * A block that keeps some of its entries stays named by the
             * inode, so its cleared entries reach the device before the
             * blocks they named are freed, as the inode does in itrunc().
             * A block freed whole is already unnamed on the device.  When
             * the write fails nothing below this block is freed.
             */
            int error = bwrite(bp);

            if (error && lastbn >= 0) {
                /*
                 * The device still names the entries.  A delayed copy of
                 * the cleared block stays in the cache for the next sync
                 * to write, so a later growth of the file maps none of
                 * them; they stay allocated until that write or fsck.
                 */
                bp = bread(INODE_DEVICE(ip), FSBTODB(INODE_FILESYSTEM(ip), bn));
                if (bp->b_flags & B_ERROR)
                    brelse(bp);
                else {
                    bap = (daddr_t*) FSBADDR(INODE_FILESYSTEM(ip), bp, bn);
                    bzero((caddr_t)&bap[last + 1],
                        (u_int)(FS_NINDIR(INODE_FILESYSTEM(ip)) - (last + 1)) *
                        sizeof(daddr_t));
                    bdwrite(bp);
                }
                u.u_error = error;
                brelse(cpy);
                return;
            }
        } else
            bawrite(bp);
        bp = cpy;
    }

    /*
     * Optimized for single indirect blocks, i.e. until a file is
     * greater than 4K + 256K you don't have to do a mapin/mapout
     * for every entry.  The mapin/mapout is required since free()
     * may have to map an item in.  Have to use another routine
     * since it requires 1K of kernel stack to get around the problem
     * and that doesn't work well with recursion.
     */
    if (level == SINGLE)
        trsingle (ip, bp, last);
    else {
        register daddr_t *bstart, *bstop;

        bstart = (daddr_t*) bp->b_addr;
        bstop = &bstart[last];
        bstart += FS_NINDIR(INODE_FILESYSTEM(ip)) - 1;
        /*
         * Recursively free totally unused blocks.
         */
        for (;bstart > bstop;--bstart) {
            nb = *bstart;
            if (nb) {
                indirtrunc(ip,nb,(daddr_t)-1, level-1, aflags);
                free(ip, nb);
            }
        }

        /*
         * Recursively free last partial block.
         */
        if (lastbn >= 0) {
            nb = *bstop;
            last = lastbn % factor;
            if (nb != 0)
                indirtrunc(ip, nb, last, level - 1, aflags);
        }
    }
    brelse(bp);
}

/*
 * The addresses itrunc() releases, taken before the inode is shortened.
 * The frees read them after the shortened inode is written, so they live in
 * a copy: the native layout keeps the seven addresses alone, and V7FS keeps
 * a whole inode, because v7_addr_get() reads through one.
 */
#ifdef V7FS
#define ITRUNC_SAVE(ip)         (tip = *(ip))
#define ITRUNC_FREE_INODE(ip)   (&tip)
#define SAVED_IB(l)             IADDR_IB(&tip, (l))
#define SAVED_IB_CLEAR(l)       IADDR_IB_SET(&tip, (l), 0)
#define SAVED_DB(i)             IADDR_DB(&tip, (i))
#define SAVED_DB_CLEAR(i)       IADDR_DB_SET(&tip, (i), 0)
#else
#define ITRUNC_SAVE(ip) do { \
        int n; \
        for (n = 0; n < NIADDR; n++) \
            saved_ib[n] = IADDR_IB((ip), n); \
        for (n = 0; n < NDADDR; n++) \
            saved_db[n] = IADDR_DB((ip), n); \
    } while (0)
#define ITRUNC_FREE_INODE(ip)   (ip)
#define SAVED_IB(l)             saved_ib[l]
#define SAVED_IB_CLEAR(l)       (saved_ib[l] = 0)
#define SAVED_DB(i)             saved_db[i]
#define SAVED_DB_CLEAR(i)       (saved_db[i] = 0)
#endif

/*
 * Truncate the inode ip to at most
 * length size.  Free affected disk
 * blocks -- the blocks of the file
 * are removed in reverse order.
 *
 * NB: triple indirect blocks are untested.
 */
void
itrunc(register struct inode *oip, off_t length, int ioflags)
{
    daddr_t lastblock;
    register int i;
    register struct inode *ip;
    daddr_t bn, lastiblock[NIADDR];
    struct buf *bp;
    int offset, level;
#ifdef V7FS
    struct inode tip;       /* v7_addr_get() takes an inode */
#else
    daddr_t saved_ib[NIADDR], saved_db[NDADDR];
#endif
    int aflags;
#ifdef TRIM_ON_FREE
    int large;
#endif

    if (length < 0) {
        u.u_error = EINVAL;
        return;
    }

    aflags = B_CLRBUF;
    if (ioflags & IO_SYNC)
        aflags |= B_SYNC;

    /*
     * special hack for pipes, since size for them isn't the size of
     * the file, it's the amount currently waiting for transfer.  It's
     * unclear that this will work, though, because pipes can (although
     * rarely do) get bigger than MAXPIPSIZ.  Don't think it worked
     * in V7 either, I don't really understand what's going on.
     */
    if (oip->i_flag & IPIPE)
        oip->i_size = MAXPIPSIZ;
    else if (oip->i_size == length) {
        /*
         * An extending write can publish an indirect block in the inode and
         * then fail to allocate the block below it (bmap() keeps initialized
         * ancestors), which leaves the size where it was.  A truncation to
         * zero of a block-mapped file therefore runs the release path even
         * at size zero: irele() relies on it before ifree(), and ialloc()
         * clears the addresses of a reused inode, so a block the inode still
         * names at that point stays allocated with no owner until fsck.
         * Device inodes hold the device number in the first address and
         * take the early return.
         */
        int type = oip->i_mode & IFMT;

        if (length != 0 || (type != IFREG && type != IFDIR && type != IFLNK))
            goto updret;
    }

    /*
     * Lengthen the size of the file. We must ensure that the
     * last byte of the file is allocated. Since the smallest
     * value of osize is 0, length will be at least 1.
     */
    if (oip->i_size < length) {
        bn = bmap(oip, IN_LBLKNO(oip, length - 1), B_WRITE, aflags);
        if (u.u_error || bn < 0)
            return;
        oip->i_size = length;
        goto doquotaupd;
    }

    /*
     * Calculate index into inode's block list of
     * last direct and indirect blocks (if any)
     * which we want to keep.  Lastblock is -1 when
     * the file is truncated to 0.
     */
    lastblock = IN_LBLKNO(oip, length + IN_BSIZE(oip) - 1) - 1;
    lastiblock[SINGLE] = lastblock - FS_NDADDR(INODE_FILESYSTEM(oip));
    lastiblock[DOUBLE] = lastiblock[SINGLE] - FS_NINDIR(INODE_FILESYSTEM(oip));
    lastiblock[TRIPLE] = lastiblock[DOUBLE] - FS_NINDIR(INODE_FILESYSTEM(oip)) * FS_NINDIR(INODE_FILESYSTEM(oip));
    /*
     * Update the size of the file. If the file is not being
     * truncated to a block boundry, the contents of the
     * partial block following the end of the file must be
     * zero'ed in case it ever become accessable again because
     * of subsequent file growth.
     */
    offset = IN_BLKOFF(oip, length);
    if (offset) {
        bn = bmap(oip, IN_LBLKNO(oip, length), B_WRITE, aflags);
        if (u.u_error || bn < 0)
            return;
        bp = bread(INODE_DEVICE(oip), FSBTODB(INODE_FILESYSTEM(oip), bn));
        if (bp->b_flags & B_ERROR) {
            u.u_error = EIO;
            brelse(bp);
            return;
        }
        bzero (FSBADDR(INODE_FILESYSTEM(oip), bp, bn) + offset,
            (u_int) (IN_BSIZE(oip) - offset));
        bdwrite(bp);
    }
    /*
     * Update file and block pointers
     * on disk before we start freeing blocks.
     * If we crash before free'ing blocks below,
     * the blocks will be returned to the free list.
     * lastiblock values are also normalized to -1
     * for calls to indirtrunc below.
     */
    ITRUNC_SAVE(oip);
#ifdef TRIM_ON_FREE
    large = oip->i_size - length >= TRIM_RELEASE_MIN;
#endif
    oip->i_size = length;
    for (level = TRIPLE; level >= SINGLE; level--)
        if (lastiblock[level] < 0) {
            IADDR_IB_SET(oip, level, 0);
            lastiblock[level] = -1;
        }
    for (i = FS_NDADDR(INODE_FILESYSTEM(oip)) - 1; i > lastblock; i--)
        IADDR_DB_SET(oip, i, 0);
    /*
     * The shortened inode reaches the device before the first block is
     * freed, so a reset between the two leaves an inode that names only
     * blocks it still owns and fsck returns the unreferenced ones to the
     * free list; the reverse order leaves an on-disk inode claiming blocks
     * the free list may already hold or have handed out again.  ICHG|IUPD
     * make iupdat() write, since it returns at once on clean flags, and a
     * waitfor of 1 submits the write through bwrite() whatever MNT_ASYNC
     * says.  The frees change only the saved addresses, so no second
     * write follows them.
     *
     * When the write fails nothing is freed.  The inode stays shortened
     * and dirty in core, and the blocks stay allocated with no owner in
     * core until fsck reclaims them: a failed truncation can lose space
     * and never puts one block under two owners.
     */
    oip->i_flag |= ICHG|IUPD;
    {
        int error = iupdat(oip, &time, &time, 1);

        if (error) {
            u.u_error = error;
            return;
        }
    }

    /*
     * Indirect blocks first.
     */
    ip = ITRUNC_FREE_INODE(oip);
#ifdef TRIM_ON_FREE
    if (large)
        trim_inode = ip;        /* free() trims (ufs_alloc.c) */
#endif
    for (level = TRIPLE; level >= SINGLE; level--) {
        bn = SAVED_IB(level);
        if (bn != 0) {
            indirtrunc(ip, bn, lastiblock[level], level, aflags);
            if (lastiblock[level] < 0) {
                SAVED_IB_CLEAR(level);
                free(ip, bn);
            }
        }
        if (lastiblock[level] >= 0)
            goto done;
    }

    /*
     * All whole direct blocks.
     */
    for (i = FS_NDADDR(INODE_FILESYSTEM(ip)) - 1; i > lastblock; i--) {
        bn = SAVED_DB(i);
        if (bn == 0)
            continue;
        SAVED_DB_CLEAR(i);
        free(ip, bn);
    }
    if (lastblock < 0)
        goto done;

done:
#ifdef TRIM_ON_FREE
    if (trim_inode == ip)
        trim_inode = NULL;
#endif
#if defined(DIAGNOSTIC) && !defined(V7FS)
/* BEGIN PARANOIA */
    for (level = SINGLE; level <= TRIPLE; level++)
        if (saved_ib[level] != oip->i_ib[level])
            panic("K46");
    for (i = 0; i < NDADDR; i++)
        if (saved_db[i] != oip->i_db[i])
            panic("K47");
/* END PARANOIA */
#endif
    /* The inode was written before the frees and the frees leave it as is. */
    return;

doquotaupd:
updret:
    oip->i_flag |= ICHG|IUPD;
    iupdat(oip, &time, &time, 1);
}

/*
 * Remove any inodes in the inode cache belonging to dev.
 *
 * There should not be any active ones, return error if any are found
 * (nb: this is a user error, not a system err)
 *
 * Also, count the references to dev by block devices - this really
 * has nothing to do with the object of the procedure, but as we have
 * to scan the inode table here anyway, we might as well get the
 * extra benefit.
 *
 * this is called from sumount() when dev is being unmounted
 */
int
iflush(dev_t dev)
{
    register struct inode *ip;
    register int open = 0;

    for (ip = inode; ip < inode+NINODE; ip++) {
        if (INODE_DEVICE(ip) == dev)
            if (ip->i_count)
                return(-1);
            else {
#ifndef LINEAR_INODE_CACHE
                remque(ip);
                ip->i_forw = ip;
                ip->i_back = ip;
#else
                ip->i_number = 0;
#endif
                /*
                 * as i_count == 0, the inode was on the free
                 * list already, just leave it there, it will
                 * fall off the bottom eventually. We could
                 * perhaps move it to the head of the free
                 * list, but as umounts are done so
                 * infrequently, we would gain very little,
                 * while making the code bigger.
                 */
            }
        else if (ip->i_count && (ip->i_mode&IFMT)==IFBLK &&
            ip->i_rdev == dev && (ip->i_bdev_state & IBDEV_REFS) != 0)
            open++;
    }
    return (open);
}

/*
 * Lock an inode. If its already locked, set the WANT bit and sleep.
 */
void
ilock(register struct inode *ip)
{
    ILOCK(ip);
}

/*
 * Unlock an inode.  If WANT bit is on, wakeup.
 */
void
iunlock(register struct inode *ip)
{
    IUNLOCK(ip);
}
