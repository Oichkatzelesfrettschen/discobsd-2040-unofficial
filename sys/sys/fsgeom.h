/*
 * File-system format geometry for the inode layer (sys/kern/ufs_*.c).
 *
 * The native format and the Seventh Edition (V7) format run the same
 * block-map, free-chain, inode-scan and truncate algorithms over
 * different constants and record layouts. A kernel built with the V7FS
 * option reads the constants from a per-mount struct fs_geom and calls
 * the record codecs in kern/ufs_v7.c; a kernel built without it has one
 * format, and every accessor below expands to the constant or expression
 * the inode layer used before the accessor existed, so its code is
 * unchanged. sys/arch/rp2040/doc/research/v7-format-descriptor.md
 * derives the parameter set.
 *
 * Included by <sys/mount.h> after struct mount.
 */
#ifndef _SYS_FSGEOM_H_
#define _SYS_FSGEOM_H_

#define FS_FORMAT_NATIVE    0
#define FS_FORMAT_V7        1

/*
 * The independent parameters of a format. Block size and mask, inodes
 * per block (both disk inodes are 64 bytes), indirect fan-out (both
 * store 4-byte entries), the shift from file-system block to buffer
 * block and the first inode block (g_sblock + 1) derive from them.
 */
struct fs_geom {
    u_char  g_bshift;       /* log2 of the block size in bytes */
    u_char  g_ndaddr;       /* direct addresses; NIADDR indirect follow */
    u_char  g_sblock;       /* superblock position, in blocks */
    u_char  g_nicfree;      /* addresses in one free-chain block */
    u_char  g_format;       /* FS_FORMAT_* */
};

#ifdef V7FS

#ifdef SINGLE_UFS_ROOT
#error "V7FS needs a second mount; SINGLE_UFS_ROOT has one"
#endif

extern const struct fs_geom fs_geom_table[];

static inline struct mount *
fs_mount(const struct fs *fs)
{
    return ((struct mount *)((char *)fs - offsetof(struct mount, m_filsys)));
}

#define fs_geom(fs)             (fs_mount(fs)->m_geom)
#define FS_ISV7(fs)             (fs_geom(fs)->g_format == FS_FORMAT_V7)
#define FS_BSHIFT(fs)           (fs_geom(fs)->g_bshift)
#define FS_BSIZE(fs)            (1 << FS_BSHIFT(fs))
#define FS_DBSHIFT(fs)          (DEV_BSHIFT - FS_BSHIFT(fs))
#define FS_INOPB(fs)            (1 << (FS_BSHIFT(fs) - 6))
#define FS_NSHIFT(fs)           (FS_BSHIFT(fs) - 2)
#define FS_NINDIR(fs)           (1U << FS_NSHIFT(fs))
#define FS_NMASK(fs)            ((long)FS_NINDIR(fs) - 1)
#define FS_NDADDR(fs)           (fs_geom(fs)->g_ndaddr)
#define FS_NADDR(fs)            (FS_NDADDR(fs) + NIADDR)
#define FS_NICFREE(fs)          (fs_geom(fs)->g_nicfree)
#define FS_SUPERB(fs)           ((daddr_t)fs_geom(fs)->g_sblock)
#define FS_ITOD(fs, x)          ((daddr_t)(FS_SUPERB(fs) + 1 + \
                                    ((u_int)(x) - 1) / FS_INOPB(fs)))
#define FS_ITOO(fs, x)          ((int)(((u_int)(x) - 1) & (FS_INOPB(fs) - 1)))

/*
 * A file-system block is the whole of a buffer or one aligned part of
 * it: block b lives in buffer block FSBTODB(b) at FSBADDR(). Parts of
 * one buffer share its identity, so a writer of one part reads the
 * buffer first; FSGETBLK() is getblk() only where a block fills its
 * buffer.
 */
