/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 *   list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright notice,
 *   this list of conditions and the following disclaimer in the documentation
 *   and/or other materials provided with the distribution.
 * * Neither the name of the copyright holder nor the names of its
 *   contributors may be used to endorse or promote products derived from
 *   this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * ILP32 host gate for reported kernel hang and scheduling claims. The
 * definitions of sleep(), wakeup(), schedcpu(), the dispatcher (swtch()),
 * sched(), the script exec, the text restore and release of swap, the inode
 * read path and the audio write are extracted from the production sources by
 * hang_claims_extract.py. The harness supplies the context switch, the block
 * device, namei(), the two image copies of the swapper and the sample clock.
 *
 * A case that names a present defect or hazard asserts the current behavior.
 * The repair of that defect changes the case; the mutant that applies the
 * repair fails at it.
 */
#include "hostkern.h"
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/map.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/inode.h>
#include <sys/mount.h>
#include <sys/namei.h>
#include <sys/dir.h>
#include <sys/uio.h>
#include <sys/fs.h>
#include <sys/file.h>
#include <sys/vm.h>
#include <sys/kernel.h>
#include <sys/exec.h>
#include <sys/exec_aout.h>
#include <sys/signalvar.h>
#include <sys/stat.h>
#include <sys/capacity.h>
#include <machine/debug.h>
#include <rp2040/dev/picopcm.h>

#define CHECK(condition, name) do {                             \
    hk_checks++;                                                \
    if (!(condition))                                           \
        hk_fail(__FILE__, __LINE__, name);                      \
} while (0)

struct user u;
struct proc proc[NPROC];
struct proc *allproc, *qs;
char runin, runout;
char __user_data_start[64];
struct map swapmap[1];
struct mount mount[NMOUNT];
struct vmrate cnt;
int lbolt, securelevel, hz = 1000;
char *panicstr;
int noproc;
daddr_t rablock;
dev_t swapdev;
static struct pcm_ring pcm;

void kernel_sched(void);
void kernel_swtch(void);

/* Nonlocal exits: the harness leaves sched(), pcmwrite() and swtch(). */
static void *swapper_exit[5], *write_exit[5], *deadlock_exit[5], *dispatch_exit[5];
static size_t dispatched;
static _Noreturn void
dispatch(size_t address)
{
    dispatched = address;
    __builtin_longjmp(dispatch_exit, 1);
}

#undef setjmp
#undef longjmp
#define setjmp(buffer) ((void)(buffer), 0)
#define longjmp(address, buffer) ((void)(buffer), dispatch(address))

static void context_switch(void);
#define swtch() context_switch()
void idle(void);

void timeout(void (*function)(caddr_t), caddr_t argument, int ticks)
{
    (void)function; (void)argument; (void)ticks;
}
void untimeout(void (*function)(caddr_t), caddr_t argument)
{
    (void)function; (void)argument;
}
void vmmeter(void) { }
void idle(void) { panic("nothing to dispatch"); }
int issignal(struct proc *p) { (void)p; return 0; }

#include "hang_claims_types.h"

/* execve()'s arguments, as sys/kern/kern_exec.c lays them out. */
struct execa {
    char *fname;
    char **argp;
    char **envp;
};

/* The block device: one block per inode number, with one injected failure. */
static char content[8][DEV_BSIZE];
static struct buf block_buffer;
static int pass_reads, fail_reads;

struct buf *
getblk(dev_t dev, daddr_t block)
{
    static char data[MAXBSIZE];

    bzero(&block_buffer, sizeof(block_buffer));
    block_buffer.b_addr = data;
    block_buffer.b_dev = dev;
    block_buffer.b_blkno = block;
    return &block_buffer;
}

static void
strategy(struct buf *bp)
{
    bp->b_flags |= B_DONE;
    if (pass_reads > 0) {
        pass_reads--;
    } else if (fail_reads > 0) {
        fail_reads--;
        bp->b_flags |= B_ERROR;
        return;
    }
    bcopy(content[bp->b_blkno], bp->b_addr, DEV_BSIZE);
}

const struct bdevsw bdevsw[] = { { .d_strategy = strategy } };
const struct cdevsw cdevsw[1];

