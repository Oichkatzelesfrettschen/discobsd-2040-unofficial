/*
 * Production interval timers: ITIMER_REAL counted in clock ticks against the
 * monotonic clock, and ITIMER_VIRTUAL and ITIMER_PROF stored in ticks.
 *
 * The gate links sys/kern/kern_clock.c, kern_time.c and kern_fork.c, calls
 * hardclock() once per tick over a small allproc, and records every
 * psignal() with the tick it arrived on. The tick count of a signal is
 * monotonic tick count after the hardclock() call that delivered it, and a
 * setitimer() call lands inside the tick that count names, at an unknown
 * fraction of it. A wait of N ticks is therefore long enough only when the
 * signal arrives at least N + 1 ticks after the call.
 */
#include "hostkern.h"
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/kernel.h>
#include <sys/systm.h>
#include <sys/inode.h>
#include <sys/vm.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/signalvar.h>

struct user u;
int hz = 1000, usechz = 1000;
struct timezone tz;
struct proc proc[NPROC];
struct proc *allproc, *freeproc, *zombproc, *qs;
uint8_t pidhash[PIDHSZ];
struct forkstat forkstat;
struct inode root_inode;

#define NSIG_LOG 1024
static struct {
    struct proc *proc;
    int signal;
    long tick;
} sigs[NSIG_LOG];
static unsigned nsigs;

static long
ticknow(void)
{
    return itimer_clock.seconds * hz + itimer_clock.ticks;
}

int suser(void) { return 1; }
int copyin(const caddr_t src, caddr_t dst, u_int n)
{ bcopy(src, dst, n); return 0; }
int copyout(const caddr_t src, caddr_t dst, u_int n)
{ bcopy(src, dst, n); return 0; }
void psignal(struct proc *p, int signal)
{
    if (nsigs < NSIG_LOG) {
        sigs[nsigs].proc = p;
        sigs[nsigs].signal = signal;
        sigs[nsigs].tick = ticknow();
    }
    nsigs++;
}
int setpri(struct proc *p) { (void)p; return 0; }
void addupc(caddr_t pc, struct uprof *prof, int ticks)
{ (void)pc; (void)prof; (void)ticks; }
int
swap_image_reserve(struct swap_image_reservation *reservation,
    struct proc *owner, struct proc *source, u_int odata, u_int ostack)
{
    (void)reservation;
    (void)owner;
    (void)source;
    (void)odata;
    (void)ostack;
    return 0;
}
void
swapout(struct proc *p, int freecore, u_int odata, u_int ostack,
    struct swap_image_reservation *reservation)
{
    (void)p;
    (void)freecore;
    (void)odata;
    (void)ostack;
    (void)reservation;
}
/* newproc() neither wakes nor sleeps in the parent path this gate follows. */
void wakeup(caddr_t chan) { (void)chan; HK_CHECK(0); }
void sleep(caddr_t chan, int priority) { (void)chan; (void)priority; HK_CHECK(0); }
int hk_fork_setjmp(label_t *env) { (void)env; return 0; }
/*
 * newproc() reports a full process table through log(). The linker drops
 * that path from the native build; the sanitized 32-bit build keeps it.
 */
void log(int level, char *fmt, ...) { (void)level; (void)fmt; HK_CHECK(0); }

void gate_settimeofday(void);

/*
 * What sys/kern/sys_generic.c names beyond the clock: the file operations of
 * its select scan (none are reached with nd == 0), the wait channel calls,
 * and the port's copy and range helpers. tsleep() models a kernel in which
 * only the sleeping process runs: it advances the wall clock by the ticks
 * it was asked to wait, as hardclock() would, and reports the timeout.
 */
static int stub_rw(struct file *f, struct uio *uio)
{ (void)f; (void)uio; HK_CHECK(0); return EIO; }
static int stub_ioctl(struct file *f, u_int com, char *data)
{ (void)f; (void)com; (void)data; HK_CHECK(0); return ENOTTY; }
static int stub_select(struct file *f, int flag)
{ (void)f; (void)flag; HK_CHECK(0); return 0; }
static int stub_close(struct file *f)
{ (void)f; HK_CHECK(0); return 0; }
const struct fileops inodeops = { stub_rw, stub_ioctl, stub_select, stub_close };
const struct fileops pipeops = { stub_rw, stub_ioctl, stub_select, stub_close };
struct file *getf(int f) { (void)f; HK_CHECK(0); return NULL; }
int fset(struct file *f, int bit, int value)
{ (void)f; (void)bit; (void)value; HK_CHECK(0); return 0; }
int fgetown(struct file *f, int *valuep)
{ (void)f; (void)valuep; HK_CHECK(0); return 0; }
int fsetown(struct file *f, int value)
{ (void)f; (void)value; HK_CHECK(0); return 0; }
void unsleep(struct proc *p) { (void)p; }
void setrun(struct proc *p) { (void)p; }
int baduaddr_span(caddr_t addr, u_int nbytes)
{ (void)addr; (void)nbytes; return 0; }
int baduaddr_rspan(caddr_t addr, u_int nbytes)
{ (void)addr; (void)nbytes; return 0; }
int baduaddr(caddr_t addr) { (void)addr; return 0; }
int ffs(u_long i)
{
    int n = 0;

    if (i == 0)
        return 0;
    while (!(i & 1)) {
        i >>= 1;
        n++;
    }
    return n + 1;
}

static unsigned tsleep_calls;
static unsigned tsleep_interrupt_at;	/* call that a signal ends; 0 never */
static int tsleep_check_mask;		/* tsleep() runs under tsleep_expect_mask */
static unsigned long tsleep_expect_mask;
#define TSLEEP_RUNAWAY	20000U

