#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/inode.h>
#include <sys/namei.h>
#include <sys/fs.h>
#include <sys/mount.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/kernel.h>
#include <sys/proc.h>

void
readlink(void)
{
    register struct inode *ip;
    register struct a {
        char    *name;
        char    *buf;
        int     count;
    } *uap = (struct a *)u.u_arg;
    struct  nameidata nd;
    register struct nameidata *ndp = &nd;
    int resid;

    NAMEI_INIT_USER (ndp, LOOKUP, NOFOLLOW, uap->name);
    ip = namei(ndp);
    if (ip == NULL)
        return;
    if ((ip->i_mode&IFMT) != IFLNK) {
        u.u_error = EINVAL;
        u.u_rval = uap->count;
        goto out;
    }
    if (uap->count < 0) {
        u.u_error = EINVAL;
        goto out;
    }
    if (uap->count != 0 &&
        baduaddr_span((caddr_t)uap->buf, (u_int)uap->count)) {
        u.u_error = EFAULT;
        goto out;
    }
    u.u_error = rdwri (UIO_READ, ip, uap->buf, uap->count, (off_t) 0,
                IO_UNIT, &resid);
    u.u_rval = uap->count - resid;
out:
    iput(ip);
}
