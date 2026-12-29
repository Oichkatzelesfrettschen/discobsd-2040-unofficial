/*
 * Production clock, rwip, syncip and sync paths with deterministic I/O
 * failures.
 */
#include "hostkern.h"
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/kernel.h>
#include <sys/systm.h>
#include <sys/inode.h>
#include <sys/fs.h>
#include <sys/mount.h>
#include <sys/buf.h>
#include <sys/uio.h>
#include <sys/conf.h>
#include <sys/storage_stats.h>

struct user u;
/* What rwip() of sys_inode.c asks of the port before a block device write. */
int securelevel;
dev_t swapdev;
/* Only character device zero maps to a block device in this fixture. */
dev_t chrtoblk(dev_t dev) { return dev == 0 ? makedev(1, 0) : NODEV; }
int blkoverlap(dev_t a, dev_t b) { return a == b; }
struct timeval time;
int hz = 100, usechz = 10000, lbolt, adjdelta;
long itimer_deadline_seconds = LONG_MAX;
struct itimer_clock itimer_clock;
struct mount mount[NMOUNT];
struct inode inode[NINODE];
struct buf buf[NBUF];
static unsigned raw_writes;
static int raw_write(dev_t dev, struct uio *io, int flags)
{
    (void)dev; (void)io; (void)flags;
    raw_writes++;
    return 0;
}
const struct cdevsw cdevsw[1] = {{ .d_write = raw_write }};
static struct inode node;
static char data[sizeof(struct fs) + DEV_BSIZE];
static unsigned writes, delayed, asynchronous, flushes, updates, device_syncs;
static int write_error, flush_error, update_error, mount_error;
static int copyout_error;
static unsigned mount_flushes;
static dev_t device_sync_device;
static int device_sync_error;
/* Delayed buffers bflush() would find, and the block superblock writes use. */
static unsigned dirty_buffers, superblock_gets;
/* iupdat()'s wait argument: syncip() waits, syncinodes() delays. */
static int expected_wait = 1;

void gate_sync(void);

int copyin(const caddr_t src, caddr_t dst, u_int n)
{ bcopy(src, dst, n); return 0; }
int copyout(const caddr_t src, caddr_t dst, u_int n)
{
    if (copyout_error)
        return copyout_error;
    bcopy(src, dst, n);
    return 0;
}
/*
 * The I/O correctness gate links the complete ufs_syscalls2.c translation
 * unit because the tested utimes() path shares that owner.  Resolve the
 * descriptor-only futimes() dependencies explicitly; reaching any stub means
 * the gate entered a syscall outside its declared time-I/O surface.
 */
struct inode *
getinode(int descriptor)
{
    (void)descriptor;
    HK_CHECK(0);
    return NULL;
}

void
ilock(struct inode *ip)
{
    (void)ip;
    HK_CHECK(0);
}

void
iunlock(struct inode *ip)
{
    (void)ip;
    HK_CHECK(0);
}

int
ufs_setattr(struct inode *ip, struct vattr *attributes)
{
    (void)ip;
    (void)attributes;
    HK_CHECK(0);
    return EINVAL;
}

int suser(void) { return 1; }
void psignal(struct proc *p, int signal) { (void)p; (void)signal; }
void sleep(caddr_t chan, int priority) { (void)chan; (void)priority; }
void itrunc(struct inode *ip, off_t size, int flags)
{ (void)ip; (void)size; (void)flags; }
daddr_t bmap(struct inode *ip, daddr_t block, int rw, int flags)
{ (void)ip; (void)block; (void)rw; (void)flags; return 12; }
struct buf *getblk(dev_t dev, daddr_t block)
{ (void)dev; if (block == SUPERB) superblock_gets++; return &buf[0]; }
struct buf *bread(dev_t dev, daddr_t block) { return getblk(dev, block); }
struct buf *breada(dev_t dev, daddr_t block, daddr_t next)
{ (void)next; return getblk(dev, block); }
struct buf *geteblk(void) { return &buf[0]; }
void brelse(struct buf *bp) { (void)bp; }
int bwrite(struct buf *bp) { if (bp->b_flags & B_ASYNC) asynchronous++; else writes++; return write_error; }
void bdwrite(struct buf *bp) { (void)bp; delayed++; }
int bflush(dev_t dev)
{ (void)dev; mount_flushes++; writes += dirty_buffers; dirty_buffers = 0; return mount_error; }
/*
 * The release irele() performs for a reference syncinodes() took: the inode
 * keeps another reference, so the last-close path is out of reach and the
 * production ITIMES() folds any IUPD|IACC|ICHG left by a failed update into
 * IMOD, which keeps the inode eligible for the next sync().
 */