struct buf *breada(dev_t dev, daddr_t block, daddr_t next)
{
    (void)next;
    return bread(dev, block);
}
struct buf *geteblk(void) { return getblk(0, 0); }
void brelse(struct buf *bp) { (void)bp; }
int bwrite(struct buf *bp) { (void)bp; panic("write"); return 0; }
void bdwrite(struct buf *bp) { (void)bp; panic("write"); }
daddr_t bmap(struct inode *ip, daddr_t block, int rw, int flags)
{
    (void)block; (void)rw; (void)flags;
    return ip->i_number;
}
int uiomove(caddr_t data, u_int count, struct uio *uio)
{
    if (uio->uio_iov != NULL && uio->uio_iov->iov_base != NULL &&
        uio->uio_rw == UIO_READ) {
        bcopy(data, uio->uio_iov->iov_base, count);
        uio->uio_iov->iov_base = (caddr_t)uio->uio_iov->iov_base + count;
    }
    uio->uio_resid -= count;
    uio->uio_offset += count;
    return 0;
}
void itrunc(struct inode *ip, off_t length, int flags)
{
    (void)ip; (void)length; (void)flags;
}
int syncip(struct inode *ip) { (void)ip; return 0; }
int ufs_sync(struct mount *mp) { (void)mp; return 0; }
int bdev_checkpoint(dev_t dev) { (void)dev; return 0; }
dev_t chrtoblk(dev_t dev) { (void)dev; return NODEV; }
int blkoverlap(dev_t first, dev_t second) { (void)first; (void)second; return 0; }
void psignal(struct proc *p, int signal) { p->p_sig |= sigmask(signal); }

/* Inodes and names. namei() takes the lock iget() and igrab() take. */
static struct inode inodes[8];
static const struct { const char *path; int inode; } names[] = {
    { "/a", 1 }, { "/link-to-a", 1 }, { "/b", 2 },
};
static int lookups, slept_on_lock;

struct inode *
namei(struct nameidata *ndp)
{
    const char *path = ndp->ni_dirp;
    unsigned int index;

    if (++lookups > 4) {
        u.u_error = ELOOP;
        return NULL;
    }
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++) {
        struct inode *ip;

        if (!hk_streq(path, names[index].path))
            continue;
        ip = &inodes[names[index].inode];
        if (ip->i_flag & ILOCKED) {
            slept_on_lock++;
            u.u_error = EDEADLK;
            return NULL;
        }
        ip->i_flag |= ILOCKED;
        ip->i_count++;
        bzero(ndp->ni_dent.d_name, sizeof(ndp->ni_dent.d_name));
        ndp->ni_dent.d_name[0] = path[1];
        return ip;
    }
    u.u_error = ENOENT;
    return NULL;
}

void iunlock(struct inode *ip) { ip->i_flag &= ~ILOCKED; }
void irele(struct inode *ip) { ip->i_count--; }
void iput(struct inode *ip) { iunlock(ip); irele(ip); }
void ilock(struct inode *ip) { ILOCK(ip); }
void exec_text_unhold(struct inode *ip) { ip->i_flag &= ~ITEXT; }
int access(struct inode *ip, int mode) { (void)ip; (void)mode; return 0; }
int copystr(char *from, char *to, u_int size, u_int *copied)
{
    u_int count = 0;

    while (count < size && (to[count] = from[count]) != 0)
        count++;
    if (copied != NULL)
        *copied = count;
    return count < size ? 0 : ENAMETOOLONG;
}
void exec_alloc_freeall(struct exec_params *epp) { (void)epp; }
void fdcloseexec(void) { }
void kernel_exit(int status) { (void)status; panic("exit"); }
#define exit(status) kernel_exit(status)
int exec_aout_check(struct exec_params *epp) { (void)epp; return ENOEXEC; }
int exec_elf_check(struct exec_params *epp) { (void)epp; return ENOEXEC; }
int exec_script_check(struct exec_params *epp);
int exec_check(struct exec_params *epp);
extern const struct execsw execsw[];
extern int nexecs;

/* The swapper's copies: the text restore of swapin() is the production one. */
static int swapouts[NPROC], swapins[NPROC];
static int exec_text_restore_call(struct proc *p);