int
tsleep(caddr_t ident, int priority, u_int timo)
{
    unsigned long long total;

    (void)ident;
    (void)priority;
    tsleep_calls++;
    HK_CHECK(timo != 0 && timo <= 0x7fffffffU);
    if (tsleep_calls > TSLEEP_RUNAWAY) {
        HK_CHECK(0);
        return EINTR;
    }
    if (tsleep_check_mask)
        HK_CHECK((u.u_procp->p_sigmask & 0xffffUL) == tsleep_expect_mask);
    if (tsleep_interrupt_at != 0 && tsleep_calls == tsleep_interrupt_at)
        return EINTR;
    total = (unsigned long long)lbolt + timo;
    time.tv_sec = wall_advance(time.tv_sec, (long)(total / (unsigned)hz));
    lbolt = (int)(total % (unsigned)hz);
    return EWOULDBLOCK;
}

/* The system call argument shapes that setitimer() and getitimer() read. */
struct set_args { u_int which; struct itimerval *value, *old; };
struct get_args { u_int which; struct itimerval *value; };

static void
reset(void)
{
    unsigned i;

    bzero(&u, sizeof u);
    bzero(proc, sizeof proc);
    for (i = 0; i < 4; i++) {
        proc[i].p_stat = SRUN;
        proc[i].p_pid = 100 + i;
        proc[i].p_nxt = i < 3 ? &proc[i + 1] : NULL;
    }
    allproc = &proc[0];
    noproc = 1;
    u.u_procp = &proc[0];
    nsigs = 0;
    itimer_clock.seconds = 0;
    itimer_clock.ticks = 0;
    itimer_deadline_seconds = LONG_MAX;
    itimer_clock.deadline_ticks = 0;
    hk_ipl = 0;
}

static void
tick(unsigned n)
{
    while (n--)
        hardclock(0, 1);
}

/* setitimer() for p, in milliseconds. */
static int
set_timer(struct proc *p, u_int which, long value_ms, long interval_ms)
{
    struct set_args *args = (void *)u.u_arg;
    struct itimerval itv;

    itv.it_value.tv_sec = value_ms / 1000;
    itv.it_value.tv_usec = value_ms % 1000 * 1000;
    itv.it_interval.tv_sec = interval_ms / 1000;
    itv.it_interval.tv_usec = interval_ms % 1000 * 1000;
    u.u_procp = p;
    args->which = which;
    args->value = &itv;
    args->old = NULL;
    u.u_error = 0;
    setitimer();
    u.u_procp = &proc[0];
    return u.u_error;
}

static int
set_timeval(struct proc *p, u_int which, struct itimerval *itv)
{
    struct set_args *args = (void *)u.u_arg;

    u.u_procp = p;
    args->which = which;
    args->value = itv;
    args->old = NULL;
    u.u_error = 0;
    setitimer();
    u.u_procp = &proc[0];
    return u.u_error;
}

static struct itimerval
get_timer(struct proc *p, u_int which)
{
    struct get_args *args = (void *)u.u_arg;
    struct itimerval itv;

    bzero(&itv, sizeof itv);
    u.u_procp = p;
    args->which = which;
    args->value = &itv;
    u.u_error = 0;
    getitimer();
    u.u_procp = &proc[0];
    HK_CHECK(u.u_error == 0);
    return itv;
}

/* A remaining value in microseconds. */
static long long
usec_of(struct timeval tv)
{
    return tv.tv_sec * 1000000LL + tv.tv_usec;
}

static unsigned
signals_for(struct proc *p)
{
    unsigned i, n = 0;

    for (i = 0; i < nsigs && i < NSIG_LOG; i++)
        if (sigs[i].proc == p && sigs[i].signal == SIGALRM)
            n++;
    return n;
}

static int
armed(struct proc *p)
{
    return (p->p_realtimer.it_value | p->p_realtick) != 0;
}

/*
 * A one-shot timer signals once, on the tick the model predicts, from every
 * phase of the second, and a shorter wait than asked never occurs.
 */
static void
one_shot(void)
{
    static const long waits_ms[] = { 1, 10, 500, 999, 1000, 2500 };
    static const int phases[] = { 0, 1, 500, 998, 999 };
    unsigned w, f;

    for (w = 0; w < sizeof waits_ms / sizeof waits_ms[0]; w++)
        for (f = 0; f < sizeof phases / sizeof phases[0]; f++) {
            long start, wait = waits_ms[w];
            unsigned raises;

            reset();
            itimer_clock.seconds = 7;
            itimer_clock.ticks = phases[f];
            start = ticknow();
            HK_CHECK(set_timer(&proc[1], ITIMER_REAL, wait, 0) == 0);
            HK_CHECK(armed(&proc[1]));
            /*
             * Only the signalling tick enters softclock (one splhigh) and
             * the expiry scan (one splclock); an earlier scan would add more.
             */
            raises = hk_ipl_raises;
            tick(wait + 1);
            HK_CHECK(hk_ipl_raises - raises == 2);
            HK_CHECK(signals_for(&proc[1]) == 1);
            HK_CHECK(nsigs == 1);
            if (nsigs >= 1) {
                HK_CHECK(sigs[0].proc == &proc[1]);
                HK_CHECK(sigs[0].tick == start + wait + 1);
                HK_CHECK(sigs[0].tick - start >= wait + 1);
            }
            HK_CHECK(!armed(&proc[1]));
            HK_CHECK(proc[1].p_realtimer.it_value == 0 &&
                proc[1].p_realtick == 0);
            tick(3000);
            HK_CHECK(nsigs == 1);
            HK_CHECK(itimer_deadline_seconds == LONG_MAX);
            HK_CHECK(hk_ipl == 0);
        }
}