#define FSBTODB(fs, b)          ((daddr_t)(b) >> FS_DBSHIFT(fs))
#define FSBADDR(fs, bp, b)      ((bp)->b_addr + \
        (((int)(b) & ((1 << FS_DBSHIFT(fs)) - 1)) << FS_BSHIFT(fs)))
#define FSGETBLK(fs, dev, b)    (FS_DBSHIFT(fs) ? \
        bread((dev), FSBTODB((fs), (b))) : getblk((dev), (b)))
/*
 * Bytes of one part that a short transfer left out of its buffer. The
 * last buffer of a device with an odd sector count holds a first part and
 * no second, and the driver reports the absent bytes in b_resid.
 */
static inline u_int
fs_part_resid(u_int resid, int bshift, daddr_t b)
{
    u_int size = 1U << bshift;
    u_int after = DEV_BSIZE - size -
        (((u_int)b & ((1U << (DEV_BSHIFT - bshift)) - 1)) << bshift);

    if (resid <= after)
        return (0);
    resid -= after;
    return (resid < size ? resid : size);
}
#define FSRESID(fs, bp, b)      \
        fs_part_resid((bp)->b_resid, FS_BSHIFT(fs), (b))
/*
 * A V7 volume is foreign media: an inode number outside the inode table
 * is refused where it is read.
 */
#define FS_BADINO(fs, ino)      (FS_ISV7(fs) && v7_badino((fs), (ino)))
/* A value the format's 16-bit owner, group and device fields cannot hold. */
#define FS_WIDE16(fs, v)        (FS_ISV7(fs) && (u_long)(v) > 0xffff)
/* The V7 link count is a signed 16-bit field. */
#define FS_LINK_MAX(fs)         (FS_ISV7(fs) ? V7_LINK_MAX : NATIVE_LINK_MAX)
/*
 * Count one block or inode out of a superblock total. A V7 volume's
 * totals are whatever its writer left, so one that reads 0 stays 0.
 */
#define FS_TALLY_DOWN(fs, field) do { \
        if (!FS_ISV7(fs) || (fs)->field != 0) \
            (fs)->field--; \
    } while (0)
/* The block balloc() returned in bp, valid until the caller next sleeps. */
#define FS_ALLOCBN(fs, bp)      (fs_mount(fs)->m_lastalloc)
#define FS_REMAP(bap, bp)       ((void)0)
/* Release a buffer the caller may already have let go of. */
#define FS_BRELSE_HELD(bp)      do { if (bp) brelse(bp); } while (0)

/*
 * Byte offsets inside one file. A regular file or symbolic link on a
 * V7 volume has the volume's block size. A V7 directory is presented to
 * the kernel as a native-format directory of DIRBLKSIZ blocks (see
 * v7_dirread()), and a device node addresses whole buffers, so both
 * keep the native size.
 */
#define IN_BSHIFT(ip)           ((FS_ISV7(INODE_FILESYSTEM(ip)) && \
        (((ip)->i_mode & IFMT) == IFREG || \
        ((ip)->i_mode & IFMT) == IFLNK)) ? \
        FS_BSHIFT(INODE_FILESYSTEM(ip)) : DEV_BSHIFT)
#define IN_BSIZE(ip)            (1 << IN_BSHIFT(ip))
#define IN_BLKOFF(ip, loc)      ((loc) & (IN_BSIZE(ip) - 1))
#define IN_LBLKNO(ip, loc)      ((unsigned)(loc) >> IN_BSHIFT(ip))
/* rwip()'s view of one such block inside its buffer. */
#define IN_BTODB(ip, b)         ((daddr_t)(b) >> (DEV_BSHIFT - IN_BSHIFT(ip)))
#define IN_BADDR(ip, bp, b)     ((bp)->b_addr + (((int)(b) & \
        ((1 << (DEV_BSHIFT - IN_BSHIFT(ip))) - 1)) << IN_BSHIFT(ip)))
