/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/file.h>
#include <sys/systm.h>
#include <sys/inode.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/conf.h>
#ifdef INET
#include <sys/socket.h>
#include <sys/socketvar.h>
#endif
#include <sys/syslog.h>
#include <sys/capacity.h>

/*
 * The ILP32 layout of every port is 16 bytes; a host gate that compiles this
 * file at LP64 widens the pointer and offset and is not that layout.  The
 * reference count must also hold every descriptor of every process.
 */
#if __SIZEOF_POINTER__ == 4
_Static_assert(sizeof(struct file) == 16, "struct file must stay 16 bytes");
#endif
_Static_assert((unsigned long)NPROC * NOFILE <= 0xffffUL,
    "f_count must hold every descriptor of every process");

/*
 * Descriptor management.
 */

/*
 * Allocate a user file descriptor.
 */
static int
ufalloc(register int i)
{
    for (; i < NOFILE; i++)
        if (u.u_ofile[i] == NULL) {
            u.u_rval = i;
            u.u_pofile[i] = 0;
            if (i > u.u_lastfile)
                u.u_lastfile = i;
            return (i);
        }
    u.u_error = EMFILE;
    return (-1);
}

/*
 * System calls on descriptors.
 */
void
getdtablesize(void)
{
    u.u_rval = NOFILE;
}

static void
dupit(register int fd, register struct file *fp, int flags)
{
    u.u_ofile[fd] = fp;
    u.u_pofile[fd] = flags;
    fp->f_count++;
    if (fd > u.u_lastfile)
        u.u_lastfile = fd;
}

void
dup(void)
{
    register struct a {
        int i;
    } *uap = (struct a *) u.u_arg;
    register struct file *fp;
    register int j;

    if (uap->i &~ 077) { uap->i &= 077; dup2(); return; }   /* XXX */

    GETF(fp, uap->i);
    j = ufalloc(0);
    if (j < 0)
        return;
    dupit(j, fp, u.u_pofile[uap->i] &~ UF_EXCLOSE);
}

void
dup2(void)
{
    register struct a {
        int i, j;
    } *uap = (struct a *) u.u_arg;
    register struct file *fp;

    GETF(fp, uap->i);
    if (uap->j < 0 || uap->j >= NOFILE) {
        u.u_error = EBADF;
        return;
    }
    u.u_rval = uap->j;
    if (uap->i == uap->j)
        return;
    if (u.u_ofile[uap->j])
        /*
         * dup2 must succeed even if the close has an error.
         */
        (void) closef(u.u_ofile[uap->j]);
    dupit(uap->j, fp, u.u_pofile[uap->i] &~ UF_EXCLOSE);
}

/*
 * The file control system call.
 */
void
fcntl(void)
{
    register struct file *fp;
    register struct a {
        int fdes;
        int cmd;
        int arg;
    } *uap;
    register int i;
    register char *pop;
    int old_flags;
    int new_flags;

    uap = (struct a *)u.u_arg;
    fp = getf(uap->fdes);
    if (fp == NULL)
        return;
    pop = &u.u_pofile[uap->fdes];
    switch(uap->cmd) {
    case F_DUPFD:
    case F_DUPFD_CLOEXEC:
        i = uap->arg;
        if (i < 0 || i >= NOFILE) {
            u.u_error = EINVAL;
            return;
        }
        if ((i = ufalloc(i)) < 0)
            return;
        dupit(i, fp, (*pop &~ UF_EXCLOSE) |
            (uap->cmd == F_DUPFD_CLOEXEC ? UF_EXCLOSE : 0));
        break;

    case F_GETFD:
        u.u_rval = *pop & 1;
        break;

    case F_SETFD:
        *pop = (*pop &~ 1) | (uap->arg & 1);
        break;

    case F_GETFL:
        u.u_rval = OFLAGS(fp->f_flag);
        break;

    case F_SETFL:
        old_flags = fp->f_flag;
        new_flags = (old_flags & ~FCNTLFLAGS) |
            ((FFLAGS(uap->arg)) & FCNTLFLAGS);
        u.u_error = fset(fp, FNONBLOCK, new_flags & FNONBLOCK);
        if (u.u_error)
            break;
        u.u_error = fset(fp, FASYNC, new_flags & FASYNC);
        if (u.u_error)
            (void)fset(fp, FNONBLOCK, old_flags & FNONBLOCK);
        else
            fp->f_flag = new_flags;
        break;

    case F_GETOWN:
        u.u_error = fgetown (fp, &u.u_rval);
        break;

    case F_SETOWN:
        u.u_error = fsetown (fp, uap->arg);
        break;

    default:
        u.u_error = EINVAL;
    }
}