void iput(struct inode *ip)
{
    if (ip < inode || ip >= inode + NINODE)
        return;
    HK_CHECK(ip->i_count > 1);
    ip->i_flag &= ~ILOCKED;
    ITIMES(ip, &time, &time);
    ip->i_count--;
}
void inode_hold(struct inode *ip) { ip->i_flag |= ILOCKED; }
int blkflush(dev_t dev, daddr_t block)
{ (void)dev; (void)block; flushes++; return flush_error; }
int bdevsync(dev_t dev)
{
    device_syncs++;
    device_sync_device = dev;
    return device_sync_error;
}
/* A driver without DIOCCHECKPOINT: ufs_sync()'s request returns at once. */
static int
no_checkpoint_ioctl(dev_t dev, u_int cmd, caddr_t addr, int flag)
{
    (void)dev; (void)cmd; (void)addr; (void)flag;
    return EINVAL;
}
const struct bdevsw bdevsw[] = {
    { 0, 0, 0, 0, no_checkpoint_ioctl, 0 },
};
/*
 * Like the production iupdat(), a failure leaves the dirty flags set, and a
 * delayed update leaves the inode block for bflush() to write.
 */
int iupdat(struct inode *ip, struct timeval *at, struct timeval *mt, int wait)
{
    (void)at; (void)mt; HK_CHECK(wait == expected_wait); updates++;
    if (update_error)
        return update_error;
    if (!wait && (ip->i_flag & (IUPD|IACC|ICHG|IMOD)))
        dirty_buffers++;
    ip->i_flag &= ~(IUPD|IACC|ICHG|IMOD);
    return 0;
}
int uiomove(caddr_t cp, u_int n, struct uio *io)
{ (void)cp; io->uio_resid -= n; io->uio_offset += n; return 0; }

