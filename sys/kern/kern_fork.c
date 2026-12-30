/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/map.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/inode.h>
#include <sys/file.h>
#include <sys/vm.h>
#include <sys/kernel.h>
#include <sys/syslog.h>
#include <sys/capacity.h>

int     mpid;           /* generic for unique process id's */

/*
 * Create a new process -- the internal version of system call fork.
 * It returns 1 in the new process, 0 in the parent, -1 on capacity refusal.
 */
int
newproc (volatile int isvfork)  /* read after the setjmp below returns 0 */
{
    /* Keep the selected child address stable across the fork checkpoint. */
    struct proc *volatile child;
    register struct proc *parent;
    register int n;
    static int pidchecked = 0;
    struct file *fp;
    struct swap_image_reservation reservation;

    /* Refusal precedes PID selection, proc-slot removal and shared references. */
    parent = u.u_procp;
    child = freeproc;
    if (child == NULL)
        panic ("K11");
    if (swap_image_reserve (&reservation, child, parent,
        X_OLDSIZE, X_OLDSIZE) != 0)
        return -1;

    /*
     * First, just locate a slot for a process
     * and copy the useful info from this process into it.
     * The panic "cannot happen" because fork has already
     * checked for the existence of a slot.
     */
    mpid++;
retry:
    if (mpid >= 30000) {
        mpid = 100;
        pidchecked = 0;
    }
    if (mpid >= pidchecked) {
        int doingzomb = 0;

        pidchecked = 30000;
        /*
         * Scan the proc table to check whether this pid
         * is in use.  Remember the lowest pid that's greater
         * than mpid, so we can avoid checking for a while.
         */
        child = allproc;
again:
        for (; child != NULL; child = child->p_nxt) {
            if (child->p_pid == mpid || child->p_pgrp == mpid) {
                mpid++;
                if (mpid >= pidchecked)
                    goto retry;
            }
            if (child->p_pid > mpid && pidchecked > child->p_pid)
                pidchecked = child->p_pid;
            if (child->p_pgrp > mpid && pidchecked > child->p_pgrp)
                pidchecked = child->p_pgrp;
        }
        if (!doingzomb) {
            doingzomb = 1;
            child = zombproc;
            goto again;
        }
    }
    child = freeproc;
    if (child == NULL)
        panic("K12");

    freeproc = child->p_nxt;            /* off freeproc */

    /*
     * Make a proc table entry for the new process.
     */
    child->p_stat = SIDL;
    child->p_realtimer.it_value = 0;
    child->p_realtimer.it_interval = 0;
    child->p_realtick = 0;
    child->p_realitick = 0;
    /*
     * The child copies the parent's window, written text included, so it
     * keeps P_TEXTDIRTY with it; swapout below already sizes the child's
     * image by that flag.
     */
    child->p_flag = SLOAD | (parent->p_flag & P_TEXTDIRTY);
    child->p_uid = parent->p_uid;
    child->p_ruid = u.u_ruid;
    child->p_pgrp = parent->p_pgrp;
    child->p_nice = parent->p_nice;
    child->p_pid = mpid;
    child->p_ppid = parent->p_pid;
    child->p_pptr = parent;
    child->p_time = 0;
    child->p_cpu = 0;
    child->p_sigmask = parent->p_sigmask;
    child->p_sigcatch = parent->p_sigcatch;
    child->p_sigignore = parent->p_sigignore;
    /* take along any pending signals like stops? */
#ifdef UCB_METER
    if (isvfork) {
        forkstat.cntvfork++;
        forkstat.sizvfork += (parent->p_dsize + parent->p_ssize) >> 10;
    } else {
        forkstat.cntfork++;
        forkstat.sizfork += (parent->p_dsize + parent->p_ssize) >> 10;
    }
#endif
    child->p_dsize = parent->p_dsize;
    child->p_ssize = parent->p_ssize;
    child->p_daddr = parent->p_daddr;
    child->p_saddr = parent->p_saddr;
    child->p_tsize = parent->p_tsize;
    child->p_tip = parent->p_tip;
    if (child->p_tip)
        child->p_tip->i_count++;

    child->p_wchan = 0;
    child->p_slptime = 0;
    {
    uint8_t *hash = &pidhash [PIDHASH (child->p_pid)];

    child->p_hash = *hash;
    *hash = pid_slot(child);
    }
    /*
     * some shuffling here -- in most UNIX kernels, the allproc assign
     * is done after grabbing the struct off of the freeproc list.  We
     * wait so that if the clock interrupts us and vmtotal walks allproc
     * the text pointer isn't garbage.
     */
    child->p_nxt = allproc;             /* onto allproc */
    child->p_nxt->p_prev = &child->p_nxt;   /*   (allproc is never NULL) */
    child->p_prev = &allproc;
    allproc = child;
    capacity_note(CAPACITY_PROC, 0);

    /*
     * Increase reference counts on shared objects.
     */
    for (n = 0; n <= u.u_lastfile; n++) {
        fp = u.u_ofile[n];
        if (fp == NULL)
            continue;
        fp->f_count++;
    }
    u.u_cdir->i_count++;
    if (u.u_rdir)
        u.u_rdir->i_count++;

    /*
     * When the longjmp is executed for the new process,
     * here's where it will resume.
     */
    if (setjmp (&u.u_ssave)) {
        return(1);
    }

    /*
     * Partially simulate the environment of the new process so that
     * when it is actually created (by copying) it will look right.
     */
    u.u_procp = child;

    /*
     * Swap out the current process to generate the copy.
     * u.u_procp names the child while swap I/O may sleep, so the child must
     * satisfy the current-process sleep contract. Its only continuation still
     * returns through swapout, which commits the owned image before fork can
     * return in the child.
     */
    parent->p_stat = SIDL;
    child->p_addr = parent->p_addr;
    child->p_stat = SRUN;
    swapout (child, X_DONTFREE, X_OLDSIZE, X_OLDSIZE, &reservation);
    parent->p_stat = SRUN;
    u.u_procp = parent;
#ifdef SDSWAP_ENABLED
    if (reservation.state != SWAP_IMAGE_COMMITTED) {
        /*
         * The swap device left during the copy, so no child image exists.
         * Only a removable swap device (SDSWAP_ENABLED) can leave; on a
         * fixed one the copy commits or panics, so the unwind is absent.
         * The references taken above go back through the parent's u area,
         * the slot returns to freeproc and fork fails as a refused
         * reservation does.
         */
        for (n = 0; n <= u.u_lastfile; n++) {
            fp = u.u_ofile[n];
            if (fp != NULL)
                fp->f_count--;
        }
        u.u_cdir->i_count--;
        if (u.u_rdir)
            u.u_rdir->i_count--;
        if (child->p_tip)
            child->p_tip->i_count--;
        child->p_tip = NULL;
        {
        uint8_t *hash = &pidhash [PIDHASH (child->p_pid)];

        while (*hash != pid_slot(child))
            hash = &pid_proc(*hash)->p_hash;
        *hash = child->p_hash;
        }
        if ((*child->p_prev = child->p_nxt) != NULL)
            child->p_nxt->p_prev = child->p_prev;
        child->p_stat = 0;
        child->p_pid = 0;
        child->p_ppid = 0;
        child->p_pptr = 0;
        child->p_pgrp = 0;
        child->p_flag = 0;
        child->p_sigmask = child->p_sigcatch = child->p_sigignore = 0;
        child->p_nxt = freeproc;
        freeproc = child;
        return -1;
    }
#endif
    child->p_flag |= SSWAP;

    if (isvfork) {
        /*
         * Wait for the child to finish with it.
         * RetroBSD: to make this work, significant
         * changes in scheduler are required.
         */
        parent->p_dsize = 0;
        parent->p_ssize = 0;
        child->p_flag |= SVFORK;
        parent->p_flag |= SVFPRNT;
        while (child->p_flag & SVFORK)
            sleep ((caddr_t)child, PSWP+1);
#ifdef SDSWAP_ENABLED
        /*
         * The lent image went with the swap device: the child was retired
         * while swapped out (swap_lost_retire(), vm_swap.c), whose size
         * fields now hold its exit status, or the child is exiting as the
         * vfork parent of such a child and has no stack to give back. A
         * signal would not end this process for certain (a tracer can
         * suppress it and process 1 discards default actions), so it
         * releases the child as the normal return does and exits; process 1
         * panics "init died". On a fixed swap device neither case arises.
         */
        if (child->p_stat == SZOMB || child->p_ssize == 0) {
            child->p_flag |= SVFDONE;
            wakeup ((caddr_t) parent);
            parent->p_flag &= ~SVFPRNT;
            exit (SIGKILL);
        }
#endif
        if ((child->p_flag & SLOAD) == 0)
            panic ("K13");
        u.u_dsize = parent->p_dsize = child->p_dsize;
        parent->p_daddr = child->p_daddr;
        child->p_dsize = 0;
        u.u_ssize = parent->p_ssize = child->p_ssize;
        parent->p_saddr = child->p_saddr;
        child->p_ssize = 0;
        child->p_flag |= SVFDONE;
        wakeup ((caddr_t) parent);
        parent->p_flag &= ~SVFPRNT;
    }
    return(0);
}