int swap_exchange_switch(struct swap_image_reservation *reservation,
    struct proc *outgoing, struct proc *incoming, int pool_backed)
{
    (void)incoming;
    (void)pool_backed;
    bzero(reservation, sizeof(*reservation));
    (void)outgoing;
    return 0;
}
void swap_exchange_inplace(struct swap_image_reservation *reservation,
    struct proc *outgoing, struct proc *incoming)
{
    (void)reservation; (void)outgoing; (void)incoming;
    panic("exchange");
}
void swapout(struct proc *p, int freecore, u_int odata, u_int ostack,
    struct swap_image_reservation *reservation)
{
    (void)freecore; (void)odata; (void)ostack; (void)reservation;
    p->p_time = 0;
    swapouts[p - proc]++;
}
void swapin(struct proc *p)
{
    if (p->p_tip != NULL && exec_text_restore_call(p) != 0)
        psignal(p, SIGKILL);
    if (p->p_stat == SRUN)
        setrq(p);
    p->p_flag |= SLOAD;
    p->p_time = 0;
    swapins[p - proc]++;
}
void swap_lost_sweep(void) { panic("lost device"); }

#include HANG_CLAIMS_FUNCTIONS

#undef swtch
#undef longjmp
#undef setjmp

static int
exec_text_restore_call(struct proc *p)
{
    return exec_text_restore(p, __user_data_start, 16);
}

static int resume_swapper, swapper_slept;

/* Run sched() as proc 0 until it sleeps. */
static void
run_swapper(void)
{
    struct proc *current = u.u_procp;

    u.u_procp = &proc[0];
    /* Dispatch proc 0: off its sleep queue and off the run queue. */
    if (proc[0].p_wchan != NULL)
        unsleep(&proc[0]);
    for (struct proc *p = qs; p != NULL; p = p->p_link)
        if (p == &proc[0]) {
            remrq(p);
            break;
        }
    proc[0].p_stat = SRUN;
    /*
     * sched() is entered again from its top, so the assignment sleep()
     * makes to u_error when it returns is made here.
     */
    if (swapper_slept) {
        u.u_error = 0;
        swapper_slept = 0;
    }
    if (__builtin_setjmp(swapper_exit) == 0)
        kernel_sched();
    u.u_procp = current;
}

static struct proc *writer;
static int writing, lock_cycle, naps, seconds, interruptible_sleep;static struct inode *first_wait, *second_wait;

/* What swtch() does for the caller of the extracted tsleep(). */
static void
context_switch(void)
{
    struct proc *current = u.u_procp;

    if (current == &proc[0]) {
        if (resume_swapper) {
            wakeup((caddr_t)&lbolt);
            return;
        }
        swapper_slept = 1;
        __builtin_longjmp(swapper_exit, 1);
    }
    interruptible_sleep = (current->p_flag & P_SINTR) != 0;
    if (lock_cycle == 1) {
        lock_cycle = 2;
        first_wait = (struct inode *)current->p_wchan;
        u.u_procp = &proc[2];
        exec_text_release(&proc[2], &inodes[1]);
        panic("second release returned");
    }
    if (lock_cycle == 2) {
        second_wait = (struct inode *)current->p_wchan;
        __builtin_longjmp(deadlock_exit, 1);
    }
    if (!writing)
        return;

    run_swapper();
    if (++naps * PCM_NAP_TICKS >= (seconds + 1) * HZ) {
        seconds++;
        schedcpu(NULL);
    }
    endtsleep((caddr_t)current);
    run_swapper();
    if (swapouts[current - proc] != 0)
        __builtin_longjmp(write_exit, 1);
    remrq(current);
    for (int sample = 0; sample < PCM_RATE * PCM_NAP_TICKS / HZ &&
        pcm_fill(&pcm) != 0; sample++)
        (void)pcm_get(&pcm);
}

static void
reset(void)
{
    bzero(&u, sizeof(u));
    bzero(proc, sizeof(proc));
    bzero(inodes, sizeof(inodes));
    bzero(mount, sizeof(mount));
    bzero(slpque, sizeof(slpque));
    bzero(content, sizeof(content));
    bzero(swapouts, sizeof(swapouts));
    bzero(swapins, sizeof(swapins));
    qs = NULL;
    runin = runout = 0;
    writing = lock_cycle = naps = seconds = 0;
    resume_swapper = swapper_slept = 0;
    lookups = slept_on_lock = pass_reads = fail_reads = 0;
    mount[0].m_dev = 0;
    for (int index = 1; index < 8; index++) {
        inodes[index].i_number = index;
        inodes[index].i_mode = IFREG | 0755;
        inodes[index].i_size = DEV_BSIZE;
        inodes[index].i_count = 1;
        inodes[index].i_fs = &mount[0].m_filsys;
    }
    allproc = &proc[0];
    for (int index = 0; index < 8; index++) {
        proc[index].p_stat = SRUN;
        proc[index].p_flag = SLOAD;
        proc[index].p_nxt = index < 7 ? &proc[index + 1] : NULL;
        proc[index].p_addr = index + 1;
        if (index >= 2)
            proc[index].p_stat = SZOMB;
    }
    proc[0].p_flag = SLOAD | SSYS;
    u.u_procp = &proc[1];
}