/* Periodic timers keep their phase: no drift over many periods. */
static void
periodic(void)
{
    unsigned i;
    long start;

    /* First signal on the first tick past the deadline, 11 ticks out. */
    reset();
    itimer_clock.seconds = 3;
    itimer_clock.ticks = 640;
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 10, 10) == 0);
    tick(1000);
    HK_CHECK(nsigs == 99);
    for (i = 0; i < nsigs && i < 99; i++)
        HK_CHECK(sigs[i].tick == start + 11 + 10 * (long)i);
    tick(10);
    HK_CHECK(nsigs == 100 && sigs[99].tick == start + 11 + 990);

    /* A 1 ms first period leaves 100 signals inside the first 1000 ticks. */
    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 1, 10) == 0);
    tick(1000);
    HK_CHECK(nsigs == 100);
    for (i = 0; i < nsigs && i < 100; i++)
        HK_CHECK(sigs[i].tick == start + 2 + 10 * (long)i);
    HK_CHECK(armed(&proc[0]));

    /* An interval of 1 s and a fraction crosses the second boundary. */
    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 5, 1500) == 0);
    tick(6 + 1500 * 3);
    HK_CHECK(nsigs == 4);
    for (i = 0; i < nsigs && i < 4; i++)
        HK_CHECK(sigs[i].tick == start + 6 + 1500 * (long)i);
}

/* getitimer() reports the remaining time down to one tick. */
static void
readback(void)
{
    struct itimerval itv;
    long left;
    unsigned i;

    reset();
    itimer_clock.seconds = 9;
    itimer_clock.ticks = 998;
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 500, 250) == 0);
    itv = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(usec_of(itv.it_value) == 500000);
    HK_CHECK(itv.it_interval.tv_sec == 0 &&
        itv.it_interval.tv_usec == 250000);
    for (i = 1; i <= 499; i++) {
        tick(1);
        itv = get_timer(&proc[0], ITIMER_REAL);
        left = usec_of(itv.it_value);
        HK_CHECK(left == (500 - (long)i) * 1000);
    }
    /* On the deadline tick the signal is one tick away, not zero. */
    tick(1);
    HK_CHECK(nsigs == 0);
    itv = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(usec_of(itv.it_value) == 1000);
    tick(1);
    HK_CHECK(nsigs == 1);
    itv = get_timer(&proc[0], ITIMER_REAL);
    /* Periodic: the next deadline is 250 ms past the last one. */
    HK_CHECK(usec_of(itv.it_value) == 249000);

    /* Due with the scan still pending reads as one tick, not zero. */
    reset();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 20, 0) == 0);
    monoclock_advance(5000);
    itv = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(usec_of(itv.it_value) == 1000);
    HK_CHECK(nsigs == 0);

    /* A timer that was never set, and one that was cancelled, read zero. */
    reset();
    itv = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(usec_of(itv.it_value) == 0 && usec_of(itv.it_interval) == 0);
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 400, 30) == 0);
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 0, 30) == 0);
    itv = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(usec_of(itv.it_value) == 0 && usec_of(itv.it_interval) == 30000);
    HK_CHECK(!armed(&proc[0]));
}

/* Re-arming replaces the deadline, earlier or later. */
static void
rearm(void)
{
    long start;

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 500, 0) == 0);
    tick(20);
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 100, 0) == 0);
    tick(1000);
    HK_CHECK(nsigs == 1 && sigs[0].tick == start + 20 + 101);

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 100, 0) == 0);
    tick(50);
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 400, 0) == 0);
    tick(1000);
    HK_CHECK(nsigs == 1 && sigs[0].tick == start + 50 + 401);

    /* A timer armed after the earliest scan was computed still fires. */
    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 400, 0) == 0);
    tick(401);
    HK_CHECK(nsigs == 1 && itimer_deadline_seconds == LONG_MAX);
    start = ticknow();
    HK_CHECK(set_timer(&proc[1], ITIMER_REAL, 30, 0) == 0);
    tick(100);
    HK_CHECK(nsigs == 2 && sigs[1].proc == &proc[1] &&
        sigs[1].tick == start + 31);
}

/* Cancelling the earliest timer leaves the next one on time. */
static void
cancel(void)
{
    long start;

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 100, 0) == 0);
    HK_CHECK(set_timer(&proc[1], ITIMER_REAL, 300, 0) == 0);
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 0, 0) == 0);
    HK_CHECK(!armed(&proc[0]));
    tick(150);
    HK_CHECK(nsigs == 0);
    /* The stale earliest value cost one scan and was recomputed. */
    HK_CHECK(itimer_deadline_seconds == 0 && itimer_clock.deadline_ticks == 300);
    tick(400);
    HK_CHECK(nsigs == 1 && sigs[0].proc == &proc[1] &&
        sigs[0].tick == start + 301);
}

/* Several processes expiring on one tick all receive SIGALRM. */
static void
simultaneous(void)
{
    long start;

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 50, 0) == 0);
    HK_CHECK(set_timer(&proc[2], ITIMER_REAL, 50, 0) == 0);
    tick(1);
    /* A 49 ms wait one tick later reaches the same deadline. */
    HK_CHECK(set_timer(&proc[3], ITIMER_REAL, 49, 0) == 0);
    tick(100);
    HK_CHECK(nsigs == 3);
    HK_CHECK(signals_for(&proc[0]) == 1 && signals_for(&proc[2]) == 1 &&
        signals_for(&proc[3]) == 1);
    HK_CHECK(sigs[0].tick == start + 51 && sigs[1].tick == start + 51 &&
        sigs[2].tick == start + 51);
    HK_CHECK(signals_for(&proc[1]) == 0);
}