#define IN_GETBLK(ip, dev, b)   (IN_BSHIFT(ip) != DEV_BSHIFT ? \
        bread((dev), IN_BTODB((ip), (b))) : getblk((dev), (b)))
#define IN_SETBASE(base, addr)  ((base) = (addr))
#define IN_BASE(base, bp)       (base)
/*
 * Bytes of block b that the transfer into bp delivered. A hole (b < 0)
 * is a zeroed buffer no transfer filled, so all of it is there.
 */
#define IN_AVAIL(ip, bp, b)     ((long)(b) < 0 ? (u_int)IN_BSIZE(ip) : \
        IN_BSIZE(ip) - fs_part_resid((bp)->b_resid, IN_BSHIFT(ip), (b)))
/* The first block of a symbolic link, read into bp as block bn. */
#define NAMEI_LINKADDR(ip, bp, bn) \
        FSBADDR(INODE_FILESYSTEM(ip), (bp), (bn))
/* Write a directory block blkatoff() returned for byte offset off. */
#define DIRBWRITE(ip, bp, off)  (FS_ISV7(INODE_FILESYSTEM(ip)) ? \
        v7_dirwrite((ip), lblkno(off), (bp)) : bwrite(bp))

/* Block address i of an inode. */
#define IADDR(ip, i)            (FS_ISV7(INODE_FILESYSTEM(ip)) ? \
        v7_addr_get((ip), (i)) : (ip)->i_addr[i])
#define IADDR_SET(ip, i, v)     do { \
        if (FS_ISV7(INODE_FILESYSTEM(ip))) \
            (void) v7_addr_set((ip), (i), (v)); \
        else \
            (ip)->i_addr[i] = (v); \
    } while (0)
/* The same store as an expression: nonzero when the address was not kept. */
#define IADDR_STORE(ip, i, v)   (FS_ISV7(INODE_FILESYSTEM(ip)) ? \
        v7_addr_set((ip), (i), (v)) : ((ip)->i_addr[i] = (v), 0))

/* The same addresses by kind: direct i, and indirect of level l. */
#define IADDR_DB(ip, i)         IADDR((ip), (i))
#define IADDR_DB_SET(ip, i, v)  IADDR_SET((ip), (i), (v))
#define IADDR_IB(ip, l)         \
        IADDR((ip), FS_NDADDR(INODE_FILESYSTEM(ip)) + (l))
#define IADDR_IB_SET(ip, l, v)  \
        IADDR_SET((ip), FS_NDADDR(INODE_FILESYSTEM(ip)) + (l), (v))

/* Space a live directory entry occupies; the rest of its record is free. */
#define DIRFOOT(ip, ep)         (FS_ISV7(INODE_FILESYSTEM(ip)) ? \
        (int)(ep)->d_reclen : (int)DIRSIZ(ep))

struct inode;
struct buf;
struct uio;

daddr_t v7_addr_get (struct inode *ip, int i);
int     v7_addr_set (struct inode *ip, int i, daddr_t bn);
int     v7_extent (struct mount *mp);
int     v7_badino (const struct fs *fs, ino_t ino);
int     v7_iread (struct inode *ip, const u_char *raw);
int     v7_iwrite (struct inode *ip, u_char *raw);
int     v7_sbload (struct fs *fs, const u_char *raw);
int     v7_sbwrite (struct mount *mp, int waitfor);
void    v7_fblk_load (struct fs *fs, const u_char *raw);
void    v7_fblk_store (const struct fs *fs, u_char *raw);
struct buf *v7_dirread (struct inode *ip, daddr_t lbn);
int     v7_dirwrite (struct inode *ip, daddr_t lbn, struct buf *vbp);
int     v7_dirrw (struct inode *ip, struct uio *uio);

#else /* !V7FS */

