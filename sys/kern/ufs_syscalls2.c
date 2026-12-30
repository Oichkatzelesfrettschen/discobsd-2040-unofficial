/*
 * ufs_syscalls was getting too large.  Various UFS related system calls were
 * relocated to this file.
 */
#include <sys/param.h>
#include <sys/file.h>
#include <sys/seek.h>
#include <sys/user.h>
#include <sys/inode.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/disk.h>
#include <sys/fs.h>
#include <sys/namei.h>
#include <sys/mount.h>
#include <sys/kernel.h>
#include <sys/systm.h>
#include <sys/proc.h>

static int
statfs1(struct mount *mp, struct statfs *sbp)
{
    struct  statfs  sfs;
    register struct statfs  *sfsp;
    struct  fs  *fs = &mp->m_filsys;

    sfsp = &sfs;
    bzero((caddr_t)sfsp, sizeof(*sfsp));
    sfsp->f_type = MOUNT_UFS;
    sfsp->f_bsize = FS_BSIZE(fs);
    sfsp->f_iosize = MAXBSIZE;
    sfsp->f_blocks = fs->fs_fsize - fs->fs_isize;
    sfsp->f_bfree = fs->fs_tfree;
    sfsp->f_bavail = fs->fs_tfree;
    sfsp->f_files = (fs->fs_isize - 1 - FS_SUPERB(fs)) * FS_INOPB(fs);
    sfsp->f_ffree = fs->fs_tinode;

#ifdef SINGLE_UFS_ROOT
    bcopy("/", sfsp->f_mntonname, 2);
    bcopy("root", sfsp->f_mntfromname, 5);
#else
    bcopy (mp->m_mnton, sfsp->f_mntonname, MNAMELEN);
    bcopy (mp->m_mntfrom, sfsp->f_mntfromname, MNAMELEN);
#endif
    sfsp->f_flags = mp->m_flags & MNT_VISFLAGMASK;
#ifdef V7FS
    /* The format is the one property of the mount statfs alone reports. */
    sfsp->f_flags |= mp->m_flags & MNT_V7;
#endif
    return copyout ((caddr_t) sfsp, (caddr_t) sbp, sizeof (struct statfs));
}

void
statfs(void)
{
    register struct a {
        char    *path;
        struct  statfs  *buf;
    } *uap = (struct a *)u.u_arg;
    register struct inode   *ip;
    struct  nameidata nd;
    register struct nameidata *ndp = &nd;
    struct  mount   *mp;

    NAMEI_INIT_USER (ndp, LOOKUP, FOLLOW, uap->path);
    ip = namei(ndp);
    if (! ip)
        return;
    mp = (struct mount *)((int)INODE_FILESYSTEM(ip) -
        offsetof(struct mount, m_filsys));
    iput(ip);
    u.u_error = statfs1 (mp, uap->buf);
}

void
fstatfs(void)
{
    register struct a {
        int     fd;
        struct  statfs *buf;
    } *uap = (struct a *)u.u_arg;
    register struct inode *ip;
    struct  mount *mp;

    ip = getinode(uap->fd);
    if (! ip)
        return;
    mp = (struct mount *)((int)INODE_FILESYSTEM(ip) -
        offsetof(struct mount, m_filsys));
    u.u_error = statfs1 (mp, uap->buf);
}

void
getfsstat(void)
{
    register struct a {
        struct  statfs  *buf;
        int     bufsize;
        u_int   flags;
    } *uap = (struct a *)u.u_arg;
    register struct mount *mp;
    struct statfs *sfsp;
    int count, maxcount, error;

    maxcount = uap->bufsize / sizeof (struct statfs);
    sfsp = uap->buf;
    count = 0;
    for (mp = mount; mp < &mount[NMOUNT]; mp++) {
        if (mp->m_inodp == NULL)
            continue;
        if (count < maxcount) {
            error = statfs1 (mp, sfsp);
            if (error) {
                u.u_error = error;
                return;
            }
            sfsp++;
        }
        count++;
    }
    if (sfsp && count > maxcount)
        u.u_rval = maxcount;
    else
        u.u_rval = count;
}

/*
 * This is somewhat inefficient in that the inode table is scanned for each
 * filesystem but it didn't seem worth a page or two of code on something
 * which only happens every 30 seconds.
 */