/*
 * A scan another process's deadline triggers does not fire a timer whose
 * deadline is the current tick: that one is still owed a full tick.
 */
static void
neighbor_deadline(void)
{
    long start;

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 50, 0) == 0);
    HK_CHECK(set_timer(&proc[1], ITIMER_REAL, 51, 0) == 0);
    tick(100);
    HK_CHECK(nsigs == 2);
    HK_CHECK(nsigs == 2 && sigs[0].proc == &proc[0] &&
        sigs[0].tick == start + 51);
    HK_CHECK(nsigs == 2 && sigs[1].proc == &proc[1] &&
        sigs[1].tick == start + 52);
}

/* A child starts with all four fields clear and receives zero alarms. */
static void
fork_clears(void)
{
    struct proc *child;

    reset();
    freeproc = NULL;
    allproc = &proc[0];
    proc[0].p_nxt = NULL;
    proc[3].p_nxt = NULL;
    freeproc = &proc[3];
    proc[3].p_realtimer.it_value = 99;
    proc[3].p_realtimer.it_interval = 98;
    proc[3].p_realtick = 97;
    proc[3].p_realitick = 96;
    bzero(&root_inode, sizeof root_inode);
    u.u_cdir = &root_inode;
    u.u_lastfile = -1;
    u.u_procp = &proc[0];
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 200, 40) == 0);
    child = freeproc;
    HK_CHECK(newproc() == 0);
    HK_CHECK(child == &proc[3] && allproc == child);
    HK_CHECK(child->p_realtimer.it_value == 0);
    HK_CHECK(child->p_realtimer.it_interval == 0);
    HK_CHECK(child->p_realtick == 0);
    HK_CHECK(child->p_realitick == 0);
    HK_CHECK(armed(&proc[0]) && proc[0].p_realtimer.it_interval == 0 &&
        proc[0].p_realitick == 40);
    tick(500);
    HK_CHECK(signals_for(child) == 0);
    HK_CHECK(signals_for(&proc[0]) > 0);
}

/* settimeofday(2) and adjtime(2) leave the deadlines where they are. */
static void
time_steps(void)
{
    struct { struct timeval *delta, *old; } *adjust = (void *)u.u_arg;
    struct timeval tv, delta;
    long start, sec_before, deadline_sec;
    int tick_before, deadline_tick;
    static const long steps[] = { -1000000, 3, 1000000 };
    unsigned i, j;

    reset();
    time.tv_sec = 5000000;
    time.tv_usec = 0;
    lbolt = 0;
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 300, 0) == 0);
    deadline_sec = proc[0].p_realtimer.it_value;
    deadline_tick = proc[0].p_realtick;
    tick(100);
    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        struct { struct timeval *tv; struct timezone *tzp; } *sargs =
            (void *)u.u_arg;

        tv.tv_sec = 5000000 + steps[i];
        tv.tv_usec = 123000;
        sargs->tv = &tv;
        sargs->tzp = NULL;
        sec_before = itimer_clock.seconds;
        tick_before = itimer_clock.ticks;
        u.u_error = 0;
        gate_settimeofday();
        HK_CHECK(u.u_error == 0);
        HK_CHECK(time.tv_sec == tv.tv_sec);
        HK_CHECK(itimer_clock.seconds == sec_before && itimer_clock.ticks == tick_before);
        HK_CHECK(proc[0].p_realtimer.it_value == deadline_sec &&
            proc[0].p_realtick == deadline_tick);

        /* A step (200 s is past the slew range), then a 40 ms slew. */
        for (j = 0; j < 2; j++) {
            delta.tv_sec = j == 0 ? (steps[i] > 0 ? 200 : -200) : 0;
            delta.tv_usec = j == 0 ? 0 : 40000;
            adjust->delta = &delta;
            adjust->old = NULL;
            u.u_error = 0;
            adjtime();
            HK_CHECK(u.u_error == 0);
            HK_CHECK(itimer_clock.seconds == sec_before && itimer_clock.ticks == tick_before);
            HK_CHECK(proc[0].p_realtimer.it_value == deadline_sec &&
                proc[0].p_realtick == deadline_tick);
        }
    }
    tick(100);
    HK_CHECK(nsigs == 0);
    tick(101);
    HK_CHECK(nsigs == 1 && sigs[0].tick == start + 301);
}

/* Ticks the clock interrupt missed fire on the next tick. */
static void
catch_up(void)
{
    long start;
    unsigned i;

    reset();
    start = ticknow();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 100, 0) == 0);
    tick(10);
    monoclock_advance(5000);
    HK_CHECK(itimer_clock.seconds == 5 && itimer_clock.ticks == 10);
    HK_CHECK(nsigs == 0);
    tick(1);
    HK_CHECK(nsigs == 1 && sigs[0].tick == start + 5011);
    HK_CHECK(!armed(&proc[0]));

    /*
     * A periodic timer keeps its phase: the periods missed in the window
     * come one per tick until the deadline (10 + 10 j for period j) falls
     * behind the clock again, then they are 10 ticks apart.
     */
    reset();
    HK_CHECK(set_timer(&proc[0], ITIMER_REAL, 10, 10) == 0);
    monoclock_advance(5000);
    tick(1000);
    HK_CHECK(nsigs == 599);
    for (i = 0; i < 555; i++)
        HK_CHECK(sigs[i].tick == 5001 + (long)i);
    HK_CHECK(sigs[555].tick == 5561);
    for (i = 556; i < nsigs; i++)
        HK_CHECK(sigs[i].tick == sigs[i - 1].tick + 10);
    HK_CHECK(sigs[598].tick == 5991);

    /* Carry from the tick counter into seconds. */
    reset();
    itimer_clock.ticks = 999;
    monoclock_advance(1);
    HK_CHECK(itimer_clock.seconds == 1 && itimer_clock.ticks == 0);
    monoclock_advance(2999);
    HK_CHECK(itimer_clock.seconds == 3 && itimer_clock.ticks == 999);
    monoclock_advance(1);
    HK_CHECK(itimer_clock.seconds == 4 && itimer_clock.ticks == 0);
    tick(1000);
    HK_CHECK(itimer_clock.seconds == 5 && itimer_clock.ticks == 0);
}