int
fioctl(struct file *fp, u_int cmd, caddr_t value)
{
    return ((*Fops[fp->f_type]->fo_ioctl)(fp, cmd, value));
}

/*
 * Set/clear file flags: nonblock and async.
 */
int
fset(struct file *fp, int bit, int value)
{
    int error;

    error = fioctl(fp, (u_int)(bit == FNONBLOCK ? FIONBIO : FIOASYNC),
        (caddr_t)&value);
    if (error)
        return (error);
    if (value)
        fp->f_flag |= bit;
    else
        fp->f_flag &= ~bit;
    return (0);
}

/*
 * Get process group id for a file.
 */
int
fgetown(struct file *fp, int *valuep)
{
    int error;
    int value = -1;

#ifdef INET
    if (fp->f_type == DTYPE_SOCKET) {
        *valuep = mfsd(&fp->f_socket->so_pgrp);
        return (0);
    }
#endif
    error = fioctl(fp, (u_int)TIOCGPGRP, (caddr_t)&value);
    if (error)
        return (error);
    if (!PGRP_VALID(value))
        return (EINVAL);
    *valuep = -value;
    return (0);
}

/*
 * Set process group id for a file.
 */
int
fsetown(struct file *fp, int value)
{
#ifdef INET
    if (fp->f_type == DTYPE_SOCKET) {
        mtsd(&fp->f_socket->so_pgrp, value);
        return (0);
    }
#endif
    if (value > 0) {
        struct proc *p = pfind(value);

        if (p == 0)
            return (ESRCH);
        value = p->p_pgrp;
    } else {
        if (value < -SHRT_MAX)
            return (EINVAL);
        value = -value;
    }
    if (!PGRP_VALID(value))
        return (EINVAL);
    return (fioctl(fp, (u_int)TIOCSPGRP, (caddr_t)&value));
}

void
close(void)
{
    register struct a {
        int i;
    } *uap = (struct a *)u.u_arg;
    register struct file *fp;

    GETF(fp, uap->i);
    u.u_ofile[uap->i] = NULL;
    while (u.u_lastfile >= 0 && u.u_ofile[u.u_lastfile] == NULL)
        u.u_lastfile--;
    u.u_error = closef(fp);
    /* WHAT IF u.u_error ? */
}

void
fstat(void)
{
    register struct file *fp;
    register struct a {
        int fdes;
        struct  stat *sb;
    } *uap;
    struct stat ub;

    uap = (struct a *)u.u_arg;
    fp = getf(uap->fdes);
    if (fp == NULL)
        return;
    switch (fp->f_type) {

    case DTYPE_PIPE:
    case DTYPE_INODE:
        u.u_error = ino_stat((struct inode *)fp->f_data, &ub);
        if (fp->f_type == DTYPE_PIPE)
            ub.st_size -= fp->f_offset;
        break;

#ifdef INET
    case DTYPE_SOCKET:
        u.u_error = SOO_STAT(fp->f_socket, &ub);
        break;
#endif
    default:
        u.u_error = EINVAL;
        break;
    }
    if (u.u_error == 0)
        u.u_error = copyout((caddr_t)&ub, (caddr_t)uap->sb,
            sizeof (ub));
}

struct  file *lastf;