/* Claim: a script that names itself hangs the process or the system. */
static void
script_case(const char *first, const char *second)
{
    static char path[] = "/a";
    char *arguments[3] = { path, NULL, NULL };

    reset();
    bcopy(first, content[1], strlen(first));
    if (second != NULL)
        bcopy(second, content[2], strlen(second));
    u.u_arg[0] = (int)(size_t)arguments[0];
    u.u_arg[1] = u.u_arg[2] = 0;
    execve();
}

static void
script_claims(void)
{
    static const char *const self[] = { "#!/a\n", "#!/link-to-a\n" };

    for (unsigned int index = 0; index < 2; index++) {
        script_case(self[index], NULL);
        CHECK(slept_on_lock == 0,
        "a self-naming script sleeps on nothing");
        CHECK(lookups == 2,
        "a script gets one interpreter level");
        HK_CHECK(u.u_error == ENOEXEC);
        HK_CHECK((inodes[1].i_flag & ILOCKED) == 0 && inodes[1].i_count == 1);
    }
    script_case("#!/b\n", "#!/a\n");
    CHECK(slept_on_lock == 0,
        "a script cycle sleeps on nothing");
    CHECK(lookups == 2,
        "a script cycle gets one interpreter level");
    HK_CHECK(u.u_error == ENOEXEC);
    HK_CHECK((inodes[2].i_flag & ILOCKED) == 0 && inodes[2].i_count == 1);
}

/*
 * Claim: a process writing /dev/audio stays in core. The writer has four
 * seconds of samples; a second process is swapped out and runnable.
 */
static void
audio_claim(void)
{
    static struct uio uio;

    reset();
    writer = &proc[1];
    writer->p_time = 5;
    proc[2].p_stat = SRUN;
    proc[2].p_flag = 0;
    proc[2].p_time = 5;
    while (pcm_space(&pcm) != 0)
        pcm_put(&pcm, 0);
    uio.uio_resid = 4 * PCM_RATE;
    uio.uio_rw = UIO_WRITE;
    writing = 1;
    if (__builtin_setjmp(write_exit) == 0)
        HK_CHECK(pcmwrite(0, &uio, 0) == 0);
    hk_note("  audio writer: swapouts %d, waiting process swapins %d, after %d naps",
        swapouts[1], swapins[2], naps);
    CHECK(swapouts[1] == 1 && swapins[2] == 1 && naps == 1,
        "sched swaps a napping audio writer out");
}

/* Seconds the last swapped_in_at_nice() candidate spent out of core. */
static int waited;

static int
swapped_in_at_nice(int nice)
{
    reset();
    setrq(&proc[1]);
    proc[1].p_time = 0;
    proc[2].p_stat = SRUN;
    proc[2].p_flag = 0;
    proc[2].p_nice = nice;
    for (waited = 0; waited < 300 && swapins[2] == 0; waited++) {
        schedcpu(NULL);
        run_swapper();
    }
    return swapins[2];
}

/* One pass of sched() over a candidate that has been out for the given time. */
static int
swapped_in_after(int nice, int seconds_out)
{
    reset();
    setrq(&proc[1]);
    proc[1].p_time = 5;
    proc[2].p_stat = SRUN;
    proc[2].p_flag = 0;
    proc[2].p_nice = nice;
    proc[2].p_time = seconds_out;
    run_swapper();
    return swapins[2];
}

/*
 * sched() ranks by p_time - 8 * p_nice and wants 2 of that rank, or a p_time
 * at the 127 schedcpu() stops at, before a runnable resident gives way.
 */