/* The largest accepted interval and value survive a round trip. */
static void
limits(void)
{
    struct itimerval itv, back;

    reset();
    itimer_clock.seconds = 12345;
    itimer_clock.ticks = 321;
    bzero(&itv, sizeof itv);
    itv.it_value.tv_sec = 100000000L;
    itv.it_interval.tv_sec = 100000000L;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == 0);
    back = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(back.it_interval.tv_sec == 100000000L &&
        back.it_interval.tv_usec == 0);
    HK_CHECK(usec_of(back.it_value) == 100000000LL * 1000000LL);

    itv.it_value.tv_sec = 0;
    itv.it_value.tv_usec = 999999;
    itv.it_interval.tv_sec = 100000000L;
    itv.it_interval.tv_usec = 999999;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == 0);
    back = get_timer(&proc[0], ITIMER_REAL);
    /* 999999 us rounds up to a whole second and carries. */
    HK_CHECK(back.it_interval.tv_sec == 100000001L &&
        back.it_interval.tv_usec == 0);
    HK_CHECK(usec_of(back.it_value) == 1000000);

    /* The old 100,000,000 s bound is gone: the next second is accepted. */
    itv.it_value.tv_sec = 100000001L;
    itv.it_value.tv_usec = 0;
    itv.it_interval.tv_sec = 100000001L;
    itv.it_interval.tv_usec = 0;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == 0);
    back = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(back.it_interval.tv_sec == 100000001L &&
        back.it_interval.tv_usec == 0);
    HK_CHECK(usec_of(back.it_value) == 100000001LL * 1000000LL);

    itv.it_interval.tv_sec = 0;
    itv.it_value.tv_usec = 1000000;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == EINVAL);
}

/*
 * A value or interval above what the timer can hold is clamped, not refused:
 * LONG_MAX / 2 seconds for ITIMER_REAL, so that the deadline added to the
 * monotonic clock cannot overflow a long, and LONG_MAX / hz for VIRTUAL and
 * PROF. The largest tv_sec the kernel's layout carries, 0x7fffffff, is
 * accepted at either width; 2^31 and above is a negative userland value and
 * stays invalid.
 */
static void
clamps(void)
{
    struct itimerval itv, back;
    long real_limit = LONG_MAX / 2;
    long tick_limit = LONG_MAX / hz;
    long want;
    int which;

    reset();
    itimer_clock.seconds = 12345;
    itimer_clock.ticks = 321;
    bzero(&itv, sizeof itv);
    itv.it_value.tv_sec = 0x7fffffffL;
    itv.it_interval.tv_sec = 0x7fffffffL;
    want = 0x7fffffffL > real_limit ? real_limit : 0x7fffffffL;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == 0);
    back = get_timer(&proc[0], ITIMER_REAL);
    HK_CHECK(back.it_interval.tv_sec == want && back.it_interval.tv_usec == 0);
    HK_CHECK(usec_of(back.it_value) == (long long)want * 1000000LL);

    /* The clamped deadline is a real deadline: the signal arrives then. */
    reset();
    bzero(&itv, sizeof itv);
    itv.it_value.tv_sec = 5;
    itv.it_value.tv_usec = 0;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == 0);
    tick(5000);
    HK_CHECK(nsigs == 0);
    tick(1);
    HK_CHECK(nsigs == 1);

    for (which = ITIMER_VIRTUAL; which <= ITIMER_PROF; which++) {
        reset();
        bzero(&itv, sizeof itv);
        itv.it_value.tv_sec = 0x7fffffffL;
        itv.it_interval.tv_sec = 0x7fffffffL;
        want = 0x7fffffffL > tick_limit ? tick_limit : 0x7fffffffL;
        HK_CHECK(set_timeval(&proc[0], which, &itv) == 0);
        back = get_timer(&proc[0], which);
        HK_CHECK(back.it_value.tv_sec == want && back.it_value.tv_usec == 0);
        HK_CHECK(back.it_interval.tv_sec == want &&
            back.it_interval.tv_usec == 0);
    }

    /* Whole seconds at the limit plus a fraction round up past it: clamp. */
    reset();
    bzero(&itv, sizeof itv);
    itv.it_value.tv_sec = tick_limit < 0x7fffffffL ? tick_limit : 0x7fffffffL;
    itv.it_value.tv_usec = 1;
    HK_CHECK(set_timeval(&proc[0], ITIMER_VIRTUAL, &itv) == 0);

    /* A negative tv_sec arrives as 2^31 or more and is refused. */
    reset();
    bzero(&itv, sizeof itv);
    itv.it_value.tv_sec = (long)0x80000000UL;
    HK_CHECK(set_timeval(&proc[0], ITIMER_REAL, &itv) == EINVAL);
    HK_CHECK(set_timeval(&proc[0], ITIMER_VIRTUAL, &itv) == EINVAL);
    bzero(&itv, sizeof itv);
    itv.it_interval.tv_sec = (long)0x80000000UL;
    HK_CHECK(set_timeval(&proc[0], ITIMER_PROF, &itv) == EINVAL);
}

