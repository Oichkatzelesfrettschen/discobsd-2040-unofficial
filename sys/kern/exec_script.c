#include <sys/param.h>
#include <sys/inode.h>
#include <sys/dir.h>
#include <sys/namei.h>
#include <sys/exec.h>
#include <sys/user.h>
#include <sys/systm.h>
#include <machine/debug.h>

int
exec_script_check(struct exec_params *epp)
{
    char *cp;
    struct nameidata nd;
    struct nameidata *ndp;
    int error;
    struct inode *ip = 0;

    DEBUG("\texec_script_check(): start\n");

    /*
     * We come here with the first line of the executable
     * script file.
     * Check is to see if it starts with the magic marker:  #!
     */
    if (epp->hdr.sh[0] != '#' || epp->hdr.sh[1] != '!' ||
        (epp->flags & EXEC_INTERPRETED) != 0)
        return ENOEXEC;
    epp->flags |= EXEC_INTERPRETED;

    /*
     * The first line of the text file
     * should be one line on the format:
     * #! <interpreter-name> <interpreter-argument>\n
     */
    cp = &epp->hdr.sh[2];
    while (cp < &epp->hdr.sh[MIN(epp->hdr_len, SHSIZE)]) {
        if (*cp == '\t')
            *cp = ' ';
        else if (*cp == '\n') {
            *cp = '\0';
            break;
        }
        cp++;
    }
    if (cp == &epp->hdr.sh[MIN(epp->hdr_len, SHSIZE)])
        return ENOEXEC;

    /*
     * Pick up script interpreter file name
     */
    cp = &epp->hdr.sh[2];
    while (*cp == ' ')
        cp++;
    if (!*cp)
        return ENOEXEC;
    bzero(&nd, sizeof nd);
    ndp = &nd;
    NAMEI_INIT_KERNEL (ndp, LOOKUP, FOLLOW, cp);
    while (*cp && *cp != ' ')
        cp++;
    if (*cp != '\0') {
        *cp++ = 0;
        while (*cp && *cp == ' ')
            cp++;
        if (*cp) {
            if ((error = copystr(cp, epp->sh.interparg, sizeof epp->sh.interparg, NULL)))
                goto done;
        }
    }

    /*
     * The interpreter lookup runs with the script unlocked. A script that
     * names itself, by its own path or through a link, would otherwise
     * sleep in igrab() or iget() on the lock this process holds, and that
     * sleep catches no signal. execve() keeps its reference to the script and
     * nothing reads the script again, so exec_finish() drops that reference
     * without unlocking (EXEC_SCRIPT_UNLOCKED): another process may hold
     * the lock by then.
     */
    iunlock(epp->ip);
    epp->flags |= EXEC_SCRIPT_UNLOCKED;

    /*
     * the interpreter is the new file to exec
     */
    ip = namei (ndp);
    if (ip == NULL)
        return u.u_error;
    /*
     * The interpreter is the image: its mount and its set-ID bits decide,
     * and the bits of the script grant nothing (exec_image_access()).
     */
    if ((error = exec_image_access(epp, ip)) != 0)
        goto done;
    if ((error = copystr(ndp->ni_dent.d_name, epp->sh.interpname, sizeof epp->sh.interpname, NULL)))
        goto done;

    /*
     * Everything set up, do the recursive exec()
     */
    DEBUG("\texec_script_check(): do recursive exec\n");
    epp->ip = ip;
    error = exec_check(epp);
done:
    if (ip)
        iput(ip);

    DEBUG("\texec_script_check(): end\n");

    return error;
}