static void
nice_claim(void)
{
    int resident[2] = { 0, 0 };

    reset();
    proc[2].p_nice = -20;
    CHECK(setpri(&proc[2]) < PUSER,
        "a p_nice -20 process has a priority below PUSER");

    reset();
    setrq(&proc[1]);
    proc[1].p_time = 5;
    for (int slot = 2; slot <= 3; slot++) {
        proc[slot].p_stat = SRUN;
        proc[slot].p_flag = 0;
    }
    proc[2].p_time = 10;
    proc[3].p_time = 20;
    proc[3].p_nice = 4;
    run_swapper();
    CHECK(swapins[2] == 1 && swapins[3] == 0,
        "the lower p_nice of two swapped-out candidates comes in");

    /* Two runnable processes share one window for 1000 s. */
    reset();
    setrq(&proc[1]);
    proc[2].p_stat = SRUN;
    proc[2].p_flag = 0;
    proc[2].p_nice = 4;
    for (int second = 0; second < 1000; second++) {
        schedcpu(NULL);
        run_swapper();
        resident[0] += (proc[1].p_flag & SLOAD) != 0;
        resident[1] += (proc[2].p_flag & SLOAD) != 0;
    }
    hk_note("  resident seconds: p_nice 0 %d, p_nice 4 %d",
        resident[0], resident[1]);
    CHECK(resident[1] > 0 && resident[1] * 8 < resident[0],
        "a p_nice 4 process keeps its smaller share of the window");

    HK_CHECK(swapped_in_at_nice(0) == 1);
    HK_CHECK(swapped_in_at_nice(15) == 1 && waited == 122);
    CHECK(swapped_in_at_nice(16) == 1 && waited == 127,
        "a p_nice 16 process comes in once p_time saturates");
    CHECK(swapped_in_at_nice(20) == 1 && waited == 127,
        "a p_nice 20 process comes in once p_time saturates");
    CHECK(swapped_in_after(20, 126) == 0,
        "a p_nice 20 process stays out before p_time saturates");
    CHECK(swapped_in_after(0, 1) == 0,
        "a process out for less than 2 s stays out");
    CHECK(swapped_in_after(0, 2) == 1,
        "a process out for 2 s is swapped in");
    /* The boundary: an interruptible sleeper gives up the window. */
    reset();
    proc[1].p_stat = SSLEEP;
    proc[1].p_flag |= P_SINTR;
    proc[2].p_stat = SRUN;
    proc[2].p_flag = 0;
    proc[2].p_nice = 20;
    run_swapper();
    HK_CHECK(swapins[2] == 1);
}

/* A failed text read leaves the next restore able to read (W45). */
static void
restore_process(int slot, int nice)
{
    proc[slot].p_stat = SRUN;
    proc[slot].p_flag = 0;
    proc[slot].p_nice = nice;
    proc[slot].p_time = 20;
    proc[slot].p_tip = &inodes[slot];
}

static void
restore_claim(void)
{
    int first, unslept, slept;

    reset();
    restore_process(2, 0);
    restore_process(3, 0);
    u.u_procp = &proc[0];
    fail_reads = 1;
    first = exec_text_restore(&proc[2], __user_data_start, 16);
    unslept = exec_text_restore(&proc[3], __user_data_start, 16);
    /* proc 0 sleeps, is woken and returns from sleep(). */
    resume_swapper = 1;
    sleep((caddr_t)&lbolt, PSWP);
    slept = exec_text_restore(&proc[3], __user_data_start, 16);
    HK_CHECK(first == -1);
    CHECK(unslept == 0,
        "a restore after a failed restore succeeds with no sleep between");
    CHECK(slept == 0,
        "a restore after a sleep of proc 0 succeeds");
    /* The header read succeeds and the read of the text body fails. */
    pass_reads = 1;
    fail_reads = 1;
    CHECK(exec_text_restore(&proc[2], __user_data_start, 16) == -1,
        "a failed read of the text body fails the restore");

    /*
     * The same through sched(): proc 2 comes in, its read fails, and it
     * goes straight out for proc 3 because its p_nice satisfies the time
     * in core. No sleep separates the two restores.
     */
    for (int nice = 0; nice <= 1; nice++) {
        reset();
        proc[1].p_stat = SZOMB;
        restore_process(2, nice);
        restore_process(3, 0);
        proc[2].p_time = 30;
        fail_reads = 1;
        run_swapper();
        if (nice == 0) {
            /* proc 2 stays a second, so sched() sleeps first. */
            schedcpu(NULL);
            run_swapper();
        }
        HK_CHECK(swapins[2] == 1 && (proc[2].p_sig & sigmask(SIGKILL)) != 0);
        HK_CHECK(swapins[3] == 1);
        if (nice == 0)
            CHECK((proc[3].p_sig & sigmask(SIGKILL)) == 0,
                "a restore after a sleep of sched succeeds");
        else
            CHECK((proc[3].p_sig & sigmask(SIGKILL)) == 0,
                "sched spares a second process whose text read was good");
    }
}

