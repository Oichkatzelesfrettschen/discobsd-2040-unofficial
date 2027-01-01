/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/systm.h>
#include <sys/vm.h>
#include <sys/kernel.h>

/*
 * Resource controls and accounting.
 */
void
getpriority(void)
{
    register struct a {
        int which;
        int who;
    } *uap = (struct a *)u.u_arg;
    register struct proc *p;
    register int low = PRIO_MAX + 1;

    switch (uap->which) {
    case PRIO_PROCESS:
        if (uap->who == 0)
            p = u.u_procp;
        else
            p = pfind(uap->who);
        if (p == 0)
            break;
        low = p->p_nice;
        break;
    case PRIO_PGRP:
        if (uap->who == 0)
            uap->who = u.u_procp->p_pgrp;
        for (p = allproc; p != NULL; p = p->p_nxt) {
            if (p->p_pgrp == uap->who &&
                p->p_nice < low)
                low = p->p_nice;
        }
        break;
    case PRIO_USER:
        if (uap->who == 0)
            uap->who = u.u_uid;
        for (p = allproc; p != NULL; p = p->p_nxt) {
            if (p->p_uid == (uid_t)uap->who &&
                p->p_nice < low)
                low = p->p_nice;
        }
        break;
    default:
        u.u_error = EINVAL;
        return;
    }
    if (low == PRIO_MAX + 1) {
        u.u_error = ESRCH;
        return;
    }
    u.u_rval = low;
}

/*
 * Plain char is unsigned on ARM; a nice below zero has to stay below zero in
 * setpri() and in the comparisons of this file.
 */
_Static_assert((__typeof__(((struct proc *)0)->p_nice))-1 < 0,
    "p_nice holds PRIO_MIN");

static void
donice(register struct proc *p, register int n)
{
    if (u.u_uid && u.u_ruid &&
        u.u_uid != p->p_uid && u.u_ruid != p->p_uid) {
        u.u_error = EPERM;
        return;
    }
    if (n > PRIO_MAX)
        n = PRIO_MAX;
    if (n < PRIO_MIN)
        n = PRIO_MIN;
    if (n < p->p_nice && !suser()) {
        u.u_error = EACCES;
        return;
    }
    p->p_nice = n;
}

void
setpriority(void)
{
    register struct a {
        int which;
        int who;
        int prio;
    } *uap = (struct a *)u.u_arg;
    register struct proc *p;
    register int found = 0;

    switch (uap->which) {
    case PRIO_PROCESS:
        if (uap->who == 0)
            p = u.u_procp;
        else
            p = pfind(uap->who);
        if (p == 0)
            break;
        donice(p, uap->prio);
        found++;
        break;
    case PRIO_PGRP:
        if (uap->who == 0)
            uap->who = u.u_procp->p_pgrp;
        for (p = allproc; p != NULL; p = p->p_nxt)
            if (p->p_pgrp == uap->who) {
                donice(p, uap->prio);
                found++;
            }
        break;
    case PRIO_USER:
        if (uap->who == 0)
            uap->who = u.u_uid;
        for (p = allproc; p != NULL; p = p->p_nxt)
            if (p->p_uid == (uid_t)uap->who) {
                donice(p, uap->prio);
                found++;
            }
        break;
    default:
        u.u_error = EINVAL;
        return;
    }
    if (found == 0)
        u.u_error = ESRCH;
}

void
setrlimit(void)
{
    register struct a {
        u_int   which;
        struct  rlimit *lim;
    } *uap = (struct a *)u.u_arg;
    struct rlimit alim;
    register struct rlimit *alimp;

    if (uap->which >= RLIM_NLIMITS) {
        u.u_error = EINVAL;
        return;
    }
    alimp = &u.u_rlimit[uap->which];
    u.u_error = copyin((caddr_t)uap->lim, (caddr_t)&alim,
        sizeof (struct rlimit));
    if (u.u_error)
        return;
    if (uap->which == RLIMIT_CPU) {
        /*
         * 2.11 stores RLIMIT_CPU as ticks to keep from making
         * hardclock() do long multiplication/division.
         */
        if (alim.rlim_cur >= RLIM_INFINITY / hz)
            alim.rlim_cur = RLIM_INFINITY;
        else
            alim.rlim_cur = alim.rlim_cur * hz;
        if (alim.rlim_max >= RLIM_INFINITY / hz)
            alim.rlim_max = RLIM_INFINITY;
        else
            alim.rlim_max = alim.rlim_max * hz;
    }
    if (alim.rlim_cur > alimp->rlim_max || alim.rlim_max > alimp->rlim_max)
        if (!suser())
            return;
    *alimp = alim;
}

