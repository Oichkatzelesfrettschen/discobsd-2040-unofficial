/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/map.h>
#include <sys/inode.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/buf.h>
#include <sys/namei.h>
#include <sys/fs.h>
#include <sys/mount.h>
#include <sys/file.h>
#include <sys/signalvar.h>
#include <sys/exec.h>
#include <machine/debug.h>

/*
 * exec system call, with and without environments.
 */
struct execa {
    char    *fname;
    char    **argp;
    char    **envp;
};

/*
 * An incomplete committed image cannot return through signal delivery: a
 * tracer can suppress a pending signal and PID 1 discards default actions.
 * Release every exec-owned resource, then enter the kernel exit path directly.
 */
static void
exec_finish(struct exec_params *epp, struct inode *ip)
{
    int terminate, close_pending;

    terminate = (epp->flags & EXEC_COMMITTED_FAILURE) != 0;
    close_pending = (epp->flags & EXEC_CLOSE_PENDING) != 0;
    exec_alloc_freeall(epp);
    if (ip != NULL) {
        int error = u.u_error;

        /*
         * exec_script_check() released a script's lock ahead of the
         * interpreter lookup, so another process may hold that lock, or
         * may have unlinked the script. Dropping the last reference of an
         * unlinked file truncates it, and an error of that truncation is
         * not the exec's result.
         */
        if (epp->flags & EXEC_SCRIPT_UNLOCKED)
            irele(ip);
        else
            iput(ip);
        u.u_error = error;
    }
    if (terminate)
        exit(SIGKILL);
    /*
     * The new image is in place and every inode of the exec is released,
     * the interpreter's by exec_script_check() and the named file's above,
     * so the closes that exec_clear() left pending may sleep.
     */
    if (close_pending) {
        int error = u.u_error;

        /* The exec has succeeded; an interrupted close does not fail it. */
        fdcloseexec();
        u.u_error = error;
    }
}

/*
 * This is the internal form of the exec() function.
 *
 * It is called with the inode of the executable
 * and the exec_params structure, which is used to
 * keep information during the exec.
 *
 * It returns the error code, and with the ip still locked.
 */
int exec_check(struct exec_params *epp)
{
    int error, i, r;

    DEBUG("\texec_check(): start\n");
    if (access (epp->ip, IEXEC))
        return ENOEXEC;
    if ((u.u_procp->p_flag & P_TRACED) && access (epp->ip, IREAD))
        return ENOEXEC;
    if ((epp->ip->i_mode & IFMT) != IFREG ||
        (epp->ip->i_mode & (IEXEC | (IEXEC>>3) | (IEXEC>>6))) == 0)
        return EACCES;

    /*
     * Read in first few bytes of file for segment sizes, magic number:
     *  407 = plain executable
     * Also an ASCII line beginning with #! is
     * the file name of a ``interpreter'' and arguments may be prepended
     * to the argument list if given here.
     *
     * INTERPRETER NAMES ARE LIMITED IN LENGTH.
     *
     * ONLY ONE ARGUMENT MAY BE PASSED TO THE INTERPRETER FROM
     * THE ASCII LINE.
     */

    /*
     * Read the first 'SHSIZE' bytes from the file to execute
     */
    DEBUG("\texec_check(): read header %d bytes\n", sizeof(epp->hdr));
    epp->hdr.sh[0] = '\0';      /* for zero length files */
    error = rdwri(UIO_READ, epp->ip, (caddr_t) &epp->hdr, sizeof(epp->hdr),
               (off_t)0, IO_UNIT, &r);
    if (error)
        return error;
    epp->hdr_len = sizeof(epp->hdr) - r;

    /*
     * Given the first part of the image
     * loop through the exec file handlers to find
     * someone who can handle this file format.
     */
    /*
     * ENOEXEC from a checker means the image is not its format and the
     * next one gets a look; any other error is that format's verdict on
     * an image it did recognize, and it stands.
     */
    error = ENOEXEC;
    DEBUG("\texec_check(): trying %d exec formats\n", nexecs);
    for (i = 0; i < nexecs && error == ENOEXEC; i++) {
        DEBUG("\texec_check(): trying format %d: %s\n", i, execsw[i].es_name);
        if (execsw[i].es_check == NULL)
            continue;
        error = (*execsw[i].es_check)(epp);
    }

    DEBUG("\texec_check(): end\n");

    return error;
}

void
execv(void)
{
    struct execa *arg = (struct execa *)u.u_arg;

    arg->envp = NULL;
    execve();
}

/*
 * Choose the credentials of the image on ip, and refuse a mount that forbids
 * execution with EACCES. The image runs as the caller unless ip carries
 * set-user-ID or set-group-ID bits on a mount that honors them. execve()
 * calls this for the named file and exec_script_check() calls it again for
 * the interpreter. A "#!" file therefore runs with the credentials its
 * interpreter would get alone, and its own set-ID bits grant nothing: the
 * interpreter opens the script by path, and that path can name another file
 * by the time it does.
 */
int
exec_image_access(struct exec_params *epp, struct inode *ip)
{
    epp->uid = u.u_uid;
    epp->gid = u.u_groups[0];
    if (INODE_FILESYSTEM(ip)->fs_flags & MNT_NOEXEC)
        return EACCES;
    if ((INODE_FILESYSTEM(ip)->fs_flags & MNT_NOSUID) == 0) {
        if (ip->i_mode & ISUID)
            epp->uid = ip->i_uid;
        if (ip->i_mode & ISGID)
            epp->gid = ip->i_gid;
    }
    return 0;
}

/*
 * Look up the file execve() was given. The function is kept out of line so
 * that its struct nameidata leaves the stack when the lookup returns: the
 * image checks, an interpreter's own lookup and the argument copy then run
 * under execve()'s frame alone. The lookup itself runs one call deeper.
 */
static __attribute__((noinline)) struct inode *
exec_lookup(struct execa *uap)
{
    struct nameidata nd;
    register struct nameidata *ndp = &nd;

    NAMEI_INIT_USER (ndp, LOOKUP, FOLLOW, uap->fname);
    return namei (ndp);
}

void
execve(void)
{
    struct execa *uap = (struct execa *)u.u_arg;
    int error;
    struct inode *ip;
    struct exec_params eparam;

    DEBUG("\n\texecve(): resolve path and argument vectors\n");
    ip = exec_lookup(uap);
    if (ip == NULL) {
        DEBUG("\texecve(): path lookup failed\n");
        return;
    }
    /*
     * The exec_param structure is used to
     * keep information about the executable during exec's processing
     */
    bzero(&eparam, sizeof eparam);
    eparam.userfname = uap->fname;
    eparam.userargp = uap->argp;
    eparam.userenvp = uap->envp;
    if ((error = exec_image_access(&eparam, ip)) != 0) {
        u.u_error = error;
        DEBUG("\texecve(): EACCES\n");
        goto done;
    }

    eparam.ip = ip;
    if ((error = exec_check(&eparam)))
        u.u_error = error;
done:
    exec_finish(&eparam, ip);

    DEBUG("\texecve(): end\n\n");
}