static void clock_cases(void)
{
    static const long values[] = { -32769, -32768, 0, 32767, 32768 };
    struct { struct timeval *delta, *old; } *args = (void *)u.u_arg;
    struct {
        u_int which;
        struct itimerval *value;
        struct itimerval *old_value;
    } *timer_args = (void *)u.u_arg;
    struct proc process = {0};
    struct timeval delta, old;
    struct itimerval timer, old_timer;
    unsigned i;

    for (i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        time.tv_sec = 100000; time.tv_usec = 0; lbolt = 0;
        adjdelta = 7; u.u_error = 0;
        delta.tv_sec = values[i] / hz;
        delta.tv_usec = (values[i] % hz) * usechz;
        args->delta = &delta; args->old = &old;
        adjtime();
        HK_CHECK(u.u_error == 0);
        if (values[i] >= -32768 && values[i] <= 32767) {
            HK_CHECK(adjdelta == values[i]);
            HK_CHECK(time.tv_sec == 100000);
            HK_CHECK(old.tv_sec == 0 && old.tv_usec == 70000);
        } else {
            HK_CHECK(adjdelta == 0);
            HK_CHECK(lbolt >= 0 && lbolt < hz);
            HK_CHECK((time.tv_sec - 100000) * hz + lbolt == values[i]);
        }
        HK_CHECK(hk_ipl == 0);
    }
    /*
     * The clock is an unsigned 32-bit count: a step may land anywhere in
     * 0..4294967295 and no further.
     */
    time.tv_sec = 2147483647L; lbolt = 0; adjdelta = 9;
    delta.tv_sec = 2147483647L; delta.tv_usec = 0;
    args->delta = &delta; args->old = 0; u.u_error = 0;
    adjtime();
    HK_CHECK(u.u_error == 0);
    HK_CHECK((unsigned long)time.tv_sec == 4294967294UL && adjdelta == 0);
    adjdelta = 9;
    delta.tv_sec = 400; u.u_error = 0;
    adjtime();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK((unsigned long)time.tv_sec == 4294967294UL && adjdelta == 9);
    time.tv_sec = 100; lbolt = 0;
    delta.tv_sec = -400; u.u_error = 0;
    adjtime();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(time.tv_sec == 100 && adjdelta == 9);
    HK_CHECK(hk_ipl == 0);

    /*
     * adjtime() works in 32 bits; the reference below takes the same delta
     * through 64-bit tick arithmetic. The two agree wherever hz * usechz is
     * one second, over deltas that reach both ends of each field.
     */
    HK_CHECK((long)hz * usechz == 1000000L);
    {
        static const long seconds[] = {
            -2147483647L - 1, -2147483647L, -32770, -32769, -32768, -329,
            -328, -327, -2, -1, 0, 1, 2, 326, 327, 328, 32767, 32768, 32769,
            2147483646L, 2147483647L
        };
        static const long micros[] = {
            -2147483647L - 1, -2147483647L, -1000001, -1000000, -999999,
            -10001, -10000, -9999, -1, 0, 1, 9999, 10000, 10001, 999999,
            1000000, 1000001, 2147483646L, 2147483647L
        };
        static const int bolts[] = { 0, 1, 50, 99 };
        unsigned a, b, c;

        for (a = 0; a < sizeof(seconds) / sizeof(seconds[0]); a++)
        for (b = 0; b < sizeof(micros) / sizeof(micros[0]); b++)
        for (c = 0; c < sizeof(bolts) / sizeof(bolts[0]); c++) {
            long long total = (long long)seconds[a] * hz + micros[b] / usechz;
            long long whole, part;

            time.tv_sec = 100000; time.tv_usec = 0;
            lbolt = bolts[c] % hz; adjdelta = 7; u.u_error = 0;
            delta.tv_sec = seconds[a]; delta.tv_usec = micros[b];
            args->delta = &delta; args->old = 0;
            adjtime();
            HK_CHECK(hk_ipl == 0);
            if (total >= -32768 && total <= 32767) {
                HK_CHECK(u.u_error == 0 && adjdelta == total);
                HK_CHECK(time.tv_sec == 100000 && lbolt == bolts[c] % hz);
                continue;
            }
            part = bolts[c] % hz + micros[b] / usechz;
            whole = 100000 + (long long)seconds[a] + part / hz;
            part %= hz;
            if (part < 0) {
                part += hz;
                whole--;
            }
            if (whole < 0 || whole > 0xffffffffLL) {
                HK_CHECK(u.u_error == EINVAL && adjdelta == 7);
                HK_CHECK(time.tv_sec == 100000);
                continue;
            }
            HK_CHECK(u.u_error == 0 && adjdelta == 0);
            HK_CHECK(time.tv_sec == whole && lbolt == part);
            HK_CHECK(time.tv_usec == part * usechz);
        }
    }

    u.u_procp = &process;
    process.p_realtimer.it_value = 11;
    process.p_realtimer.it_interval = 13;
    process.p_realtick = 5;
    process.p_realitick = 7;
    timer_args->which = ITIMER_REAL;
    timer_args->value = &timer;
    timer_args->old_value = NULL;

    timer = (struct itimerval){0};
    timer.it_value.tv_sec = 2;
    timer.it_value.tv_usec = 1;
    timer.it_interval.tv_sec = 3;
    timer.it_interval.tv_usec = 1;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == 0);
    /* One microsecond rounds up to one 10 ms tick: 2 s + 1 tick. */
    HK_CHECK(process.p_realtimer.it_value == 2 && process.p_realtick == 1);
    HK_CHECK(process.p_realtimer.it_interval == 3 && process.p_realitick == 1);
    HK_CHECK(itimer_deadline_seconds == 2 && itimer_clock.deadline_ticks == 1);

    timer = (struct itimerval){0};
    timer.it_value.tv_sec = -1;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(process.p_realtimer.it_value == 2 && process.p_realtick == 1);
    HK_CHECK(process.p_realtimer.it_interval == 3 && process.p_realitick == 1);

    timer = (struct itimerval){0};
    timer.it_interval.tv_usec = 1000000;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(process.p_realtimer.it_value == 2 && process.p_realtick == 1);
    HK_CHECK(process.p_realtimer.it_interval == 3 && process.p_realitick == 1);

    /*
     * The largest tv_sec of the kernel layout is accepted and clamped to
     * what a tick count in a long holds; 2^31 and above is a negative
     * userland value and is refused with the timer left as it was.
     */
    timer = (struct itimerval){0};
    timer.it_value.tv_sec = 0x7fffffffL;
    timer_args->which = ITIMER_VIRTUAL;
    u.u_timer[ITIMER_VIRTUAL - 1].it_value = 17;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == 0);
    HK_CHECK(u.u_timer[ITIMER_VIRTUAL - 1].it_value ==
        (0x7fffffffL < LONG_MAX / hz ? 0x7fffffffL : LONG_MAX / hz) * hz);

    timer = (struct itimerval){0};
    timer.it_value.tv_sec = 0x7fffffffL + 1;
    u.u_timer[ITIMER_VIRTUAL - 1].it_value = 17;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(u.u_timer[ITIMER_VIRTUAL - 1].it_value == 17);

    timer = (struct itimerval){0};
    timer.it_interval.tv_sec = 0x7fffffffL + 1;
    u.u_timer[ITIMER_VIRTUAL - 1].it_interval = 19;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(u.u_timer[ITIMER_VIRTUAL - 1].it_interval == 19);

    timer_args->which = ITIMER_PROF + 1;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EINVAL);
    HK_CHECK(process.p_realtimer.it_value == 2 && process.p_realtick == 1);
    HK_CHECK(hk_ipl == 0);

    timer = (struct itimerval){0};
    timer.it_value.tv_sec = 23;
    old_timer = (struct itimerval){0};
    timer_args->which = ITIMER_REAL;
    timer_args->value = &timer;
    timer_args->old_value = &old_timer;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == 0);
    HK_CHECK(old_timer.it_value.tv_sec == 2 && old_timer.it_value.tv_usec == 10000);
    HK_CHECK(old_timer.it_interval.tv_sec == 3 &&
        old_timer.it_interval.tv_usec == 10000);
    HK_CHECK(process.p_realtimer.it_value == 23 && process.p_realtick == 0);
    HK_CHECK(process.p_realtimer.it_interval == 0 && process.p_realitick == 0);
    HK_CHECK(itimer_deadline_seconds == 2 && itimer_clock.deadline_ticks == 1);

    timer.it_value.tv_sec = 29;
    timer_args->which = ITIMER_REAL;
    timer_args->old_value = &old_timer;
    copyout_error = EFAULT;
    u.u_error = 0;
    setitimer();
    HK_CHECK(u.u_error == EFAULT);
    HK_CHECK(process.p_realtimer.it_value == 23 && process.p_realtick == 0);
    HK_CHECK(process.p_realtimer.it_interval == 0 && process.p_realitick == 0);
    copyout_error = 0;
    timer_args->old_value = NULL;
}