void
getrlimit(void)
{
    register struct a {
        u_int   which;
        struct  rlimit *rlp;
    } *uap = (struct a *)u.u_arg;

    if (uap->which >= RLIM_NLIMITS) {
        u.u_error = EINVAL;
        return;
    }
    if (uap->which == RLIMIT_CPU) {
        struct rlimit alim;

        alim = u.u_rlimit[uap->which];
        if (alim.rlim_cur != RLIM_INFINITY)
            alim.rlim_cur = alim.rlim_cur / hz;
        if (alim.rlim_max != RLIM_INFINITY)
            alim.rlim_max = alim.rlim_max / hz;
        u.u_error = copyout((caddr_t)&alim,
            (caddr_t)uap->rlp,sizeof (struct rlimit));
    }
    else u.u_error = copyout((caddr_t)&u.u_rlimit[uap->which],
        (caddr_t)uap->rlp,sizeof (struct rlimit));
}

void
getrusage(void)
{
    register struct a {
        int who;
        struct  rusage *rusage;
    } *uap = (struct a *)u.u_arg;
    register struct k_rusage *rup;
    struct rusage ru;

    switch (uap->who) {

    case RUSAGE_SELF:
        rup = &u.u_ru;
        break;

    case RUSAGE_CHILDREN:
        rup = &u.u_cru;
        break;

    default:
        u.u_error = EINVAL;
        return;
    }
    rucvt(&ru,rup);
    u.u_error = copyout((caddr_t)&ru, (caddr_t)uap->rusage,
        sizeof (struct rusage));
}

/*
 * Add resource usage data.
 */
void
ruadd(struct k_rusage *ru, struct k_rusage *ru2)
{
    /* Each counter is a distinct C object, not an array element. */
    ru->ru_utime += ru2->ru_utime;
    ru->ru_stime += ru2->ru_stime;
    ru->ru_nswap += ru2->ru_nswap;
    ru->ru_inblock += ru2->ru_inblock;
    ru->ru_oublock += ru2->ru_oublock;
    ru->ru_msgsnd += ru2->ru_msgsnd;
    ru->ru_msgrcv += ru2->ru_msgrcv;
    ru->ru_nsignals += ru2->ru_nsignals;
    ru->ru_nvcsw += ru2->ru_nvcsw;
    ru->ru_nivcsw += ru2->ru_nivcsw;
}

/*
 * Convert an internal kernel rusage structure into a `real' rusage structure.
 */
void
rucvt (register struct rusage *rup, register struct k_rusage *krup)
{
    bzero((caddr_t)rup, sizeof(*rup));
    rup->ru_utime.tv_sec   = krup->ru_utime / hz;
    rup->ru_utime.tv_usec  = (krup->ru_utime % hz) * usechz;
    rup->ru_stime.tv_sec   = krup->ru_stime / hz;
    rup->ru_stime.tv_usec  = (krup->ru_stime % hz) * usechz;
    rup->ru_nswap = krup->ru_nswap;
    rup->ru_inblock = krup->ru_inblock;
    rup->ru_oublock = krup->ru_oublock;
    rup->ru_msgsnd = krup->ru_msgsnd;
    rup->ru_msgrcv = krup->ru_msgrcv;
    rup->ru_nsignals = krup->ru_nsignals;
    rup->ru_nvcsw = krup->ru_nvcsw;
    rup->ru_nivcsw = krup->ru_nivcsw;
}

/*
 * Growth admission against the soft limits, the check 2.11BSD patch 439
 * adds. brk() passes the data, bss and heap bytes above the executable
 * text, the part a separate data segment holds on 2.11BSD; user_entry()
 * and sendsig() (sys/arch/rp2040/rp2040) pass the stack depth below the
 * window top that a kernel entry or a signal frame would record. Each
 * answers 1 while the size stays within the soft limit; a negative limit
 * admits nothing. RLIM_INFINITY, the boot value (init_main.c), exceeds any
 * window, so both admit every size until setrlimit() lowers a limit.
 */
int
rlimit_data_admits(size_t bytes)
{
    return (long)bytes <= u.u_rlimit[RLIMIT_DATA].rlim_cur;
}

int
rlimit_stack_admits(size_t depth)
{
    return (long)depth <= u.u_rlimit[RLIMIT_STACK].rlim_cur;
}
