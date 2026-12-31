/*
 * Copyright (c) 1982, 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *  @(#)wait.h  7.2.1 (2.11BSD GTE) 1995/06/23
 */

/*
 * This file holds definitions relevent to the wait system call.
 * Some of the options here are available only through the ``wait3''
 * entry point; the old entry point with one argument has more fixed
 * semantics, never returning status of unstopped children, hanging until
 * a process terminates if any are outstanding, and never returns
 * detailed information about process resource utilization (<vtimes.h>).
 */

/*
 * Structure of the information in the first word returned by both
 * wait and wait3.  If w_stopval==WSTOPPED, then the second structure
 * describes the information returned, else the first.  See WUNTRACED below.
 */
union wait  {
    int     w_status;           /* used in syscall */
    /*
     * Terminated process status.
     */
    struct {
        unsigned w_Termsig :7;  /* termination signal */
        unsigned w_Coredump :1; /* core dump indicator */
        unsigned w_Retcode :8;  /* exit code if w_termsig==0 */
    } w_T;
    /*
     * Stopped process status.  Returned
     * only for traced children unless requested
     * with the WUNTRACED option bit.
     */
    struct {
        unsigned w_Stopval :8;  /* == W_STOPPED if stopped */
        unsigned w_Stopsig :8;  /* signal that stopped us */
    } w_S;
};
#define w_termsig   w_T.w_Termsig
#define w_coredump  w_T.w_Coredump
#define w_retcode   w_T.w_Retcode
#define w_stopval   w_S.w_Stopval
#define w_stopsig   w_S.w_Stopsig

#define WSTOPPED    0177        /* value of s.stopval if process is stopped */

/*
 * Option bits for the second argument of wait3.  WNOHANG causes the
 * wait to not hang if there are no stopped or terminated processes, rather
 * returning an error indication in this case (pid==0).  WUNTRACED
 * indicates that the caller should receive status about untraced children
 * which stop due to signals.  If children are stopped and a wait without
 * this option is done, it is as though they were still running... nothing
 * about them is returned.
 */
#define WNOHANG     1           /* dont hang in wait */
#define WUNTRACED   2           /* tell about stopped, untraced children */

/*
 * The W* macros take an int or a union wait, lvalue or rvalue, and evaluate
 * it once. __wait_status_i and __wait_status_u reduce either type to its int
 * status word; _Generic selects one by the argument type. __extension__ and
 * __inline__ let -std=c99 -pedantic-errors and -ansi units take the
 * selection and the helpers; __wait_as_union builds the union by assignment,
 * which C90 units also take. Every result is an rvalue: a field of the union
 * a function returns cannot be assigned to.
 */
static __inline__ int __wait_status_i(int __s) { return __s; }
static __inline__ int __wait_status_u(union wait __u) { return __u.w_status; }
#define __WAIT_STATUS(x) __extension__ _Generic((x), \
                        union wait: __wait_status_u, \
                        default: __wait_status_i)(x)
static __inline__ union wait __wait_as_union(int __s)
{
    union wait __u;

    __u.w_status = __s;
    return __u;
}
#define __WAIT_AS_UNION(x) __wait_as_union(__WAIT_STATUS(x))

/* WIFSIGNALED and WIFEXITED read two fields of one argument. */
static __inline__ int __wait_signaled(int __s)
{
    union wait __u = __wait_as_union(__s);

    return __u.w_stopval != WSTOPPED && __u.w_termsig != 0;
}
static __inline__ int __wait_exited(int __s)
{
    union wait __u = __wait_as_union(__s);

    return __u.w_stopval != WSTOPPED && __u.w_termsig == 0;
}

#define WIFSTOPPED(x)   (__WAIT_AS_UNION(x).w_stopval == WSTOPPED)
#define WIFSIGNALED(x)  __wait_signaled(__WAIT_STATUS(x))
#define WIFEXITED(x)    __wait_exited(__WAIT_STATUS(x))
#define WEXITSTATUS(x)  (__WAIT_AS_UNION(x).w_retcode)
#define WTERMSIG(x)     (__WAIT_AS_UNION(x).w_termsig)
#define WCOREDUMP(x)    (__WAIT_AS_UNION(x).w_coredump)
#define WSTOPSIG(x)     (__WAIT_AS_UNION(x).w_stopsig)

#define W_STOPCODE(sig)     ((sig << 8) | WSTOPPED)
#define W_EXITCODE(ret,sig) ((ret << 8) | (sig))

#define WAIT_ANY    (-1)
#define WAIT_MYPGRP 0

#ifndef KERNEL
#include <sys/time.h>
#include <sys/resource.h>

int wait (int *istat);
/*
 * wait3 is wait4 for any child; in a unit built with the 64-bit view of
 * time (sys/_time_t.h) it binds to __wait364, which wait3.c compiled with
 * that view defines over the __wait464 wrapper.
 */
int wait3 (int *istat, int options, struct rusage *rup)
           __TIME64_NAME(wait3);
pid_t waitpid (pid_t pid, int *istat, int options);
pid_t wait4 (pid_t pid, int *istat, int options, struct rusage *rup)
           __TIME64_NAME(wait4);
#endif