static int
syncinodes(struct fs *fs)
{
    register struct inode *ip;
    int error, first_error;

    first_error = 0;

    /*
     * Write back each (modified) inode.
     */
    for (ip = inode; ip < inode+NINODE; ip++) {
        /*
         * Attempt to reduce the overhead by short circuiting the scan if the
         * inode is not for the filesystem being processed.
         */
        if (INODE_FILESYSTEM(ip) != fs)
            continue;
        if ((ip->i_flag & ILOCKED) != 0 || ip->i_count == 0 ||
               (ip->i_flag & (IMOD|IACC|IUPD|ICHG)) == 0)
            continue;
        ip->i_flag |= ILOCKED;
        ip->i_count++;
        error = iupdat(ip, &time, &time, 0);
        iput(ip);
        if (error && first_error == 0)
            first_error = error;
    }
    return (first_error);
}

/*
 * Ask the driver of dev to make the writes it has completed survive a reset
 * (DIOCCHECKPOINT in sys/disk.h). A driver that answers the ioctl itself with
 * an error has no checkpoint to take, as noioctl() and the drivers without
 * the command do; the checkpoint's own failure arrives in the argument.
 * ufs_sync() and the rp2040 shutdown path call it.
 */
int
bdev_checkpoint(dev_t dev)
{
    int error = 0;

    if ((*bdevsw[major(dev)].d_ioctl)(dev, DIOCCHECKPOINT,
        (caddr_t)&error, 0) != 0)
        return (0);
    return (error);
}

#ifdef TRIM_ON_FREE
/*
 * Tell the driver of dev that the contents of block blkno are dead (DIOCTRIM
 * in sys/disk.h). free() calls it after the write that removed the block's
 * last reference was submitted. A driver whose bdevsw row lacks D_TRIM is
 * not called and the answer is 0. A trim writes to the device's map, so EIO
 * counts as a write error and free_trim() latches it. EINVAL is a refusal:
 * the block or unit lies outside the driver's map and the flash is unwritten.
 */
int
bdev_trim(dev_t dev, daddr_t blkno)
{
    const struct bdevsw *driver = &bdevsw[major(dev)];

    if ((driver->d_flags & D_TRIM) == 0)
        return (0);
    return ((*driver->d_ioctl)(dev, DIOCTRIM, (caddr_t)&blkno, 0));
}
#endif

/*
 * 'ufs_sync' is the routine which syncs a single filesystem.  This was
 * created to replace 'update' which 'unmount' called.  It seemed silly to
 * sync _every_ filesystem when unmounting just one filesystem.
 *
 * The device checkpoint comes last and runs whether or not this call wrote
 * anything or failed, so it covers every write that reached the driver before
 * it: bwrite() waits for each write here, and the flash driver completes a
 * request before its strategy routine returns. A checkpoint failure latches
 * in m_write_error like a failed buffer write.
 */
int
ufs_sync(register struct mount *mp)
{
    register struct fs *fs;
    struct  buf *bp;
    int error, flush_error, checkpoint_error;

    fs = &mp->m_filsys;
    if (fs->fs_fmod && (mp->m_flags & MNT_RDONLY)) {
        printf("fs = %s\n", fs->fs_fsmnt);
        panic("K56");
    }
    error = syncinodes(fs); /* sync the inodes for this filesystem */
    flush_error = bflush(mp->m_dev); /* flush dirty data blocks */
    if (error == 0)
        error = flush_error;
    if (error)
        goto checkpoint;
    /*
     * And lastly the superblock, if the filesystem was modified.
     * Write back modified superblocks. Consistency check that the superblock
     * of each file system is still in the buffer cache.
     */
    if (fs->fs_fmod) {
#ifdef V7FS
        if (FS_ISV7(fs)) {
            fs->fs_fmod = 0;
            fs->fs_time = time.tv_sec;
            error = v7_sbwrite(mp, 1);
        } else
#endif
        {
        bp = getblk(mp->m_dev, SUPERB);
        fs->fs_fmod = 0;
        fs->fs_time = time.tv_sec;
        bcopy(fs, bp->b_addr, sizeof (struct fs));
        error = bwrite(bp);
        }
        if (error)
            fs->fs_fmod = 1;
    }
    if (error == 0)
        error = mp->m_write_error;
checkpoint:
    checkpoint_error = bdev_checkpoint(mp->m_dev);
    if (checkpoint_error != 0 && mp->m_write_error == 0)
        mp->m_write_error = checkpoint_error;
    if (error == 0)
        error = checkpoint_error;
    return(error);
}

/*
 * mode mask for creation of files
 */
void
umask(void)
{
    register struct a {
        int     mask;
    } *uap = (struct a *)u.u_arg;

    u.u_rval = u.u_cmask;
    u.u_cmask = uap->mask & 07777;
}

/*
 * Seek system call
 */