/*
 * Allocate a user file descriptor
 * and a file structure.
 * Initialize the descriptor
 * to point at the file structure.
 */
struct file *
falloc(void)
{
    register struct file *fp;
    register int i;

    i = ufalloc(0);
    if (i < 0)
        return (NULL);
    if (lastf == 0)
        lastf = file;
    for (fp = lastf; fp < file+NFILE; fp++)
        if (fp->f_count == 0)
            goto slot;
    for (fp = file; fp < lastf; fp++)
        if (fp->f_count == 0)
            goto slot;
    log(LOG_ERR, "file: table full\n");
    capacity_note(CAPACITY_FILE, 1);
    u.u_error = ENFILE;
    return (NULL);
slot:
    u.u_ofile[i] = fp;
    fp->f_count = 1;
    fp->f_data = 0;
    fp->f_offset = 0;
    lastf = fp + 1;
    capacity_note(CAPACITY_FILE, 0);
    return (fp);
}

/*
 * Convert a user supplied file descriptor into a pointer
 * to a file structure.  Only task is to check range of the descriptor.
 * Critical paths should use the GETF macro unless code size is a
 * consideration.
 */
struct file *
getf(register int f)
{
    register struct file *fp;

    if ((unsigned)f >= NOFILE || (fp = u.u_ofile[f]) == NULL) {
        u.u_error = EBADF;
        return (NULL);
    }
    return (fp);
}

/*
 * Internal form of close.
 * Decrement reference count on file structure.
 */
int
closef(register struct file *fp)
{
    int error;

    if (fp == NULL)
        return(0);
    if (fp->f_count > 1) {
        fp->f_count--;
        return(0);
    }

    if  ((fp->f_flag & (FSHLOCK|FEXLOCK)) && fp->f_type == DTYPE_INODE)
        ino_unlock(fp, FSHLOCK|FEXLOCK);

    error = (*Fops[fp->f_type]->fo_close)(fp);
    fp->f_count = 0;
    return(error);
}

/*
 * Close the close-on-exec descriptors of the current process at exec.
 * The slot and its flags are empty before closef() runs, because the close
 * can sleep and an exit() that interrupts it walks u_ofile: a slot still
 * holding the file would be closed a second time, after its close routine
 * has already released the file's backing object.  A driver close that a
 * signal interrupts is not abandoned: device_driver_call() (ufs_bio.c)
 * holds the checkpoint that sleep() jumps to while the driver runs, so the
 * close returns EINTR to closei() and closef() finishes.
 */
void
fdcloseexec(void)
{
    register struct file *fp;
    register int cc;

    for (cc = 0; cc <= u.u_lastfile; cc++) {
        if ((u.u_pofile[cc] & UF_EXCLOSE) == 0)
            continue;
        fp = u.u_ofile[cc];
        u.u_ofile[cc] = NULL;
        u.u_pofile[cc] = 0;
        (void) closef(fp);
    }
    while (u.u_lastfile >= 0 && u.u_ofile[u.u_lastfile] == NULL)
        u.u_lastfile--;
}

/*
 * Apply an advisory lock on a file descriptor.
 */
void
flock(void)
{
    register struct a {
        int fd;
        int how;
    } *uap = (struct a *)u.u_arg;
    register struct file *fp;
    int error;

    if ((fp = getf(uap->fd)) == NULL)
        return;
    if (fp->f_type != DTYPE_INODE) {
        u.u_error = EOPNOTSUPP;
        return;
    }
    /*
     * An O_IDENTITY descriptor is acquired without read or write
     * permission, so it carries no right to take a lock that other
     * holders of the file honor.
     */
    if (fp->f_flag & FIDENTITY) {
        u.u_error = EBADF;
        return;
    }
    if (uap->how & LOCK_UN) {
        ino_unlock(fp, FSHLOCK | FEXLOCK);
        return;
    }
    if ((uap->how & (LOCK_SH | LOCK_EX)) == 0)
        return;                 /* error? */
    if (uap->how & LOCK_EX)
        uap->how &= ~LOCK_SH;
    /* avoid work... */
    if ((fp->f_flag & FEXLOCK) && (uap->how & LOCK_EX))
        return;
    if ((fp->f_flag & FSHLOCK) && (uap->how & LOCK_SH))
        return;
    error = ino_lock(fp, uap->how);
    u.u_error = error;
}