/* The select() system call: what u.u_arg holds for it. */
struct select_args {
    int nd;
    fd_set *in, *ou, *ex;
    struct timeval *tv;
};

/*
 * One select() with no descriptors, from a wall clock at clock seconds, for
 * tv_sec seconds. Returns u_error; the clock advance, in seconds modulo
 * 2^32, is left in select_elapsed.
 */
static unsigned long select_elapsed;

static int
timed_select(unsigned long clock, unsigned long tv_sec, long tv_usec)
{
    struct timeval tv;
    struct select_args *args;

    reset();
    time.tv_sec = (long)clock;
    time.tv_usec = 0;
    lbolt = 0;
    tsleep_calls = 0;
    args = (struct select_args *)u.u_arg;
    tv.tv_sec = (long)tv_sec;
    tv.tv_usec = tv_usec;
    args->nd = 0;
    args->in = args->ou = args->ex = NULL;
    args->tv = &tv;
    select();
    select_elapsed = ((unsigned long)time.tv_sec - clock) & 0xffffffffUL;
    return u.u_error;
}

/* The pselect() system call: what u.u_arg holds for it. */
struct pselect_call {
    int nd;
    fd_set *in, *ou, *ex;
    struct timespec *ts;
    sigset_t *maskp;
};

/*
 * A pselect() of sec seconds from a process whose mask is before, waiting
 * under wait_mask. Returns u_error. The wait runs under the temporary mask
 * and the caller's mask is back when pselect() returns.
 */
static int
timed_pselect(unsigned long before, unsigned long wait_mask, long sec)
{
    struct timespec ts;
    sigset_t mask = wait_mask;
    struct pselect_call *args;

    reset();
    time.tv_sec = 1000;
    time.tv_usec = 0;
    lbolt = 0;
    tsleep_calls = 0;
    u.u_procp->p_sigmask = before;
    tsleep_check_mask = 1;
    tsleep_expect_mask = wait_mask;
    ts.tv_sec = sec;
    ts.tv_nsec = 0;
    args = (struct pselect_call *)u.u_arg;
    args->nd = 0;
    args->in = args->ou = args->ex = NULL;
    args->ts = &ts;
    args->maskp = &mask;
    pselect();
    tsleep_check_mask = 0;
    return u.u_error;
}

/*
 * The mask a caught signal's frame restores: the expression of postsig()
 * (sys/kern/kern_sig.c), which prefers the mask saved before a sigsuspend()
 * or pselect() wait while SAS_OLDMASK is set.
 */
static unsigned long
frame_return_mask(void)
{
    if (u.u_psflags & SAS_OLDMASK)
        return (unsigned long)u.u_oldmask;
    return (unsigned long)u.u_procp->p_sigmask;
}

/*
 * A pselect() that times out leaves the saved-mask flag clear and the
 * caller's mask in place, so a signal caught after the caller changed its
 * mask returns to the new mask; one that a signal ended leaves the temporary
 * mask installed and the flag set for postsig(), with the mask from before
 * the wait as the mask the handler returns to.
 */
static void
pselect_mask_state(void)
{
    HK_CHECK(timed_pselect(0x00f0UL, 0x0600UL, 5) == 0);
    HK_CHECK((unsigned long)u.u_procp->p_sigmask == 0x00f0UL);
    HK_CHECK((u.u_psflags & SAS_OLDMASK) == 0);
    u.u_procp->p_sigmask = 0x00f8UL;	/* the caller blocks another signal */
    HK_CHECK(frame_return_mask() == 0x00f8UL);

    /*
     * A signal that ends the wait is dispatched while the temporary mask is
     * in force, and the handler returns to the caller's mask from before
     * the call, not to the temporary one.
     */
    tsleep_interrupt_at = 1;
    HK_CHECK(timed_pselect(0x00f0UL, 0x0600UL, 5) == EINTR);
    tsleep_interrupt_at = 0;
    HK_CHECK((unsigned long)u.u_procp->p_sigmask == 0x0600UL);
    HK_CHECK((u.u_psflags & SAS_OLDMASK) != 0);
    HK_CHECK((unsigned long)u.u_oldmask == 0x00f0UL);
    HK_CHECK(frame_return_mask() == 0x00f0UL);

    /* The same when the signal ends the second wait of a retried deadline. */
    tsleep_interrupt_at = 2;
    HK_CHECK(timed_pselect(0x00f0UL, 0x0600UL, 3000000) == EINTR);
    tsleep_interrupt_at = 0;
    HK_CHECK(tsleep_calls == 2);
    HK_CHECK((unsigned long)u.u_procp->p_sigmask == 0x0600UL);
    HK_CHECK((u.u_psflags & SAS_OLDMASK) != 0);
    HK_CHECK(frame_return_mask() == 0x00f0UL);

    /* The wait that the signal ended began from the caller's mask. */
    HK_CHECK(timed_pselect(0x0000UL, 0x0600UL, 3000000) == 0);
    HK_CHECK((unsigned long)u.u_procp->p_sigmask == 0x0000UL);

    /* A timeout after a retry, past a saturated tick count, is a timeout too. */
    HK_CHECK(timed_pselect(0x00f0UL, 0x0600UL, 3000000) == 0);
    HK_CHECK(tsleep_calls == 2);
    HK_CHECK((u.u_psflags & SAS_OLDMASK) == 0);
    HK_CHECK((unsigned long)u.u_procp->p_sigmask == 0x00f0UL);
}