void
lseek(void)
{
    register struct file *fp;
    register struct a {
        int     fd;
        off_t   off;
        int     sbase;
    } *uap = (struct a *)u.u_arg;

    struct inode *ip;
    off_t base, position = uap->off;

    if ((fp = getf(uap->fd)) == NULL)
        return;
    if (fp->f_type != DTYPE_INODE) {
        u.u_error = ESPIPE;
        return;
    }
    ip = (struct inode *)fp->f_data;
    switch (uap->sbase) {
    case L_SET:
        base = 0;
        break;
    case L_INCR:
        base = fp->f_offset;
        break;
    case L_XTND:
        base = ip->i_size;
        break;
    case SEEK_DATA:
    case SEEK_HOLE:
        if (fp->f_flag & FIDENTITY) {
            u.u_error = EBADF;
            return;
        }
        if ((ip->i_mode & IFMT) != IFREG || position < 0) {
            u.u_error = EINVAL;
            return;
        }
        ilock(ip);
        if (position >= ip->i_size)
            u.u_error = ENXIO;
        while (!u.u_error && position < ip->i_size) {
            daddr_t block = bmap(ip, IN_LBLKNO(ip, position), B_READ, 0);
            off_t step = IN_BSIZE(ip) - IN_BLKOFF(ip, position);

            if (u.u_error)
                break;
            if (block == 0) {
                u.u_error = EIO;
                break;
            }
            if ((block > 0) == (uap->sbase == SEEK_DATA))
                break;
            if (step >= ip->i_size - position) {
                position = ip->i_size;
                if (uap->sbase == SEEK_DATA)
                    u.u_error = ENXIO;
                break;
            }
            position += step;
        }
        iunlock(ip);
        if (u.u_error)
            return;
        base = 0;
        break;
    default:
        u.u_error = EINVAL;
        return;
    }
    if (__builtin_add_overflow(base, position, &position)) {
        u.u_error = EOVERFLOW;
        return;
    }
    if (position < 0 && (ip->i_mode & IFMT) != IFCHR &&
        (ip->i_mode & IFMT) != IFBLK) {
        u.u_error = EINVAL;
        return;
    }
    u.u_rval = fp->f_offset = position;
}

/*
 * Synch an open file. A block device node belongs to the filesystem that
 * holds it, whose ufs_sync() checkpoints that filesystem's device; the
 * device the node represents may be another one, so its own checkpoint
 * follows syncip() draining its buffers.
 */
void
fsync(void)
{
    register struct a {
        int     fd;
    } *uap = (struct a *)u.u_arg;
    register struct inode *ip;
    struct mount *mp;
    int error;

    if ((ip = getinode(uap->fd)) == NULL)
        return;
    mp = (struct mount *)((int)INODE_FILESYSTEM(ip) -
        offsetof(struct mount, m_filsys));
    ilock(ip);
    error = syncip(ip);
    iunlock(ip);
    if (error == 0 && (ip->i_mode & IFMT) == IFBLK)
        error = bdev_checkpoint(ip->i_rdev);
    if (error == 0)
        error = ufs_sync(mp);
    if (error)
        u.u_error = error;
}

static int
prepare_utimes_attributes(const struct timeval *user_times,
    struct vattr *attributes)
{
    struct timeval staged_times[2];
    int error;

    VATTR_NULL(attributes);
    attributes->va_vaflags = 0;
    if (user_times == NULL) {
        staged_times[0].tv_sec = staged_times[1].tv_sec = time.tv_sec;
        attributes->va_vaflags |= VA_UTIMES_NULL;
    } else {
        error = copyin((caddr_t)user_times, (caddr_t)staged_times,
            sizeof(staged_times));
        if (error != 0)
            return error;
    }
    attributes->va_atime = staged_times[0].tv_sec;
    attributes->va_mtime = staged_times[1].tv_sec;
    return 0;
}

void
utimes(void)
{
    register struct a {
        char    *fname;
        struct  timeval *tptr;
    } *uap = (struct a *)u.u_arg;
    register struct inode *ip;
    struct  nameidata nd;
    register struct nameidata *ndp = &nd;
    struct vattr vattr;

    u.u_error = prepare_utimes_attributes(uap->tptr, &vattr);
    if (u.u_error != 0)
        return;
    NAMEI_INIT_USER (ndp, LOOKUP, FOLLOW, uap->fname);
    if ((ip = namei(ndp)) == NULL)
        return;
    u.u_error = ufs_setattr(ip, &vattr);
    iput(ip);
}

void
futimes(void)
{
    register struct a {
        int     fd;
        struct  timeval *tptr;
    } *uap = (struct a *)u.u_arg;
    register struct inode *ip;
    struct vattr vattr;

    u.u_error = prepare_utimes_attributes(uap->tptr, &vattr);
    if (u.u_error != 0)
        return;
    if ((ip = getinode(uap->fd)) == NULL)
        return;
    ilock(ip);
    u.u_error = ufs_setattr(ip, &vattr);
    iunlock(ip);
}