/*
 * File Descriptor pseudo-device driver (/dev/fd/).
 *
 * Opening minor device N dup()s the file (if any) connected to file
 * descriptor N belonging to the calling process.  Note that this driver
 * consists of only the ``open()'' routine, because all subsequent
 * references to this file will be direct to the other driver.
 */
/* ARGSUSED */
int
fdopen(dev_t dev, int mode __unused, int type __unused)
{
    /*
     * XXX Kludge: set u.u_dupfd to contain the value of the
     * the file descriptor being sought for duplication. The error
     * return ensures that the vnode for this device will be released
     * by vn_open. Open will detect this special error and take the
     * actions in dupfdopen below. Other callers of vn_open will
     * simply report the error.
     */
    u.u_dupfd = minor(dev);
    return(ENODEV);
}

/*
 * Duplicate the specified descriptor to a free descriptor.
 */
int
dupfdopen (register int indx, register int dfd, int mode, int error)
{
    register struct file *wfp;
    struct file *fp;

    /*
     * If the to-be-dup'd fd number is greater than the allowed number
     * of file descriptors, or the fd to be dup'd has already been
     * closed, reject.  Note, check for new == old is necessary as
     * falloc could allocate an already closed to-be-dup'd descriptor
     * as the new descriptor.
     */
    fp = u.u_ofile[indx];
    if  (dfd >= NOFILE || (wfp = u.u_ofile[dfd]) == NULL || fp == wfp)
        return(EBADF);

    /*
     * There are two cases of interest here.
     *
     * For ENODEV simply dup (dfd) to file descriptor
     * (indx) and return.
     *
     * For ENXIO steal away the file structure from (dfd) and
     * store it in (indx).  (dfd) is effectively closed by
     * this operation.
     *
     * NOTE: ENXIO only comes out of the 'portal fs' code of 4.4 - since
     * 2.11BSD does not implement the portal fs the code is ifdef'd out
     * and a short message output.
     *
     * Any other error code is just returned.
     */
    switch  (error) {
    case ENODEV:
        /*
         * Check that the mode the file is being opened for is a
         * subset of the mode of the existing descriptor.
         */
        if (((mode & (FREAD|FWRITE)) | wfp->f_flag) != wfp->f_flag)
            return(EACCES);
        u.u_ofile[indx] = wfp;
        u.u_pofile[indx] = u.u_pofile[dfd];
        wfp->f_count++;
        if  (indx > u.u_lastfile)
            u.u_lastfile = indx;
        return(0);
#ifdef  haveportalfs
    case ENXIO:
        /*
         * Steal away the file pointer from dfd, and stuff it into indx.
         */
        fdp->fd_ofiles[indx] = fdp->fd_ofiles[dfd];
        fdp->fd_ofiles[dfd] = NULL;
        fdp->fd_ofileflags[indx] = fdp->fd_ofileflags[dfd];
        fdp->fd_ofileflags[dfd] = 0;
        /*
         * Complete the clean up of the filedesc structure by
         * recomputing the various hints.
         */
        if (indx > fdp->fd_lastfile)
            fdp->fd_lastfile = indx;
        else
            while (fdp->fd_lastfile > 0 &&
                   fdp->fd_ofiles[fdp->fd_lastfile] == NULL)
                fdp->fd_lastfile--;
            if (dfd < fdp->fd_freefile)
                fdp->fd_freefile = dfd;
        return (0);
#else
        log(LOG_NOTICE, "dupfdopen");
        return(error);
#endif
    default:
        return(error);
    }
    /* NOTREACHED */
}