static void
fork1 (int isvfork)
{
    register int a;
    int result;
    register struct proc *p1, *p2;

    a = 0;
    if (u.u_uid != 0) {
        for (p1 = allproc; p1; p1 = p1->p_nxt)
            if (p1->p_ruid == u.u_ruid)
                a++;
        for (p1 = zombproc; p1; p1 = p1->p_nxt)
            if (p1->p_ruid == u.u_ruid)
                a++;
    }
    /*
     * Disallow if
     *  No processes at all;
     *  not su and too many procs owned; or
     *  not su and would take last slot.
     */
    p2 = freeproc;
    if (p2==NULL)
        log(LOG_ERR, "proc: table full\n");

    if (p2==NULL || (u.u_uid!=0 && (p2->p_nxt == NULL || a >= CHILD_PROC_LIMIT))) {
        capacity_note(CAPACITY_PROC, 1);
        u.u_error = EAGAIN;
        return;
    }
    result = newproc (isvfork);
    if (result < 0) {
        u.u_error = ENOMEM;
        return;
    }
    if (result == 1) {
        /* Child */
        u.u_rval = 0;
        u.u_start = time.tv_sec;
        bzero(&u.u_ru, sizeof(u.u_ru));
        bzero(&u.u_cru, sizeof(u.u_cru));
        return;
    }
    /* Parent */
    u.u_rval = p2->p_pid;
}

/*
 * fork system call
 */
void
fork(void)
{
    fork1 (0);
}

/*
 * vfork system call. The child gets a copy of the image, as from fork().
 * A child that borrowed the image would give it back in endvfork(), which
 * exec_estab() calls with the inode of the new program locked, and sleep
 * there until the parent runs.
 */
void
vfork(void)
{
    fork1 (0);
}