static int write_case(int kind, int mount_flags, int flags, unsigned count)
{
    struct uio io = {0};
    u = (struct user){0}; node = (struct inode){0};
    mount[0] = (struct mount){0}; buf[0] = (struct buf){0};
    writes = delayed = asynchronous = flushes = updates = mount_flushes = 0;
    node.i_mode = kind | 0600; node.i_size = DEV_BSIZE;
    node.i_fs = &mount[0].m_filsys; node.i_dev = 1;
    mount[0].m_filsys.fs_flags = mount_flags;
    u.u_rlimit[RLIMIT_FSIZE].rlim_cur = 100000;
    buf[0].b_addr = data;
    io.uio_rw = UIO_WRITE; io.uio_resid = count;
    return rwip(&node, &io, flags);
}

static void io_cases(void)
{
    unsigned i;
    int mounts[] = { 0, MNT_ASYNC, MNT_SYNCHRONOUS };
    for (i = 0; i < sizeof(mounts) / sizeof(mounts[0]); i++) {
        write_error = flush_error = update_error = 0;
        HK_CHECK(write_case(IFREG, mounts[i], IO_SYNC, 17) == 0);
        HK_CHECK(writes == 1 && delayed == 0 && asynchronous == 0);
        HK_CHECK(flushes == 1 && updates == 1 && mount_flushes == 1);
        HK_CHECK(write_case(IFREG, mounts[i], IO_SYNC, DEV_BSIZE) == 0);
        HK_CHECK(writes == 1 && flushes == 1 && updates == 1);
    }
    HK_CHECK(write_case(IFREG, 0, 0, 17) == 0);
    HK_CHECK(delayed == 1 && writes == 0 && updates == 0);
    HK_CHECK(write_case(IFREG, 0, 0, DEV_BSIZE) == 0);
    HK_CHECK(asynchronous == 1 && writes == 0);
    HK_CHECK(write_case(IFDIR, 0, 0, 17) == 0);
    HK_CHECK(writes == 1 && updates == 1);
    HK_CHECK(write_case(IFDIR, MNT_ASYNC, 0, 17) == 0);
    HK_CHECK(delayed == 1 && updates == 0);
    HK_CHECK(write_case(IFDIR, MNT_ASYNC, IO_SYNC, 17) == 0);
    HK_CHECK(writes == 1 && updates == 1);
    write_error = EIO;
    HK_CHECK(write_case(IFREG, 0, IO_SYNC, DEV_BSIZE * 2) == EIO);
    HK_CHECK(writes == 1 && flushes == 0 && updates == 0);
    write_error = 0; flush_error = EIO;
    HK_CHECK(write_case(IFREG, 0, IO_SYNC, 17) == EIO);
    HK_CHECK(writes == 1 && updates == 0);
    flush_error = 0; update_error = EIO;
    HK_CHECK(write_case(IFREG, 0, IO_SYNC, 17) == EIO);
    HK_CHECK(updates == 1);
    update_error = 0; mount_error = EIO;
    HK_CHECK(write_case(IFREG, 0, IO_SYNC, 17) == EIO);
    HK_CHECK(mount_flushes == 1);

    securelevel = 1;
    swapdev = makedev(1, 0);
    HK_CHECK(write_case(IFCHR, 0, 0, 17) == EPERM);
    HK_CHECK(raw_writes == 0);
    swapdev = makedev(1, 1);
    HK_CHECK(write_case(IFCHR, 0, 0, 17) == 0 && raw_writes == 1);
    securelevel = 0;
    swapdev = makedev(1, 0);
    HK_CHECK(write_case(IFCHR, 0, 0, 17) == 0 && raw_writes == 2);
    swapdev = NODEV;

    node = (struct inode){0};
    device_syncs = flushes = updates = 0;
    device_sync_device = NODEV;
    device_sync_error = 0;
    node.i_mode = IFBLK | 0600;
    node.i_rdev = 7;
    HK_CHECK(syncip(&node) == 0);
    HK_CHECK(device_syncs == 1 && device_sync_device == node.i_rdev);
    HK_CHECK(flushes == 0 && updates == 1);

    device_sync_error = EIO;
    HK_CHECK(syncip(&node) == EIO);
    HK_CHECK(device_syncs == 2 && updates == 1);
    device_sync_error = 0;
}