/*
 * select() waits the whole timeout, however long: a tick count that
 * saturates in hzto() ends one tsleep(), and the wall clock decides whether
 * the deadline has passed. The bound that refused a timeout above
 * 100,000,000 s is the largest tv_sec of the kernel layout instead, and a
 * deadline that would wrap past the last count of the clock ends at the
 * last second.
 */
static void
select_waits(void)
{
    static const struct { unsigned long clock, sec; } waits[] = {
        { 1000UL, 1UL },
        { 1000UL, 2147483UL },
        { 1000UL, 2147484UL },		/* first saturated tick count */
        { 1000UL, 100000000UL },	/* the old bound */
        { 1000UL, 100000001UL },	/* the old refusal */
        { 1800000000UL, 0x7fffffffUL },	/* the largest tv_sec */
        { 0xffffff00UL, 100UL },	/* ends before the last count */
    };
    unsigned i;

    for (i = 0; i < sizeof waits / sizeof waits[0]; i++) {
        HK_CHECK(timed_select(waits[i].clock, waits[i].sec, 0) == 0);
        HK_CHECK(select_elapsed >= waits[i].sec &&
            select_elapsed <= waits[i].sec + 1);
    }

    /* One second needs one sleep; the longest needs a sleep per saturation. */
    HK_CHECK(timed_select(1000UL, 1UL, 0) == 0 && tsleep_calls == 1);
    HK_CHECK(timed_select(1000UL, 4294967UL, 0) == 0 && tsleep_calls == 2);

    /*
     * A deadline past the last count ends at the last second, once. The
     * count wraps only where long has the target's width.
     */
    if (sizeof(long) == 4) {
        HK_CHECK(timed_select(0xfffffff0UL, 100UL, 0) == 0);
        HK_CHECK((unsigned long)time.tv_sec == 0xffffffffUL);
        HK_CHECK(select_elapsed == 15 && tsleep_calls <= 2);
        HK_CHECK(timed_select(0xffffffffUL, 1UL, 0) == 0);
        HK_CHECK(tsleep_calls <= 2);
    }

    /* 2^31 and above is a negative tv_sec of the layout: invalid. */
    HK_CHECK(timed_select(1000UL, 0x80000000UL, 0) == EINVAL);
    HK_CHECK(tsleep_calls == 0 && select_elapsed == 0);
    HK_CHECK(timed_select(1000UL, 0xffffffffUL, 0) == EINVAL);
    HK_CHECK(timed_select(1000UL, 1UL, 1000000L) == EINVAL);

    /* A signal ends the wait whenever it arrives. */
    tsleep_interrupt_at = 3;
    HK_CHECK(timed_select(1000UL, 100000000UL, 0) == EINTR);
    HK_CHECK(tsleep_calls == 3);
    tsleep_interrupt_at = 0;
}

/* VIRTUAL and PROF hold sec * hz + ceil(usec / usechz) and read back exact. */
static void
virtual_prof(void)
{
    static const struct { long sec, usec; long ticks; } cases[] = {
        { 0, 1, 1 }, { 0, 999, 1 }, { 0, 1000, 1 }, { 0, 1001, 2 },
        { 0, 999999, 1000 }, { 1, 0, 1000 }, { 1, 1, 1001 },
        { 3, 500000, 3500 }, { 2000, 999000, 2000999 },
    };
    unsigned i, which;

    for (which = ITIMER_VIRTUAL; which <= ITIMER_PROF; which++)
        for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
            struct itimerval itv, back;
            struct k_itimerval *t;

            reset();
            bzero(&itv, sizeof itv);
            itv.it_value.tv_sec = cases[i].sec;
            itv.it_value.tv_usec = cases[i].usec;
            itv.it_interval.tv_sec = cases[i].sec;
            itv.it_interval.tv_usec = cases[i].usec;
            HK_CHECK(set_timeval(&proc[0], which, &itv) == 0);
            t = &u.u_timer[which - 1];
            HK_CHECK(t->it_value == cases[i].ticks);
            HK_CHECK(t->it_interval == cases[i].ticks);
            back = get_timer(&proc[0], which);
            if (cases[i].usec % 1000 == 0) {
                HK_CHECK(back.it_value.tv_sec == cases[i].sec &&
                    back.it_value.tv_usec == cases[i].usec);
                HK_CHECK(back.it_interval.tv_sec == cases[i].sec &&
                    back.it_interval.tv_usec == cases[i].usec);
            }
            HK_CHECK(back.it_value.tv_sec == cases[i].ticks / hz);
            HK_CHECK(back.it_value.tv_usec ==
                cases[i].ticks % hz * usechz);
            HK_CHECK(proc[0].p_realtimer.it_value == 0 &&
                !armed(&proc[0]) && itimer_deadline_seconds == LONG_MAX);
        }
}

/*
 * The wall clock counts seconds since 1970 modulo 2^32 and is read
 * unsigned, so it carries out of bit 31 in January 2038 and stays ordered
 * to 2106. The cases need the target's 32-bit long: a 64-bit long never
 * reaches the carry. HK_WALL_ILP32 marks the build that has it and runs
 * them; the kernel's LONG_MAX is the target's in either build and cannot
 * tell the two apart.
 */
#ifdef HK_WALL_ILP32
_Static_assert(sizeof(long) == 4, "the wall clock cases need a 32-bit long");
#endif