#define FS_ISV7(fs)             0
#define FS_BSIZE(fs)            DEV_BSIZE
#define FS_INOPB(fs)            INOPB
#define FS_NSHIFT(fs)           NSHIFT
#define FS_NINDIR(fs)           NINDIR
#define FS_NMASK(fs)            NMASK
#define FS_NDADDR(fs)           NDADDR
#define FS_NADDR(fs)            NADDR
#define FS_NICFREE(fs)          NICFREE
#define FS_SUPERB(fs)           SUPERB
#define FS_ITOD(fs, x)          itod(x)
#define FS_ITOO(fs, x)          itoo(x)
#define FSBTODB(fs, b)          (b)
#define FSBADDR(fs, bp, b)      ((bp)->b_addr)
#define FSGETBLK(fs, dev, b)    getblk((dev), (b))
#define FSRESID(fs, bp, b)      ((bp)->b_resid)
#define FS_BADINO(fs, ino)      0
#define FS_WIDE16(fs, v)        0
#define FS_LINK_MAX(fs)         NATIVE_LINK_MAX
#define FS_TALLY_DOWN(fs, field) (fs)->field--
#define FS_ALLOCBN(fs, bp)      dbtofsb((bp)->b_blkno)
#define FS_REMAP(bap, bp)       ((bap) = (daddr_t *)(bp)->b_addr)
#define FS_BRELSE_HELD(bp)      brelse(bp)
#define IN_BSIZE(ip)            DEV_BSIZE
#define IN_BLKOFF(ip, loc)      blkoff(loc)
#define IN_LBLKNO(ip, loc)      lblkno(loc)
#define IN_BTODB(ip, b)         (b)
#define IN_BADDR(ip, bp, b)     ((bp)->b_addr)
#define IN_GETBLK(ip, dev, b)   getblk((dev), (b))
#define IN_SETBASE(base, addr)  ((void)0)
#define IN_BASE(base, bp)       ((bp)->b_addr)
#define IN_AVAIL(ip, bp, b)     (DEV_BSIZE - (bp)->b_resid)
#define DIRBWRITE(ip, bp, off)  bwrite(bp)
#define NAMEI_LINKADDR(ip, bp, bn) ((bp)->b_addr)
#define IADDR(ip, i)            ((ip)->i_addr[i])
#define IADDR_SET(ip, i, v)     ((ip)->i_addr[i] = (v))
#define IADDR_STORE(ip, i, v)   ((ip)->i_addr[i] = (v), 0)
#define IADDR_DB(ip, i)         ((ip)->i_db[i])
#define IADDR_DB_SET(ip, i, v)  ((ip)->i_db[i] = (v))
#define IADDR_IB(ip, l)         ((ip)->i_ib[l])
#define IADDR_IB_SET(ip, l, v)  ((ip)->i_ib[l] = (v))
#define DIRFOOT(ip, ep)         DIRSIZ(ep)

#endif /* V7FS */

/*
 * Nonzero when block pointer bn lies outside the data area [fs_isize,
 * fs_fsize) of either format, the range badblock() applies: the
 * superblock, the i-list and addresses past the volume. Zero is outside
 * it, so a caller tests for a hole first. The refusing paths are:
 *  - bmap(): a direct pointer, an indirect root and the entry it takes
 *    from an indirect block fail with EIO;
 *  - indirtrunc(): the indirect block it is about to read fails with EIO;
 *  - free(), through badblock(): every block a truncation releases.
 * The read-ahead pointer bmap() leaves in rablock is not tested: rwip()
 * passes it to breada(), so a corrupt one can start a read outside the
 * data area. The bmap() of that logical block then refuses it.
 */
#define FS_BADADDR(fs, bn)      ((u_long)(bn) < (fs)->fs_isize || \
        (u_long)(bn) >= (fs)->fs_fsize)

#define FS_LINKS_FULL(ip) ((ip)->i_nlink >= FS_LINK_MAX(INODE_FILESYSTEM(ip)))

#endif /* _SYS_FSGEOM_H_ */