/*
 * sync() over a mount whose superblock is clean. An overwrite of an
 * allocated block leaves fs_fmod clear while it dirties a data buffer and
 * the inode, so dirty_buffers and inode[3] stand for that state.
 */
static void sync_setup(unsigned dirty_data, int dirty_inode)
{
    unsigned i;

    u = (struct user){0}; mount[0] = (struct mount){0}; buf[0] = (struct buf){0};
    for (i = 0; i < NINODE; i++)
        inode[i] = (struct inode){0};
    writes = delayed = asynchronous = flushes = updates = mount_flushes = 0;
    superblock_gets = 0;
    write_error = flush_error = update_error = mount_error = 0;
    expected_wait = 0;
    buf[0].b_addr = data;
    mount[0].m_inodp = &node; mount[0].m_dev = 1;
    dirty_buffers = dirty_data;
    inode[3].i_fs = &mount[0].m_filsys; inode[3].i_dev = 1;
    inode[3].i_count = 1;
    inode[3].i_flag = dirty_inode ? IUPD | ICHG : 0;
}

static void sync_cases(void)
{
    struct fs *fs = &mount[0].m_filsys;
    unsigned data_dirty;
    int inode_dirty;

    /* Neither, data, metadata, both: all eligible state is written. */
    for (data_dirty = 0; data_dirty <= 1; data_dirty++)
        for (inode_dirty = 0; inode_dirty <= 1; inode_dirty++) {
            sync_setup(data_dirty, inode_dirty);
            gate_sync();
            HK_CHECK(updates == (unsigned)inode_dirty);
            HK_CHECK(writes == data_dirty + (unsigned)inode_dirty);
            HK_CHECK(dirty_buffers == 0 && inode[3].i_flag == 0);
            HK_CHECK(inode[3].i_count == 1);
            HK_CHECK(superblock_gets == 0 && fs->fs_fmod == 0);
        }

    /* A modified superblock is still written, and only then. */
    sync_setup(0, 0); fs->fs_fmod = 1;
    gate_sync();
    HK_CHECK(superblock_gets == 1 && writes == 1 && fs->fs_fmod == 0);

    /* A locked inode is skipped, stays dirty and is written next time. */
    sync_setup(0, 1); inode[3].i_flag |= ILOCKED;
    gate_sync();
    HK_CHECK(updates == 0 && writes == 0);
    HK_CHECK(inode[3].i_flag == (ILOCKED | IUPD | ICHG));
    inode[3].i_flag &= ~ILOCKED;
    gate_sync();
    HK_CHECK(updates == 1 && writes == 1 && inode[3].i_flag == 0);

    /* Locked superblock lists pass the mount over with its state kept. */
    sync_setup(1, 1); fs->fs_ilock = 1;
    gate_sync();
    HK_CHECK(mount_flushes == 0 && updates == 0 && writes == 0);
    HK_CHECK(dirty_buffers == 1 && inode[3].i_flag == (IUPD | ICHG));
    fs->fs_ilock = 0; fs->fs_flock = 1;
    gate_sync();
    HK_CHECK(mount_flushes == 0 && dirty_buffers == 1);
    fs->fs_flock = 0;
    gate_sync();
    HK_CHECK(writes == 2 && dirty_buffers == 0 && inode[3].i_flag == 0);

    /*
     * A failed inode update stays dirty: the release folds its flags into
     * IMOD and stamps the times. The buffers are flushed anyway, the
     * superblock waits, and the next call retries the inode.
     */
    sync_setup(1, 1); fs->fs_fmod = 1; update_error = EIO;
    time.tv_sec = 4242;
    gate_sync();
    HK_CHECK(updates == 1 && mount_flushes == 1 && writes == 1);
    HK_CHECK(inode[3].i_flag == IMOD && inode[3].i_count == 1);
    HK_CHECK(inode[3].i_mtime == 4242 && inode[3].i_ctime == 4242);
    HK_CHECK(superblock_gets == 0 && fs->fs_fmod == 1);
    update_error = 0;
    gate_sync();
    HK_CHECK(updates == 2 && writes == 3 && superblock_gets == 1);
    HK_CHECK(inode[3].i_flag == 0 && fs->fs_fmod == 0);

    /* A latched write error survives the call that cannot report it. */
    sync_setup(0, 0); mount[0].m_write_error = EIO;
    gate_sync();
    HK_CHECK(mount[0].m_write_error == EIO && writes == 0);

    /* A clean read-only mount writes zero blocks and does not panic. */
    sync_setup(0, 0); mount[0].m_flags = MNT_RDONLY; fs->fs_ronly = 1;
    gate_sync();
    HK_CHECK(writes == 0 && superblock_gets == 0);

    /* The mount's MNT_ASYNC setting is restored after the flush. */
    sync_setup(1, 0); mount[0].m_flags = MNT_ASYNC;
    gate_sync();
    HK_CHECK(writes == 1 && mount[0].m_flags == MNT_ASYNC);

    expected_wait = 1;
}

static void counter_cases(void)
{
    struct storage_stats stats = {0};
    storage_stats_add(&stats, STORAGE_MAP_WRITES, 4);
    HK_CHECK(stats.value[STORAGE_MAP_WRITES] == 4 && !stats.saturated);
    stats.value[STORAGE_MAP_WRITES] = UINT32_MAX - 1;
    storage_stats_add(&stats, STORAGE_MAP_WRITES, 1);
    HK_CHECK(stats.value[STORAGE_MAP_WRITES] == UINT32_MAX && !stats.saturated);
    storage_stats_add(&stats, STORAGE_MAP_WRITES, 1);
    HK_CHECK(stats.value[STORAGE_MAP_WRITES] == UINT32_MAX && stats.saturated);
    HK_CHECK(stats.value[STORAGE_ROOT_WRITES] == 0);
}

int main(void)
{
    clock_cases(); io_cases(); sync_cases(); counter_cases();
    return hk_verdict("time/io/sync/storage");
}