static void
wall_clock_carry(void)
{
#ifdef HK_WALL_ILP32
    struct { struct timeval *delta, *old; } *adjust = (void *)u.u_arg;
    struct { struct timeval *tv; struct timezone *tzp; } *sargs =
        (void *)u.u_arg;
    struct timeval tv, delta, deadline;
    static const struct {
        unsigned long clock;
        long step;
        int error;
    } steps[] = {
        { 0x7ffffff0UL, 200, 0 },        /* across the carry */
        { 0x90000000UL, -200, 0 },       /* back, past the carry */
        { 0x800000c8UL, -400, 0 },       /* back across the carry */
        { 0xffffff00UL, 200, 0 },        /* up to the last minutes of 2106 */
        { 0xffffff80UL, 200, EINVAL },   /* past the unsigned count */
        { 100UL, -200, EINVAL },         /* before 1970 */
    };
    unsigned i;

    reset();
    /* hardclock() carries the second count out of bit 31. */
    time.tv_sec = 0x7fffffffL;
    time.tv_usec = 0;
    lbolt = hz - 1;
    tick(1);
    HK_CHECK((unsigned long)time.tv_sec == 0x80000000UL);

    /* hzto() measures a deadline across the carry and past it. */
    time.tv_sec = 0x7ffffffbL;
    time.tv_usec = 0;
    deadline.tv_sec = (long)0x80000005UL;
    deadline.tv_usec = 0;
    HK_CHECK(hzto(&deadline) == 10 * hz);
    time.tv_sec = (long)0x90000000UL;
    deadline.tv_sec = (long)0x9000000aUL;
    HK_CHECK(hzto(&deadline) == 10 * hz);

    /*
     * A clock stepped across more than 2^31 seconds keeps its order with a
     * pending deadline: far ahead waits the longest sleep, far behind is
     * due at once.
     */
    time.tv_sec = (long)1800000000UL;
    deadline.tv_sec = (long)4000000000UL;
    HK_CHECK(wall_interval(deadline.tv_sec, time.tv_sec) == LONG_MAX);
    HK_CHECK(wall_interval(time.tv_sec, deadline.tv_sec) == -LONG_MAX);
    HK_CHECK(hzto(&deadline) == 0x7fffffff);
    HK_CHECK(!wall_reached(&deadline, time.tv_sec, 0));
    time.tv_sec = (long)4000000000UL;
    deadline.tv_sec = (long)1800000001UL;
    HK_CHECK(hzto(&deadline) == 0);
    HK_CHECK(wall_reached(&deadline, time.tv_sec, 0));

    /* A deadline past the carry is not reached by a clock before it. */
    deadline.tv_sec = (long)0x80000001UL;
    deadline.tv_usec = 5;
    HK_CHECK(!wall_reached(&deadline, 0x7fffffffL, 999999));
    HK_CHECK(!wall_reached(&deadline, (long)0x80000001UL, 4));
    HK_CHECK(wall_reached(&deadline, (long)0x80000001UL, 5));
    HK_CHECK(wall_reached(&deadline, (long)0x80000002UL, 0));

    /* A five-second period keeps its phase across the carry. */
    HK_CHECK(wall_every(0x7ffffffdL, 5));
    HK_CHECK(wall_every((long)0x80000002UL, 5));
    HK_CHECK(!wall_every((long)0x80000003UL, 5));

    /* timevaladd() carries a microsecond overflow into bit 31. */
    tv.tv_sec = 0x7fffffffL;
    tv.tv_usec = 999999;
    delta.tv_sec = 0;
    delta.tv_usec = 1;
    timevaladd(&tv, &delta);
    HK_CHECK((unsigned long)tv.tv_sec == 0x80000000UL && tv.tv_usec == 0);

    /* settimeofday(2) moves the boot time by the same distance. */
    time.tv_sec = 0x7ffffff0L;
    time.tv_usec = 0;
    lbolt = 0;
    boottime.tv_sec = 0x7fffff00L;
    tv.tv_sec = (long)0x80000010UL;
    tv.tv_usec = 0;
    sargs->tv = &tv;
    sargs->tzp = NULL;
    u.u_error = 0;
    gate_settimeofday();
    HK_CHECK(u.u_error == 0);
    HK_CHECK((unsigned long)time.tv_sec == 0x80000010UL);
    HK_CHECK((unsigned long)boottime.tv_sec == 0x7fffff20UL);
    time.tv_sec = (long)1800000000UL;
    boottime.tv_sec = (long)1799999000UL;
    tv.tv_sec = (long)4000000000UL;
    u.u_error = 0;
    gate_settimeofday();
    HK_CHECK(u.u_error == 0);
    HK_CHECK((unsigned long)boottime.tv_sec == 3999999000UL);

    /* adjtime(2) steps the clock anywhere inside 1970..2106 and nowhere else. */
    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        time.tv_sec = (long)steps[i].clock;
        time.tv_usec = 0;
        lbolt = 0;
        delta.tv_sec = steps[i].step;
        delta.tv_usec = 0;
        adjust->delta = &delta;
        adjust->old = NULL;
        u.u_error = 0;
        adjtime();
        HK_CHECK(u.u_error == steps[i].error);
        HK_CHECK((unsigned long)time.tv_sec == (steps[i].error ?
            steps[i].clock : steps[i].clock + (unsigned long)steps[i].step));
    }
#endif
}

int
main(void)
{
    one_shot();
    periodic();
    readback();
    rearm();
    cancel();
    simultaneous();
    neighbor_deadline();
    fork_clears();
    time_steps();
    catch_up();
    limits();
    clamps();
    virtual_prof();
    wall_clock_carry();
    select_waits();
    pselect_mask_state();
    return hk_verdict("itimer");
}