/* Claim (W47): the text release inverts the order of two inode locks. */
static void
release_claim(void)
{
    reset();
    proc[1].p_tip = &inodes[1];
    proc[2].p_stat = SRUN;
    proc[2].p_tip = &inodes[2];
    /* Each process holds the inode of the image it is about to run. */
    inodes[2].i_flag |= ILOCKED;
    inodes[1].i_flag |= ILOCKED;
    first_wait = second_wait = NULL;
    lock_cycle = 1;
    if (__builtin_setjmp(deadlock_exit) == 0)
        exec_text_release(&proc[1], &inodes[2]);
    CHECK(first_wait == &inodes[1] && second_wait == &inodes[2] &&
        proc[1].p_stat == SSLEEP && proc[2].p_stat == SSLEEP,
        "two cross execs that both hold the new image sleep on each other");
}

/*
 * Claim: moving the audio, keyboard and sysctl sleeps changes wakeup order.
 * The waiters sleep, are all woken in one order and are then dispatched.
 */
static void
order_claim(void)
{
    enum { AUDIO = 1, KEYBOARD, SYSCTL, DISK, FREELIST, WAITERS };
    static const char *const label[WAITERS] = {
        "", "audio", "keyboard", "sysctl", "buffer", "free-list",
    };
    static int channel[WAITERS];
    int order[WAITERS - 1], position[WAITERS], interrupt[WAITERS];

    reset();
    for (int index = 1; index < WAITERS; index++) {
        proc[index].p_stat = SRUN;
        u.u_procp = &proc[index];
        switch (index) {
        case AUDIO:
            pcm_nap();
            break;
        case KEYBOARD:
            sleep((caddr_t)&channel[index], KBD_SLEEP_PRI);
            break;
        case SYSCTL:
            sleep((caddr_t)&channel[index], SYSCTL_SLEEP_PRI);
            break;
        case DISK:
            sleep((caddr_t)&channel[index], PRIBIO);
            break;
        default:
            sleep((caddr_t)&channel[index], PRIBIO + 1);
            break;
        }
        interrupt[index] = interruptible_sleep;
    }
    endtsleep((caddr_t)&proc[AUDIO]);
    for (int index = KEYBOARD; index < WAITERS; index++)
        wakeup((caddr_t)&channel[index]);
    u.u_procp = &proc[0];
    for (int turn = 0; turn < WAITERS - 1; turn++) {
        if (__builtin_setjmp(dispatch_exit) == 0)
            kernel_swtch();
        order[turn] = (int)dispatched - 1;
        position[order[turn]] = turn;
    }
    hk_note("  dispatch order: %s %s %s %s %s", label[order[0]],
        label[order[1]], label[order[2]], label[order[3]], label[order[4]]);
    for (int index = 1; index < WAITERS; index++)
        HK_CHECK(!interrupt[index]);
    CHECK(position[AUDIO] < position[FREELIST],
        "the audio writer is dispatched before a buffer free-list waiter");
    CHECK(position[KEYBOARD] < position[FREELIST],
        "the keyboard caller is dispatched before a buffer free-list waiter");
    CHECK(proc[SYSCTL].p_pri == proc[FREELIST].p_pri,
        "the sysctl caller shares the free-list priority");
    reset();
    sleep((caddr_t)&channel[0], PZERO + 1);
    HK_CHECK(interruptible_sleep);
    reset();
    sleep((caddr_t)&channel[0], PRIUBA);
    HK_CHECK(!interruptible_sleep);
}

int
main(void)
{
    script_claims();
    audio_claim();
    nice_claim();
    restore_claim();
    release_claim();
    order_claim();
    return hk_verdict("hang and scheduling claims");
}
