/*
 * Ownership gate over exact production fork, image and SwapRAM definitions.
 * Compression and storage I/O use deterministic boundary models; the pool and
 * resource-map allocators, and slot metadata are production.
 */
#include "hostkern.h"
#include <sys/param.h>
#ifdef FORK_SWAP_UNALIGNED
/*
 * The unaligned fixture compiles the vm_swap.c arms a port without
 * SWAP_IMAGE_ALIGN takes. The port header defines the macro, so the fixture
 * removes it before sys/systm.h chooses between the swapnext and swapstart
 * declarations and before the extracted definitions choose their arms.
 */
#undef SWAP_IMAGE_ALIGN
#endif
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/map.h>
#include <sys/buf.h>
#include <sys/inode.h>
#include <sys/file.h>
#include <sys/vm.h>
#include <sys/kernel.h>
#include <sys/syslog.h>
#include <sys/capacity.h>
#include <sys/storage_stats.h>
#include <machine/swapram.h>

struct user u;
struct proc proc[NPROC];
/* The tables sched() reads to find the holder of an inode or a buffer. */
struct inode inode[NINODE];
struct buf buf[NBUF];
u_char inode_holder[NINODE], buf_holder[NBUF];
struct proc *freeproc, *allproc, *zombproc;
uint8_t pidhash[PIDHSZ];
struct timeval time;
struct vmrate cnt;
struct forkstat forkstat;
char runin, runout;
#ifdef SWAP_IMAGE_ALIGN
size_t swapnext;
#endif
struct user u0;
char __user_data_start[16], __user_data_end[16];
static struct mapent entries[32];
struct map swapmap[1] = { { entries, entries + 30, "swapmap", 0, 0, 0 } };
static struct inode directory, text_inode;
static struct file descriptor;
static unsigned writes, publications, sleeps, io_waits, wakeups;
static unsigned swap_reads, sched_sleeps, sched_runin_sleeps, sched_spins;
static unsigned sched_wakeups, remrqs, requeues;
static int swap_reads_allowed, sched_sleep_priority, requeued_flags;
static caddr_t sched_sleep_channel, requeued;
static int exchange_begin_expected;
/*
 * Nonzero ends a kernel_sched() call through hk_escape() where it would
 * otherwise panic, so a case reads the outcome before any check records it.
 */
static int sched_escapes;
/*
 * Only the aligned, swap-RAM scheduler scenario reads the extent the
 * in-place exchange began on; other shapes never arm the probe.
 */
#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
#define FORK_SWAP_EXCHANGE_PROBE
static unsigned exchange_begins;
static size_t exchange_begin_block;
#endif
static int child_resume, copy_consumed_reservation;
#ifdef SWAP_IMAGE_ALIGN
static int run_vfork;
#endif
#ifdef SWAPRAM
static unsigned restores, restore_length, signals, expands, swapram_services;
static unsigned expand_lengths[3], expand_destinations[3];
static caddr_t restore_destination;
#endif
static unsigned char media[384 * 1024];
static struct buf exchange_buffer;
static unsigned char parent_bytes[264 * 1024];
static unsigned char u_image[USIZE];
static uint32_t storage_counts[STORAGE_METRIC_COUNT];
static unsigned write_sizes[3], write_blocks[3], write_sources[3];
static caddr_t wake_channels[8];
static unsigned wake_flash_free[8], wake_ram_free[8];

static unsigned int free_total(void);

void
storage_note(enum storage_metric metric, uint32_t amount)
{
    storage_counts[metric] += amount;
}

#ifdef SWAP_IMAGE_ALIGN
void
swap_cursor_publish(size_t cursor)
{
    HK_CHECK(cursor == swapnext);
    publications++;
}
#endif

#ifdef SDSWAP_ENABLED
/*
 * The device model of a removable swap device. Transfer number
 * swap_fail_at, counted from zero over reads and writes, finds the device
 * gone: it moves zero bytes and sets swap_lost as swap_with_buf_result() does,
 * and every later transfer returns at once. swap_ring_io_test holds the
 * production vm_swp.c to that contract.
 */
char swap_removable, swap_lost;
static int swap_fail_at = -1;
static unsigned swap_transfers, unsleeps;
static int lost_vfork_child;
static int signal_to[NPROC];
/*
 * The endtsleep callout tsleep() armed for each slot, set by a case and
 * cleared by untimeout(); the raw key sessions lcdcons_procexit() ended.
 */
static int tsleep_armed[NPROC];
static int keyevs_ended[NPROC], keyevs_pid[NPROC];
/*
 * The fixed device the configuration named (fl1 on the board): the swap
 * device sdswap_fallback() reopens once the lost device's map is empty.
 * fallback_blocks is its size, 0 for a device that cannot take swap.
 */
u_int nswap;
static unsigned fallback_calls;
static size_t fallback_blocks;

size_t
sdswap_fallback(void)
{
    fallback_calls++;
    return fallback_blocks;
}

void
unsleep(struct proc *p)
{
    unsleeps++;
    p->p_wchan = 0;
}

void
endtsleep(caddr_t argument)
{
    (void)argument;
    panic("endtsleep fired");
}

void
untimeout(void (*fun)(caddr_t), caddr_t arg)
{
    if (fun == endtsleep)
        tsleep_armed[(struct proc *)arg - proc] = 0;
}

#ifdef PICOCALC_ENABLED
void
lcdcons_procexit(const struct proc *p)
{
    keyevs_ended[p - proc]++;
    keyevs_pid[p - proc] = p->p_pid;
}
#endif
#endif

void
swap(size_t block, size_t address, int count, int flags)
{
    const unsigned char *source;
    unsigned index;

#ifdef SDSWAP_ENABLED
    if (swap_lost)
        return;
    if (swap_fail_at >= 0 && swap_transfers++ == (unsigned)swap_fail_at) {
        swap_lost = SWAP_LOST_NEW;
        return;
    }
#endif

    if (flags & B_READ) {
        /*
         * Only the scheduler control restores an image; the destination is a
         * logical process address, so a read records itself and moves zero bytes.
         */
        int swapin_read_allowed = swap_reads_allowed;

        HK_CHECK(swapin_read_allowed);
        swap_reads++;
        return;
    }
#ifdef SWAP_IMAGE_ALIGN
    HK_CHECK((flags & B_SWAPIMAGE) != 0);
#else
    HK_CHECK((flags & B_SWAPIMAGE) == 0);
#endif
    HK_CHECK(block * 1024 + count <= sizeof(media));
    /* Production buffer and device waits enter tsleep with this contract. */
    HK_CHECK(u.u_procp->p_stat == SRUN);
    u.u_procp->p_stat = SSLEEP;
    u.u_procp->p_stat = SRUN;
    io_waits++;
    if (writes < 3) {
        write_sizes[writes] = count;
        write_blocks[writes] = block;
        write_sources[writes] = address;
    }
    if (address == u.u_procp->p_addr && count == USIZE) {
        bzero(u_image, sizeof(u_image));
        bcopy(&u, u_image,
            sizeof(u) < sizeof(u_image) ? sizeof(u) : sizeof(u_image));
        source = u_image;
    } else {
        HK_CHECK(address >= 0x20000000);
        HK_CHECK(address - 0x20000000 + count <= sizeof(parent_bytes));
        source = parent_bytes + address - 0x20000000;
    }
    for (index = 0; index < (unsigned)count; index++)
        media[block * 1024 + index] = source[index];
    writes++;
}

int
swap_with_buf_result(struct buf *buffer, size_t block, size_t address,
    int count, int flags)
{
    (void)buffer;
    (void)address;
    (void)count;
    (void)flags;
#ifndef FORK_SWAP_EXCHANGE_PROBE
    (void)block;
#endif
    /*
     * swap_exchange_inplace() copies sectors to window addresses the host
     * does not map. The scheduler scenario that reaches it ends at its first
     * media call, whose block names the extent being exchanged.
     */
    if (sched_escapes)
        hk_escape();
    if (exchange_begin_expected) {
#ifdef FORK_SWAP_EXCHANGE_PROBE
        exchange_begins++;
        exchange_begin_block = block;
#endif
        panic("in-place exchange began");
    }
    panic("unexpected in-place exchange");
    return -1;
}

struct buf *
geteblk(void)
{
    return &exchange_buffer;
}

void
brelse(struct buf *buffer)
{
    HK_CHECK(buffer == &exchange_buffer);
}

void
sleep(caddr_t channel, int priority)
{
    struct proc *child = (struct proc *)channel;

    /*
     * The scheduler sleeps on runin or runout once it runs out of images to swap.
     * The fixture grants the first sched_wakeups sleeps an immediate wakeup,
     * so sched() runs its retry pass, and ends the call under test at the
     * next one, since sched() never returns.
     */
    if (channel == (caddr_t)&runin || channel == (caddr_t)&runout) {
        sched_sleeps++;
        if (channel == (caddr_t)&runin)
            sched_runin_sleeps++;
        sched_sleep_channel = channel;
        sched_sleep_priority = priority;
        if (sched_wakeups > 0) {
            sched_wakeups--;
            return;
        }
        if (sched_escapes)
            hk_escape();
        panic("sched slept");
    }
    HK_CHECK(priority == PSWP + 1);
    HK_CHECK(child == &proc[1]);
#ifdef SDSWAP_ENABLED
    /* The vfork child was retired with the swap device while it ran. */
    if (lost_vfork_child == 1 || lost_vfork_child == 3) {
        child->p_flag &= ~SVFORK;
        child->p_stat = SZOMB;
        child->p_xstat = SIGKILL;
        /* With 3 the swapper has already returned swap to fl1. */
        swap_lost = lost_vfork_child == 1 ? SWAP_LOST_SWEPT : 0;
        sleeps++;
        return;
    }
    /*
     * The vfork child lent the image on to a vfork child of its own, which
     * went with the device, and is exiting: endvfork() wakes this parent
     * with no data or stack to give back, and the device has already been
     * replaced (swap_lost 0 again).
     */
    if (lost_vfork_child == 2) {
        child->p_flag &= ~SVFORK;
        child->p_flag |= SLOAD;
        child->p_dsize = 0;
        child->p_ssize = 0;
        swap_lost = 0;
        sleeps++;
        return;
    }
#endif
    child->p_flag &= ~SVFORK;
    child->p_flag |= SLOAD;
    child->p_daddr = proc[0].p_daddr;
    child->p_saddr = proc[0].p_saddr;
    sleeps++;
}

void sched(void) { panic("boot parent scheduled"); }
void fork_gate_log(int level, char *message, ...)
{
    (void)level; (void)message;
}
int fork_gate_setjmp(label_t *label) { (void)label; return child_resume; }
void ilock(struct inode *inode) { (void)inode; }
void irele(struct inode *inode) { inode->i_count--; }
void iput(struct inode *inode) { inode->i_count--; }
void exec_text_unhold(struct inode *inode) { (void)inode; }

/*
 * swapin boundary: the executable text restore, signal delivery and run-queue
 * insertion record their calls, and the SwapRAM decoder records the
 * destinations swapram_in computed without writing through them. The
 * destinations are logical process addresses truncated to the kernel's
 * 32-bit size_t, never host mappings.
 */
int
exec_text_restore(struct proc *p, caddr_t dst, size_t len)
{
    (void)p;
#ifdef SWAPRAM
    restores++;
    restore_destination = dst;
    restore_length = len;
#else
    (void)dst;
    (void)len;
#endif
    return 0;
}

void
psignal(struct proc *p, int signal)
{
#ifdef SDSWAP_ENABLED
    if (p != NULL)
        signal_to[p - proc] |= 1 << signal;
#endif
    (void)p;
    (void)signal;
#ifdef SWAPRAM
    signals++;
#endif
}

void
setrq(struct proc *p)
{
    requeues++;
    requeued = (caddr_t)p;
    requeued_flags = p->p_flag;
}

void
remrq(struct proc *p)
{
    (void)p;
    remrqs++;
}

#ifdef SWAPRAM
void
swapram_service(void)
{
    swapram_services++;
}
#endif

/*
 * sched() calls spl0() once per pass. The bound turns a pass that fails to
 * sleep or exit into a gate failure instead of a hang.
 */
static int
sched_spl0(void)
{
    if (++sched_spins > 8)
        panic("sched spun");
    return 0;
}

static int
sr_expand(unsigned int off, unsigned int clen, caddr_t dst, unsigned int rlen,
    size_t blk, struct buf *bp)
{
    (void)blk;
    HK_CHECK(bp == NULL);
    HK_CHECK(off + clen <= SWAPRAM_KB * 1024U);
#ifdef SWAPRAM
    if (expands < 3) {
        expand_lengths[expands] = rlen;
        expand_destinations[expands] = (unsigned int)(u_long)dst;
    }
    expands++;
#else
    (void)dst;
#endif
    return rlen;
}

#ifdef SWAP_IMAGE_ALIGN
/* Reservation calls the admission probe has counted as refused. */
static uint32_t
refusal_reasons(void)
{
    return storage_counts[STORAGE_SWAPRAM_REFUSED_CLOSED] +
        storage_counts[STORAGE_SWAPRAM_REFUSED_CODEC] +
        storage_counts[STORAGE_SWAPRAM_REFUSED_ENCODE] +
        storage_counts[STORAGE_SWAPRAM_REFUSED_NOSPACE] +
        storage_counts[STORAGE_SWAPRAM_REFUSED_FRAGMENT];
}

/* The same sum over a saved copy of the counters. */
static uint32_t
reasons_before(const uint32_t *saved)
{
    return saved[STORAGE_SWAPRAM_REFUSED_CLOSED] +
        saved[STORAGE_SWAPRAM_REFUSED_CODEC] +
        saved[STORAGE_SWAPRAM_REFUSED_ENCODE] +
        saved[STORAGE_SWAPRAM_REFUSED_NOSPACE] +
        saved[STORAGE_SWAPRAM_REFUSED_FRAGMENT];
}

/* Completed swap-outs the span histogram has counted for flash. */
static uint32_t
flash_span_total(const uint32_t *counts)
{
    uint32_t total = 0;
    unsigned int bin;

    for (bin = 0; bin < 12; bin++)
        total += counts[STORAGE_SWAPRAM_FLASH_SPAN_01 + bin];
    return total;
}

/*
 * Exact expectations cover the swap-out counters that predate the probe;
 * the probe's own counters take the observed values and are checked by
 * relation where a case needs them.
 */
static void
probe_ignore(uint32_t *expected)
{
    unsigned int metric;

    for (metric = STORAGE_SWAPRAM_ADMISSIONS + 1;
        metric < STORAGE_METRIC_COUNT; metric++)
        expected[metric] = storage_counts[metric];
}
#endif

/*
 * The admission probe scans process bytes through the logical addresses
 * above; an empty range names zero bytes.
 */
static const unsigned char *
fixture_logical_bytes(caddr_t source, size_t length)
{
    unsigned long offset = (unsigned long)(u_long)source - 0x20000000UL;

    if (length == 0)
        return NULL;
    HK_CHECK(offset + length <= sizeof(parent_bytes));
    return parent_bytes + offset;
}

/* Logical process addresses avoid host mappings of the RP2040 RAM window. */
static int
sr_encode(caddr_t source, size_t length, unsigned char *target,
    unsigned int capacity)
{
    unsigned int encoded = (length + 31) / 32, index;

    unsigned int offset = (unsigned int)(u_long)source - 0x20000000;

    if (target != NULL) {
        if (encoded > capacity)
            return -1;
        for (index = 0; index < encoded; index++)
            target[index] = parent_bytes[offset + index * 32];
    }
    return encoded;
}

#define log fork_gate_log
#define setjmp fork_gate_setjmp
#undef spl0
#define spl0() sched_spl0()
#define fork kernel_fork
#define vfork kernel_vfork
/*
 * The kernel's exit(), which newproc() calls for a vfork parent whose lent
 * image went with the swap device; libc owns the name in a host binary. It
 * records the status and leaves through hk_escape(), since exit() does not
 * return.
 */
static int exit_status = -1;
_Noreturn void kernel_exit(int rv);
_Noreturn void
kernel_exit(int rv)
{
    exit_status = rv;
    hk_escape();
}
#define exit kernel_exit
#ifndef FORK_SWAP_FUNCTIONS
#define FORK_SWAP_FUNCTIONS "fork_swap_functions.c"
#endif
#include FORK_SWAP_FUNCTIONS
#undef exit
#undef fork
#undef vfork
#undef log
#undef setjmp
#undef spl0

void
wakeup(caddr_t channel)
{
    if (wakeups < sizeof(wake_channels) / sizeof(wake_channels[0])) {
        wake_channels[wakeups] = channel;
        wake_flash_free[wakeups] = free_total();
        wake_ram_free[wakeups] = swapram_pool_avail(&sr_map);
    }
    wakeups++;
}

static int
same_bytes(const void *left, const void *right, unsigned int length)
{
    const unsigned char *first = left, *second = right;
    unsigned int index;

    for (index = 0; index < length; index++)
        if (first[index] != second[index])
            return 0;
    return 1;
}

static void
reset_fixture(void)
{
    bzero(&u, sizeof(u));
    bzero(proc, sizeof(proc));
    bzero(pidhash, sizeof(pidhash));
    bzero(entries, sizeof(entries));
    bzero(&directory, sizeof(directory));
    bzero(&text_inode, sizeof(text_inode));
    bzero(&descriptor, sizeof(descriptor));
    bzero(&cnt, sizeof(cnt));
    bzero(&forkstat, sizeof(forkstat));
    bzero(storage_counts, sizeof(storage_counts));
    bzero(sr_tab, sizeof(sr_tab));
    bzero(sr_pool, sizeof(sr_pool));
    bzero(sr_seg, sizeof(sr_seg));
    sr_ready = 0;
    sr_pool_init_once();
    sr_admit = sr_codec_owner = swapramdebug = 0;
    allproc = &proc[0];
    allproc->p_prev = &allproc;
    allproc->p_pid = 9;
    allproc->p_stat = SRUN;
    allproc->p_flag = SLOAD;
    allproc->p_daddr = 0x20000000;
    allproc->p_saddr = 0x20027000;
    allproc->p_addr = 0x2003e800;
    allproc->p_dsize = 159744;
    allproc->p_tsize = 8040;
    allproc->p_ssize = 2244;
    allproc->p_tip = &text_inode;
    freeproc = &proc[1];
    freeproc->p_nxt = &proc[2];
    zombproc = NULL;
    pidhash[PIDHASH(9)] = pid_slot(allproc);
    u.u_procp = allproc;
    u.u_cdir = &directory;
    u.u_rdir = &directory;
    u.u_ofile[0] = &descriptor;
    u.u_lastfile = 0;
    directory.i_count = 2;
    text_inode.i_count = 1;
    descriptor.f_count = 1;
    mpid = 100;
#ifdef SWAP_IMAGE_ALIGN
    swapnext = 4;
#endif
    swapmap->m_limit = entries + 30;
    swapmap->m_ring_first = swapmap->m_ring_end = swapmap->m_guard = 0;
#ifdef FORK_SWAP_FULL_MAP
    swapmap->m_limit = entries + 4;
#endif
    bzero(wake_channels, sizeof(wake_channels));
    bzero(wake_flash_free, sizeof(wake_flash_free));
    bzero(wake_ram_free, sizeof(wake_ram_free));
    writes = publications = sleeps = io_waits = wakeups = 0;
    swap_reads = sched_sleeps = sched_runin_sleeps = sched_spins = 0;
    sched_wakeups = remrqs = requeues = 0;
    swap_reads_allowed = sched_sleep_priority = requeued_flags = 0;
    sched_sleep_channel = requeued = NULL;
    exchange_begin_expected = 0;
    sched_escapes = 0;
    bzero(inode, sizeof(inode));
    bzero(buf, sizeof(buf));
    /* NPROC is a slot without a process, so an untouched tag names nobody. */
    for (unsigned int slot = 0; slot < NINODE; slot++)
        inode_holder[slot] = NPROC;
    for (unsigned int slot = 0; slot < NBUF; slot++)
        buf_holder[slot] = NPROC;
#ifdef FORK_SWAP_EXCHANGE_PROBE
    exchange_begins = 0;
    exchange_begin_block = 0;
#endif
#ifdef SWAPRAM
    swapram_services = 0;
#endif
    runin = runout = 0;
    child_resume = copy_consumed_reservation = 0;
#ifdef SDSWAP_ENABLED
    swap_removable = swap_lost = 0;
    swap_fail_at = -1;
    swap_transfers = unsleeps = 0;
    lost_vfork_child = 0;
    exit_status = -1;
    bzero(signal_to, sizeof(signal_to));
    bzero(tsleep_armed, sizeof(tsleep_armed));
    bzero(keyevs_ended, sizeof(keyevs_ended));
    bzero(keyevs_pid, sizeof(keyevs_pid));
#endif
}

#ifdef SWAP_IMAGE_ALIGN
/* Original transcript and its two repeat layouts, as size/address pairs. */
static const unsigned recorded_maps[3][4][2] = {
    { {120, 4}, {4, 144}, {28, 324}, {12, 372} },
    { {60, 24}, {4, 104}, {100, 284}, {0, 0} },
    { {20, 4}, {60, 44}, {4, 124}, {80, 304} }
};

static void
seed_map(unsigned int map_index)
{
    unsigned int index;

    for (index = 0; index < 4; index++) {
        entries[index].m_size = recorded_maps[map_index][index][0];
        entries[index].m_addr = recorded_maps[map_index][index][1];
    }
}

static void
recorded_refusals(void)
{
    struct mapent saved_entries[32];
    struct proc saved_procs[NPROC];
    struct user saved_user;
    uint8_t saved_hash[PIDHSZ];
    struct inode saved_directory, saved_text;
    struct file saved_file;
    struct sr_ent saved_slots[NPROC];
    struct swapram_seg saved_segments[NPROC + 1];
    struct swapram_pool saved_pool;
    struct swap_image_reservation reservation;
    struct forkstat saved_forkstat;
    struct vmrate saved_count;
    uint32_t saved_storage[STORAGE_METRIC_COUNT];
    uint32_t saved_reasons;
    unsigned int map_index, blocks, cursor, use_vfork;

    for (map_index = 0; map_index < 3; map_index++)
    for (blocks = 156; blocks <= 164; blocks += 4)
    for (cursor = 4; cursor < 384; cursor += 4)
    for (use_vfork = 0; use_vfork < 2; use_vfork++) {
        reset_fixture();
        seed_map(map_index);
        proc[0].p_tsize = blocks == 156 ? 8040 : blocks == 160 ? 4096 : 0;
        swapnext = cursor;
        HK_CHECK(swap_image_span(&proc[0]) == blocks);
        bcopy(entries, saved_entries, sizeof(entries));
        bcopy(proc, saved_procs, sizeof(proc));
        bcopy(&u, &saved_user, sizeof(u));
        bcopy(pidhash, saved_hash, sizeof(pidhash));
        bcopy(&directory, &saved_directory, sizeof(directory));
        bcopy(&text_inode, &saved_text, sizeof(text_inode));
        bcopy(&descriptor, &saved_file, sizeof(descriptor));
        bcopy(sr_tab, saved_slots, sizeof(sr_tab));
        bcopy(sr_seg, saved_segments, sizeof(sr_seg));
        bcopy(&sr_map, &saved_pool, sizeof(sr_map));
        bcopy(&forkstat, &saved_forkstat, sizeof(forkstat));
        bcopy(&cnt, &saved_count, sizeof(cnt));
        bcopy(storage_counts, saved_storage, sizeof(storage_counts));
        saved_reasons = refusal_reasons();
        HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
            X_OLDSIZE, X_OLDSIZE) == ENOMEM);
        HK_CHECK(reservation.state == SWAP_IMAGE_EMPTY);
        swap_image_cancel(&reservation);
        if (use_vfork)
            kernel_vfork();
        else
            kernel_fork();
        HK_CHECK(u.u_error == ENOMEM);
        saved_user.u_error = ENOMEM;
        HK_CHECK(same_bytes(&u, &saved_user, sizeof(u)));
        HK_CHECK(same_bytes(entries, saved_entries, sizeof(entries)));
        HK_CHECK(swapnext == cursor);
        HK_CHECK(publications == 0);
        HK_CHECK(same_bytes(proc, saved_procs, sizeof(proc)));
        HK_CHECK(same_bytes(pidhash, saved_hash, sizeof(pidhash)));
        HK_CHECK(allproc == &proc[0]);
        HK_CHECK(freeproc == &proc[1]);
        HK_CHECK(zombproc == NULL);
        HK_CHECK(same_bytes(&directory, &saved_directory, sizeof(directory)));
        HK_CHECK(same_bytes(&text_inode, &saved_text, sizeof(text_inode)));
        HK_CHECK(same_bytes(&descriptor, &saved_file, sizeof(descriptor)));
        HK_CHECK(same_bytes(sr_tab, saved_slots, sizeof(sr_tab)));
        HK_CHECK(same_bytes(sr_seg, saved_segments, sizeof(sr_seg)));
        HK_CHECK(same_bytes(&sr_map, &saved_pool, sizeof(sr_map)));
        HK_CHECK(same_bytes(&forkstat, &saved_forkstat, sizeof(forkstat)));
        HK_CHECK(same_bytes(&cnt, &saved_count, sizeof(cnt)));
        /*
         * A refused fork leaves the swap-out accounting alone. The admission
         * probe counts each refused reservation call by reason, and the
         * explicit reserve above and the fork's own are two such calls.
         */
        HK_CHECK(same_bytes(storage_counts, saved_storage,
            (STORAGE_SWAPRAM_ADMISSIONS + 1) * sizeof(storage_counts[0])));
        HK_CHECK(refusal_reasons() - saved_reasons == 2);
        HK_CHECK(writes == 0);
        HK_CHECK(mpid == 100);
    }
}
#endif

static unsigned int
free_total(void)
{
    struct mapent *entry;
    unsigned int blocks = 0;

    for (entry = entries; entry->m_size; entry++)
        blocks += entry->m_size;
    return blocks;
}

#ifdef SWAP_IMAGE_ALIGN
static void
successful_fork_call(void)
{
    if (run_vfork)
        kernel_vfork();
    else
        kernel_fork();
    copy_consumed_reservation = 1;
    panic("fork returned");
}

static void
successful_forks(void)
{
    struct proc parent_before;
    struct user copied_user;
    unsigned int use_vfork, blocks, data_blocks, text_size, index, variant;
    unsigned int dirty;

    /*
     * Variant 0 omits 8,040 bytes of clean text; variant 1 lacks text;
     * variant 2 has the same text marked P_TEXTDIRTY by a ptrace write, so
     * the child's image carries it whole and the child keeps the flag.
     */
    for (variant = 0; variant < 3; variant++)
    for (use_vfork = 0; use_vfork < 2; use_vfork++) {
        reset_fixture();
        blocks = variant == 0 ? 156 : 164;
        dirty = variant == 2;
        entries[0].m_addr = 4;
        entries[0].m_size = blocks;
        proc[0].p_tsize = variant == 1 ? 0 : 8040;
        if (dirty)
            proc[0].p_flag |= P_TEXTDIRTY;
        text_size = variant == 0 ? 8040 : 0;
        data_blocks = btod(proc[0].p_dsize - text_size);
        bcopy(&proc[0], &parent_before, sizeof(parent_before));
        run_vfork = use_vfork;
        HK_EXPECT_PANIC("fork returned", successful_fork_call);
        HK_CHECK(copy_consumed_reservation);
        HK_CHECK(u.u_error == 0);
        HK_CHECK(u.u_rval == proc[1].p_pid);
        HK_CHECK(allproc == &proc[1]);
        HK_CHECK(freeproc == &proc[2]);
        HK_CHECK(pidhash[PIDHASH(proc[1].p_pid)] == pid_slot(&proc[1]));
        HK_CHECK(proc[1].p_stat == SRUN);
        HK_CHECK((proc[1].p_flag & SSWAP) != 0);
        HK_CHECK(((proc[1].p_flag & P_TEXTDIRTY) != 0) == dirty);
        HK_CHECK(proc[1].p_tsize == proc[0].p_tsize);
        HK_CHECK(proc[1].p_daddr == (use_vfork ? parent_before.p_daddr : 4));
        HK_CHECK(proc[1].p_saddr == (use_vfork ? parent_before.p_saddr : 4 + data_blocks));
        HK_CHECK(proc[1].p_addr == 7 + data_blocks);
        HK_CHECK(free_total() == 0);
        HK_CHECK(swapnext == 4 + blocks);
        HK_CHECK(publications == 1);
        HK_CHECK(writes == 3);
        HK_CHECK(io_waits == 3);
        HK_CHECK(write_sizes[0] == parent_before.p_dsize - text_size);
        HK_CHECK(write_sizes[1] == 2244);
        HK_CHECK(write_sizes[2] == USIZE);
        HK_CHECK(write_blocks[0] == 4 && write_blocks[1] == 4 + data_blocks &&
            write_blocks[2] == 7 + data_blocks);
        HK_CHECK(write_sources[0] == parent_before.p_daddr + text_size);
        for (index = 0; index < 2; index++)
            HK_CHECK(same_bytes(media + write_blocks[index] * 1024,
                parent_bytes + (write_sources[index] - 0x20000000),
                write_sizes[index]));
        HK_CHECK(write_sources[1] == parent_before.p_saddr);
        HK_CHECK(write_sources[2] == parent_before.p_addr);
        bzero(&copied_user, sizeof(copied_user));
        bcopy(media + write_blocks[2] * 1024, &copied_user,
            sizeof(copied_user) < USIZE ? sizeof(copied_user) : USIZE);
        HK_CHECK(copied_user.u_procp == &proc[1]);
        HK_CHECK(copied_user.u_ru.ru_nswap == 1);
        parent_before.p_prev = &proc[1].p_nxt;
        HK_CHECK(same_bytes(&proc[0], &parent_before, sizeof(parent_before)));
        HK_CHECK(u.u_procp == &proc[0]);
        HK_CHECK(u.u_ru.ru_nswap == 1);
        HK_CHECK(cnt.v_swpout == 1);
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_ATTEMPTS] == 1);
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_ADMISSIONS] == 0);
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_FLASH_SWAPOUTS] == 1);
        HK_CHECK(flash_span_total(storage_counts) == 1);
        HK_CHECK(forkstat.cntfork == (use_vfork ? 0U : 1U));
        HK_CHECK(forkstat.cntvfork == (use_vfork ? 1U : 0U));
        HK_CHECK(descriptor.f_count == 2);
        HK_CHECK(directory.i_count == 4);
        HK_CHECK(text_inode.i_count == 2);
        exec_text_release(&proc[1], NULL);
        HK_CHECK(text_inode.i_count == 1);
        HK_CHECK(proc[1].p_tip == NULL);
        HK_CHECK((proc[1].p_flag & P_TEXTDIRTY) == 0);
        HK_CHECK(sleeps == use_vfork);
    }
}

static void
reservation_lifecycle(void)
{
    struct swap_image_reservation reservation;
    struct proc saved_owner;
    unsigned int cursor, blocks;

    for (blocks = 156; blocks <= 164; blocks += 4)
    for (cursor = 4; cursor < 384; cursor += 4) {
        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        proc[0].p_tsize = blocks == 156 ? 8040 : blocks == 160 ? 4096 : 0;
        swapnext = cursor;
        HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
            X_OLDSIZE, X_OLDSIZE) == 0);
        HK_CHECK(reservation.state == SWAP_IMAGE_RESERVED);
        HK_CHECK(reservation.span == blocks);
        HK_CHECK(free_total() == 380 - blocks);
        HK_CHECK(writes == 0);
        swap_image_cancel(&reservation);
        swap_image_cancel(&reservation);
        HK_CHECK(free_total() == 380);
        HK_CHECK(entries[0].m_addr == 4 && entries[0].m_size == 380);
        HK_CHECK(reservation.state == SWAP_IMAGE_EMPTY);
        HK_CHECK(writes == 0);
    }
    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 156;
    saved_owner = *freeproc;
    HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
        X_OLDSIZE, X_OLDSIZE) == 0);
    HK_CHECK(same_bytes(freeproc, &saved_owner, sizeof(saved_owner)));
    *freeproc = proc[0];
    u.u_procp = freeproc;
    freeproc->p_stat = SRUN;
    runout = 1;
    swapout(freeproc, X_DONTFREE, X_OLDSIZE, X_OLDSIZE, &reservation);
    HK_CHECK(reservation.state == SWAP_IMAGE_COMMITTED);
    HK_CHECK(free_total() == 0);
    HK_CHECK(io_waits == 3);
    HK_CHECK(runout == 0);
    HK_CHECK(wakeups == 1 && wake_channels[0] == (caddr_t)&runout);
    swap_image_release(freeproc);
    HK_CHECK(free_total() == 156);
    HK_CHECK(wake_flash_free[1] == 156);
    HK_CHECK(wakeups == 3 && wake_channels[1] == (caddr_t)&runout &&
        wake_channels[2] == (caddr_t)&runin);
}

/*
 * On a ring map (struct map, sys/map.h) an image reserved near the last
 * block continues at the first one. The reservation keeps one base, cancel
 * and release return both pieces, and the map is whole again.
 */
static void
ring_reservation_lifecycle(void)
{
    struct swap_image_reservation reservation;
    unsigned int cursor, wrapped = 0;
    size_t span;

    for (cursor = 4; cursor < 384; cursor += 4) {
        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        swapmap->m_ring_first = 4;
        swapmap->m_ring_end = 384;
        swapmap->m_guard = 196;
        swapnext = cursor;
        HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
            X_OLDSIZE, X_OLDSIZE) == 0);
        span = reservation.span;
        HK_CHECK(span >= 100 && span <= 184);
        HK_CHECK(reservation.addr[0] == cursor);
        HK_CHECK(reservation.addr[2] > reservation.addr[0]);
        HK_CHECK(free_total() == 380 - span);
        if (cursor + span > 384) {
            wrapped++;
            /* The free blocks are one run between the two pieces. */
            HK_CHECK(entries[0].m_addr == cursor + span - 380);
            HK_CHECK(entries[0].m_size == 380 - span);
            HK_CHECK(entries[1].m_size == 0);
        }
        if (cursor % 8 == 0) {
            swap_image_cancel(&reservation);
        } else {
            *freeproc = proc[0];
            freeproc->p_daddr = reservation.addr[0];
            freeproc->p_saddr = reservation.addr[1];
            freeproc->p_addr = reservation.addr[2];
            swap_image_release(freeproc);
        }
        HK_CHECK(free_total() == 380);
        HK_CHECK(entries[0].m_addr == 4 && entries[0].m_size == 380);
        HK_CHECK(entries[1].m_size == 0);
        HK_CHECK(writes == 0);
    }
    HK_CHECK(wrapped >= 24);
}

static void
swapram_lifecycle(void)
{
    struct swap_image_reservation reservation;
    struct swap_image_reservation transition;
    struct proc saved_owner;
    unsigned int initial_free;

    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    sr_admit = 1;
    initial_free = swapram_pool_avail(&sr_map);
    saved_owner = *freeproc;
    HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
        X_OLDSIZE, X_OLDSIZE) == 0);
    HK_CHECK(reservation.tier == SWAP_IMAGE_RAM);
    HK_CHECK(same_bytes(freeproc, &saved_owner, sizeof(saved_owner)));
    HK_CHECK(swapram_pool_avail(&sr_map) < initial_free);
    HK_CHECK(swapram_present(freeproc) == 0);
    HK_CHECK(writes == 0 && publications == 0);
    HK_CHECK(free_total() == 380);
    swap_image_cancel(&reservation);
    swap_image_cancel(&reservation);
    HK_CHECK(swapram_pool_avail(&sr_map) == initial_free);
    HK_CHECK(sr_tab[1].e_res == 0);
    HK_CHECK(free_total() == 380);
    HK_CHECK(writes == 0);
    /* An exhausted pool refuses without taking a flash extent. */
    reset_fixture();
    sr_admit = 1;
    sr_map.p_used = 0;
    HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
        X_OLDSIZE, X_OLDSIZE) == ENOMEM);
    HK_CHECK(sr_tab[1].e_res == 0);
    HK_CHECK(writes == 0 && publications == 0);
    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    sr_admit = 1;
    kernel_fork();
    HK_CHECK(u.u_error == 0);
    HK_CHECK(swapram_present(&proc[1]));
    HK_CHECK(writes == 0 && publications == 0);
    HK_CHECK(proc[1].p_addr == 0 && proc[1].p_daddr == 0);
    HK_CHECK(cnt.v_swpout == 1);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_ATTEMPTS] == 1);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_ADMISSIONS] == 1);
    HK_CHECK(swap_exchange_switch(&transition, NULL, &proc[1], 1) == 0);
    swap_image_release(&proc[1]);
    HK_CHECK(swapram_pool_avail(&sr_map) == sizeof(sr_pool));
    HK_CHECK(wakeups == 2 && wake_channels[0] == (caddr_t)&runout &&
        wake_channels[1] == (caddr_t)&runin);
    HK_CHECK(wake_ram_free[0] == sizeof(sr_pool));
    HK_CHECK(free_total() == 380);
}
#endif

static struct swap_image_reservation transition_reservation;
static struct proc *transition_process;

static void
prepare_transition(void)
{
    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 156;
    HK_CHECK(swap_image_reserve(&transition_reservation, freeproc, &proc[0],
        X_OLDSIZE, X_OLDSIZE) == 0);
    *freeproc = proc[0];
    u.u_procp = freeproc;
    freeproc->p_stat = SRUN;
    transition_process = freeproc;
}

static void
copy_transition_call(void)
{
    swap_image_copy_out(&transition_reservation, transition_process);
}

static void
commit_transition_call(void)
{
    swap_image_commit(&transition_reservation, transition_process);
}

static void
cancel_transition_call(void)
{
    swap_image_cancel(&transition_reservation);
}

static void
invalid_reservation_transitions(void)
{
    prepare_transition();
    transition_process = &proc[0];
    HK_EXPECT_PANIC("K64", copy_transition_call);
    HK_CHECK(transition_reservation.state == SWAP_IMAGE_RESERVED);
    HK_CHECK(writes == 0);
    swap_image_cancel(&transition_reservation);

    prepare_transition();
    copy_transition_call();
    HK_CHECK(transition_reservation.state == SWAP_IMAGE_COPIED);
    HK_EXPECT_PANIC("K64", copy_transition_call);

    prepare_transition();
    HK_EXPECT_PANIC("K65", commit_transition_call);
    swap_image_cancel(&transition_reservation);

    prepare_transition();
    copy_transition_call();
    transition_process = &proc[0];
    HK_EXPECT_PANIC("K65", commit_transition_call);

    prepare_transition();
    copy_transition_call();
    commit_transition_call();
    HK_CHECK(transition_reservation.state == SWAP_IMAGE_COMMITTED);
    HK_EXPECT_PANIC("K65", commit_transition_call);
    HK_EXPECT_PANIC("K57", cancel_transition_call);

    prepare_transition();
    copy_transition_call();
    HK_EXPECT_PANIC("K57", cancel_transition_call);
}

static void
full_descriptor_reservation(void)
{
#ifdef FORK_SWAP_FULL_MAP
    struct swap_image_reservation reservation;
    unsigned int index;

    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 200;
    for (index = 1; index < 4; index++) {
        entries[index].m_addr = 200 + index * 20;
        entries[index].m_size = 4;
    }
    swapnext = 8;
    HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
        X_OLDSIZE, X_OLDSIZE) == 0);
    HK_CHECK(reservation.addr[0] == 48);
    HK_CHECK(free_total() == 56);
    swap_image_cancel(&reservation);
    HK_CHECK(free_total() == 212);
    HK_CHECK(entries[0].m_size == 200);
#endif
}

static void
process_limit_refusals(void)
{
    reset_fixture();
    freeproc = NULL;
    kernel_fork();
    HK_CHECK(u.u_error == EAGAIN);
    HK_CHECK(allproc == &proc[0]);
    HK_CHECK(writes == 0);
    reset_fixture();
    freeproc = NULL;
    kernel_vfork();
    HK_CHECK(u.u_error == EAGAIN);
    HK_CHECK(allproc == &proc[0]);
    HK_CHECK(writes == 0);
}

/*
 * Restoring a RAM-tier image through the production swapin() frees pool
 * capacity, so swapin() wakes the swapper on runout once the pool holds the
 * space. The flash route wakes through swap_image_release(); this control
 * keeps the RAM route from diverging.
 */
#ifdef SWAPRAM
static void
swapin_ram_release(void)
{
    struct swap_image_reservation transition;
    size_t data_dest, stack_dest, tsize, ssize, dsize;
    unsigned int held;

    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    sr_admit = 1;
    kernel_fork();
    HK_CHECK(u.u_error == 0);
    HK_CHECK(swapram_present(&proc[1]));
    HK_CHECK((proc[1].p_flag & SLOAD) == 0);
    HK_CHECK(proc[1].p_stat == SRUN);
    held = swapram_pool_avail(&sr_map);
    HK_CHECK(held < sizeof(sr_pool));
    HK_CHECK(wakeups == 0);
    tsize = proc[1].p_tsize;
    dsize = proc[1].p_dsize;
    ssize = proc[1].p_ssize;
    stack_dest = USER_TOP(&proc[1]) - ssize;
    data_dest = (size_t)__user_data_start + tsize;
    u.u_procp = &proc[0];
    HK_CHECK(swap_exchange_switch(&transition, NULL, &proc[1], 1) == 0);
    swapin(&proc[1]);
    {
        int swapin_woke_swapper = wakeups == 1 &&
            wake_channels[0] == (caddr_t)&runout;
        int swapin_pool_free_at_wake = wake_ram_free[0] == sizeof(sr_pool);

        HK_CHECK(swapin_woke_swapper);
        HK_CHECK(swapin_pool_free_at_wake);
    }
    HK_CHECK(swapram_pool_avail(&sr_map) == sizeof(sr_pool));
    HK_CHECK(swapram_present(&proc[1]) == 0);
    HK_CHECK(sr_tab[1].e_res == 0);
    HK_CHECK(free_total() == 380);
    HK_CHECK(writes == 0 && io_waits == 0);
    HK_CHECK(restores == 1 && restore_length == tsize);
    HK_CHECK((unsigned int)(u_long)restore_destination ==
        (unsigned int)(size_t)__user_data_start);
    HK_CHECK(expands == 3);
    HK_CHECK(expand_lengths[0] == dsize - tsize);
    HK_CHECK(expand_lengths[1] == ssize);
    HK_CHECK(expand_lengths[2] == USIZE);
    HK_CHECK(expand_destinations[0] == (unsigned int)data_dest);
    HK_CHECK(expand_destinations[1] == (unsigned int)stack_dest);
    HK_CHECK(expand_destinations[2] == (unsigned int)(size_t)&u0);
    HK_CHECK(proc[1].p_daddr == (size_t)__user_data_start);
    HK_CHECK(proc[1].p_saddr == stack_dest);
    HK_CHECK(proc[1].p_addr == (size_t)&u0);
    HK_CHECK((proc[1].p_flag & SLOAD) != 0 && proc[1].p_time == 0);
    HK_CHECK(requeues == 1 && requeued == (caddr_t)&proc[1]);
    HK_CHECK(signals == 0);
    HK_CHECK(cnt.v_swpin == 1);
    HK_CHECK(free_total() == 380);
}
#endif

/* Refusal returns -1 from newproc() and writes zero image bytes. */
static void
newproc_refusal_result(void)
{
    int refusal_result;

    reset_fixture();
    refusal_result = newproc(0);
    HK_CHECK(refusal_result == -1);
    HK_CHECK(allproc == &proc[0] && freeproc == &proc[1]);
    HK_CHECK(mpid == 100 && writes == 0 && sleeps == 0);
}

/* Result of newproc() in the parent and resumed-child contexts. */
static void
newproc_results(void)
{
    unsigned int use_vfork;
    int parent_result, child_result;

    for (use_vfork = 0; use_vfork < 2; use_vfork++) {
        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        parent_result = newproc(use_vfork);
        HK_CHECK(parent_result == 0);
        HK_CHECK(u.u_procp == &proc[0]);
        HK_CHECK(allproc == &proc[1] && proc[1].p_pid == 101);
        HK_CHECK(proc[0].p_stat == SRUN && proc[1].p_stat == SRUN);
        HK_CHECK((proc[1].p_flag & SSWAP) != 0 && writes == 3);

        /*
         * The saved context makes setjmp() return nonzero in the child before
         * any image byte moves. The resume path skips swapout.
         */
        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        child_resume = 1;
        child_result = newproc(use_vfork);
        HK_CHECK(child_result == 1);
        HK_CHECK(allproc == &proc[1] && proc[1].p_pid == 101);
        HK_CHECK(proc[1].p_stat == SIDL && (proc[1].p_flag & SSWAP) == 0);
        HK_CHECK(writes == 0 && sleeps == 0);
    }

    /* fork1() translates the three results into the user-visible ones. */
    for (use_vfork = 0; use_vfork < 2; use_vfork++) {
        reset_fixture();
        u.u_rval = -7;
        if (use_vfork)
            kernel_vfork();
        else
            kernel_fork();
        HK_CHECK(u.u_error == ENOMEM && u.u_rval == -7);

        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        u.u_rval = -7;
        if (use_vfork)
            kernel_vfork();
        else
            kernel_fork();
        HK_CHECK(u.u_error == 0);
        HK_CHECK(u.u_rval == 101);

        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 380;
        child_resume = 1;
        time.tv_sec = 1234;
        u.u_rval = -7;
        u.u_ru.ru_nswap = 5;
        u.u_cru.ru_nswap = 6;
        if (use_vfork)
            kernel_vfork();
        else
            kernel_fork();
        HK_CHECK(u.u_error == 0);
        HK_CHECK(u.u_rval == 0);
        HK_CHECK(u.u_start == 1234);
        HK_CHECK(u.u_ru.ru_nswap == 0 && u.u_cru.ru_nswap == 0);
    }
}

/*
 * Process 0 at boot owns zero data and stack, lacks executable text and
 * runs from the kernel u area, and init_main.c seeds the swap map with every
 * block past the reserved head before it forks process 1.
 */
static void
boot_fixture(void)
{
    unsigned int blocks = sizeof(media) / 1024;

    reset_fixture();
    bzero(entries, sizeof(entries));
    pidhash[PIDHASH(9)] = 0;
    pidhash[PIDHASH(0)] = pid_slot(allproc);
    allproc->p_pid = 0;
    allproc->p_flag = SLOAD | SSYS;
    allproc->p_daddr = allproc->p_saddr = 0;
    allproc->p_dsize = allproc->p_ssize = allproc->p_tsize = 0;
    allproc->p_tip = NULL;
    u.u_lastfile = -1;
    u.u_ofile[0] = NULL;
    u.u_rdir = NULL;
    mpid = 0;
#ifdef SWAP_IMAGE_ALIGN
    mfree(swapmap, blocks - SWAP_IMAGE_ALIGN, SWAP_IMAGE_ALIGN);
#else
    mfree(swapmap, blocks, 1);
#endif
}

static void boot_parent_call(void) { fork_swap_boot(); panic("boot returned"); }

static void
boot_process_one(void)
{
    struct user copied_user;
    unsigned int blocks = sizeof(media) / 1024, span;

    boot_fixture();
    span = swap_image_span(&proc[0]);
    HK_CHECK(span >= btod(USIZE));
#ifdef SWAP_IMAGE_ALIGN
    HK_CHECK(span % SWAP_IMAGE_ALIGN == 0);
    HK_CHECK(free_total() == blocks - SWAP_IMAGE_ALIGN);
#else
    HK_CHECK(span == btod(USIZE));
    HK_CHECK(free_total() == blocks);
#endif
    HK_EXPECT_PANIC("boot parent scheduled", boot_parent_call);
    HK_CHECK(allproc == &proc[1] && proc[1].p_pid == 1 &&
        proc[1].p_ppid == 0);
    HK_CHECK(proc[1].p_stat == SRUN && (proc[1].p_flag & SSWAP) != 0);
    HK_CHECK(proc[1].p_dsize == 0 && proc[1].p_ssize == 0);
    HK_CHECK(proc[1].p_daddr == proc[1].p_addr);
    HK_CHECK(proc[1].p_saddr == proc[1].p_addr);
    HK_CHECK(writes == 1 && io_waits == 1);
    HK_CHECK(write_sizes[0] == USIZE);
    HK_CHECK(write_blocks[0] == proc[1].p_addr);
    HK_CHECK(free_total() == blocks -
#ifdef SWAP_IMAGE_ALIGN
        SWAP_IMAGE_ALIGN -
#endif
        span);
#ifdef SWAP_IMAGE_ALIGN
    HK_CHECK(proc[1].p_addr == SWAP_IMAGE_ALIGN);
    HK_CHECK(swapnext == SWAP_IMAGE_ALIGN + span && publications == 1);
#endif
    bzero(&copied_user, sizeof(copied_user));
    bcopy(media + write_blocks[0] * 1024, &copied_user,
        sizeof(copied_user) < USIZE ? sizeof(copied_user) : USIZE);
    HK_CHECK(copied_user.u_procp == &proc[1]);
    HK_CHECK(u.u_procp == &proc[0] && proc[0].p_stat == SRUN);

    /* The resumed child of the boot fork returns without scheduling. */
    boot_fixture();
    child_resume = 1;
    fork_swap_boot();
    HK_CHECK(allproc == &proc[1] && proc[1].p_pid == 1);
    HK_CHECK(proc[1].p_stat == SIDL && writes == 0);

#ifdef SWAPRAM
    boot_fixture();
    sr_admit = 1;
    HK_EXPECT_PANIC("boot parent scheduled", boot_parent_call);
    HK_CHECK(swapram_present(&proc[1]));
    HK_CHECK(proc[1].p_addr == 0 && proc[1].p_daddr == 0);
    HK_CHECK(writes == 0 && publications == 0);
    HK_CHECK(free_total() == blocks - SWAP_IMAGE_ALIGN);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_ADMISSIONS] == 1);
#endif
}

#ifndef SWAP_IMAGE_ALIGN
/*
 * Seed three free runs the allocator cannot merge: ascending addresses with
 * gaps. A run holds a segment plus a remainder smaller than the next
 * segment, so first-fit takes each segment from its own run.
 */
static unsigned int geometry_data, geometry_stack, geometry_uarea;

static void
seed_runs(unsigned int data, unsigned int stack, unsigned int uarea)
{
    bzero(entries, sizeof(entries));
    entries[0].m_size = data;
    entries[0].m_addr = 10;
    entries[1].m_size = stack;
    entries[1].m_addr = 200;
    entries[2].m_size = uarea;
    entries[2].m_addr = 300;
}

static void
nonaligned_fixture(void)
{
    reset_fixture();
    geometry_data = btod(proc[0].p_dsize - swaptext(&proc[0]));
    geometry_stack = btod(proc[0].p_ssize);
    geometry_uarea = btod(USIZE);
    HK_CHECK(swap_image_span(&proc[0]) ==
        geometry_data + geometry_stack + geometry_uarea);
    HK_CHECK(10 + geometry_data + 1 < 200 && 200 + geometry_stack + 1 < 300);
    HK_CHECK(geometry_stack > 1 && geometry_uarea > 1);
}

static void
nonaligned_success_and_cancel(void)
{
    struct swap_image_reservation reservation;
    struct mapent seeded[32];
    unsigned int pass, runs;

    for (pass = 0; pass < 2; pass++) {
        nonaligned_fixture();
        /* Pass 0 leaves remainders; pass 1 consumes every run exactly. */
        runs = pass ? 0 : 1;
        seed_runs(geometry_data + runs, geometry_stack + runs,
            geometry_uarea + 2 * runs);
        bcopy(entries, seeded, sizeof(entries));
        HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
            X_OLDSIZE, X_OLDSIZE) == 0);
        HK_CHECK(reservation.state == SWAP_IMAGE_RESERVED);
        HK_CHECK(reservation.tier != SWAP_IMAGE_RAM);
        HK_CHECK(reservation.addr[0] == 10 && reservation.addr[1] == 200 &&
            reservation.addr[2] == 300);
        HK_CHECK(reservation.span ==
            geometry_data + geometry_stack + geometry_uarea);
        HK_CHECK(free_total() == 4 * runs);
        if (runs) {
            HK_CHECK(entries[0].m_size == 1 &&
                entries[0].m_addr == 10 + geometry_data);
            HK_CHECK(entries[1].m_size == 1 &&
                entries[1].m_addr == 200 + geometry_stack);
            HK_CHECK(entries[2].m_size == 2 &&
                entries[2].m_addr == 300 + geometry_uarea);
            HK_CHECK(entries[3].m_size == 0);
        } else {
            HK_CHECK(entries[0].m_size == 0);
        }
        HK_CHECK(writes == 0);
        swap_image_cancel(&reservation);
        swap_image_cancel(&reservation);
        {
            int cancel_restored = same_bytes(entries, seeded, sizeof(entries));

            HK_CHECK(cancel_restored);
        }
        HK_CHECK(reservation.state == SWAP_IMAGE_EMPTY);
        HK_CHECK(writes == 0);
    }
}

static void
nonaligned_partial_refusal(void)
{
    struct swap_image_reservation reservation;
    struct mapent seeded[32];
    struct proc saved_procs[NPROC];
    unsigned int missing, use_vfork;

    /*
     * Each layout lets the allocator take two segments before the third
     * misses, so the refusal has to hand the partial takes back.
     */
    for (missing = 0; missing < 3; missing++)
    for (use_vfork = 0; use_vfork < 2; use_vfork++) {
        nonaligned_fixture();
        seed_runs(geometry_data + 1, geometry_stack + 1, geometry_uarea + 2);
        if (missing == 0)
            entries[0].m_size = geometry_data - 1;
        else if (missing == 1)
            entries[1].m_size = geometry_stack - 1;
        else
            entries[2].m_size = geometry_uarea - 1;
        bcopy(entries, seeded, sizeof(entries));
        bcopy(proc, saved_procs, sizeof(proc));
        HK_CHECK(swap_image_reserve(&reservation, freeproc, &proc[0],
            X_OLDSIZE, X_OLDSIZE) == ENOMEM);
        HK_CHECK(reservation.state == SWAP_IMAGE_EMPTY);
        {
            int refusal_restored = same_bytes(entries, seeded,
                sizeof(entries));

            HK_CHECK(refusal_restored);
        }
        swap_image_cancel(&reservation);
        if (use_vfork)
            kernel_vfork();
        else
            kernel_fork();
        HK_CHECK(u.u_error == ENOMEM);
        HK_CHECK(same_bytes(entries, seeded, sizeof(entries)));
        HK_CHECK(same_bytes(proc, saved_procs, sizeof(proc)));
        HK_CHECK(allproc == &proc[0] && freeproc == &proc[1]);
        HK_CHECK(mpid == 100 && writes == 0);
    }
}

static void
nonaligned_release(void)
{
    struct mapent seeded[32];
    unsigned int pass, runs, total;

    for (pass = 0; pass < 2; pass++) {
        nonaligned_fixture();
        runs = pass ? 0 : 1;
        seed_runs(geometry_data + runs, geometry_stack + runs,
            geometry_uarea + 2 * runs);
        bcopy(entries, seeded, sizeof(entries));
        total = free_total();
        kernel_fork();
        HK_CHECK(u.u_error == 0);
        HK_CHECK(proc[1].p_daddr == 10 && proc[1].p_saddr == 200 &&
            proc[1].p_addr == 300);
        HK_CHECK(writes == 3 && io_waits == 3);
        HK_CHECK(write_sizes[0] == proc[0].p_dsize - proc[0].p_tsize);
        HK_CHECK(write_sizes[1] == proc[0].p_ssize);
        HK_CHECK(write_sizes[2] == USIZE);
        HK_CHECK(write_blocks[0] == 10 && write_blocks[1] == 200 &&
            write_blocks[2] == 300);
        HK_CHECK(free_total() == 4 * runs);
        HK_CHECK(wakeups == 0);
        swap_image_release(&proc[1]);
        {
            int release_restored = same_bytes(entries, seeded,
                sizeof(entries));

            HK_CHECK(release_restored);
        }
        HK_CHECK(free_total() == total);
        HK_CHECK(wakeups == 2 && wake_channels[0] == (caddr_t)&runout &&
            wake_channels[1] == (caddr_t)&runin);
        HK_CHECK(wake_flash_free[0] == total);
    }
}
#endif

/*
 * Production sched() with proc[1] runnable and swapped out, waiting to come
 * in, and proc[0] in core and eligible to go out. The first pass selects the
 * pair, clears SLOAD on proc[0] and reserves its image; the fixture's sleep()
 * ends the call under test at the first sleep on runin or runout.
 */
static struct sched_snapshot {
    struct mapent entries[32];
    struct proc procs[NPROC];
    struct user user;
    struct sr_ent slots[NPROC];
    unsigned char segments[sizeof(sr_seg)];
    struct swapram_pool pool;
    unsigned char pool_bytes[sizeof(sr_pool)];
    uint32_t storage[STORAGE_METRIC_COUNT];
    size_t cursor;
    unsigned int cursor_publications;
} sched_before;

static void
sched_fixture(int in_core_state)
{
    reset_fixture();
    freeproc = &proc[2];
    proc[0].p_nxt = &proc[1];
    proc[0].p_stat = in_core_state;
    if (in_core_state == SSLEEP)
        proc[0].p_flag |= P_SINTR;
    proc[0].p_time = 2;
    proc[1].p_pid = 10;
    proc[1].p_stat = SRUN;
    proc[1].p_time = 5;
    proc[1].p_dsize = 4096;
    proc[1].p_ssize = 1024;
    proc[1].p_daddr = 500;
    proc[1].p_saddr = 510;
    proc[1].p_addr = 520;
}

#ifdef SWAP_IMAGE_ALIGN
static void
sched_fragment_after_exchange(unsigned int shape)
{
    size_t address = 12;
    unsigned int index;

    for (index = 0; index < 28 && address + 4 <= 384; index++) {
        entries[index].m_addr = address;
        entries[index].m_size = 4;
        address += 8 + (shape == 1 && index == 0 ? 4 : 0);
    }
}

static void
sched_make_pool_image(void)
{
    size_t text = swaptext(&proc[1]);

    proc[1].p_daddr = 0x20000000;
    proc[1].p_saddr = 0x20020000;
    proc[1].p_addr = 0x2003e800;
    sr_admit = 1;
    HK_CHECK(swapram_reserve(&proc[1],
        (caddr_t)(proc[1].p_daddr + text), proc[1].p_dsize - text,
        (caddr_t)proc[1].p_saddr, proc[1].p_ssize, USIZE));
    swapram_put(&proc[1], SWAPRAM_DATA,
        (caddr_t)(proc[1].p_daddr + text), proc[1].p_dsize - text);
    swapram_put(&proc[1], SWAPRAM_STACK, (caddr_t)proc[1].p_saddr,
        proc[1].p_ssize);
    swapram_put(&proc[1], SWAPRAM_U, (caddr_t)proc[1].p_addr, USIZE);
    swapram_commit(&proc[1]);
    proc[1].p_daddr = proc[1].p_saddr = proc[1].p_addr = 0;
}
#endif

static void
sched_snapshot_take(void)
{
    bcopy(entries, sched_before.entries, sizeof(entries));
    bcopy(proc, sched_before.procs, sizeof(proc));
    bcopy(&u, &sched_before.user, sizeof(u));
    bcopy(sr_tab, sched_before.slots, sizeof(sr_tab));
    bcopy(sr_seg, sched_before.segments, sizeof(sr_seg));
    bcopy(&sr_map, &sched_before.pool, sizeof(sr_map));
    bcopy(sr_pool, sched_before.pool_bytes, sizeof(sr_pool));
    bcopy(storage_counts, sched_before.storage, sizeof(storage_counts));
#ifdef SWAP_IMAGE_ALIGN
    sched_before.cursor = swapnext;
    sched_before.cursor_publications = publications;
#endif
}

static void
sched_call(void)
{
    kernel_sched();
    panic("sched returned");
}

/*
 * The pool refuses proc[0], the blocks after proc[1]'s extent cannot hold a tail
 * and no free run holds a whole image, so the second pass of sched() leaves
 * proc[0] resident: SLOAD returns, a runnable process rejoins the run queue
 * and proc[1] stays out. The third pass finds every candidate already
 * refused and sleeps on runin until capacity changes. The fixture wakes that
 * first sleep, and three more passes select the pair, refuse it and sleep
 * again: a refused candidate is excluded only until the sleep.
 */
static void
sched_refusal_case(int in_core_state, unsigned int shape, unsigned int cursor)
{
    uint32_t expected_storage[STORAGE_METRIC_COUNT];

    sched_fixture(in_core_state);
#ifdef SWAP_IMAGE_ALIGN
    proc[1].p_daddr = 4;
    proc[1].p_saddr = 8;
    proc[1].p_addr = 9;
    bzero(entries, sizeof(entries));
    sched_fragment_after_exchange(shape);
    swapnext = cursor;
#else
    (void)cursor;
    geometry_data = btod(proc[0].p_dsize - swaptext(&proc[0]));
    geometry_stack = btod(proc[0].p_ssize);
    geometry_uarea = btod(USIZE);
    seed_runs(geometry_data + 1, geometry_stack + 1, geometry_uarea + 2);
    if (shape == 0)
        entries[0].m_size = geometry_data - 1;
    else if (shape == 1)
        entries[1].m_size = geometry_stack - 1;
    else
        entries[2].m_size = geometry_uarea - 1;
#endif
    sched_snapshot_take();
    sched_wakeups = 1;
    HK_EXPECT_PANIC("sched slept", sched_call);
    hk_ipl = 0;
    {
        int slept_on_runin = sched_sleeps == 2 && sched_runin_sleeps == 2 &&
            sched_spins == 6 && sched_sleep_channel == (caddr_t)&runin &&
            sched_sleep_priority == PSWP && runin == 2 && runout == 0;
        int in_core_keeps_sload = (proc[0].p_flag & SLOAD) != 0;
        int runnable_requeued = remrqs == 2 && requeues == 2 &&
            requeued == (caddr_t)&proc[0] && (requeued_flags & SLOAD) != 0;
        int sleeper_not_requeued = remrqs == 0 && requeues == 0;
        int no_swapin = swap_reads == 0 && cnt.v_swpin == 0 &&
            wakeups == 0 && (proc[1].p_flag & SLOAD) == 0;
        int no_image_bytes = writes == 0 && io_waits == 0 &&
            cnt.v_swpout == 0 && u.u_ru.ru_nswap == 0;
        int swapmap_unchanged = same_bytes(entries, sched_before.entries,
            sizeof(entries));
        int processes_unchanged = same_bytes(proc, sched_before.procs,
            sizeof(proc));
        int user_unchanged = same_bytes(&u, &sched_before.user, sizeof(u));
        int pool_unchanged = same_bytes(sr_tab, sched_before.slots,
                sizeof(sr_tab)) &&
            same_bytes(sr_seg, sched_before.segments, sizeof(sr_seg)) &&
            same_bytes(&sr_map, &sched_before.pool, sizeof(sr_map)) &&
            same_bytes(sr_pool, sched_before.pool_bytes, sizeof(sr_pool));
#ifdef SWAP_IMAGE_ALIGN
        int cursor_unchanged = swapnext == sched_before.cursor &&
            publications == sched_before.cursor_publications;
#endif

        bcopy(sched_before.storage, expected_storage, sizeof(storage_counts));
#ifdef SWAPRAM
        expected_storage[STORAGE_SWAPRAM_ATTEMPTS] += 2;
        probe_ignore(expected_storage);
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_SCHED_REFUSALS] -
            sched_before.storage[STORAGE_SWAPRAM_SCHED_REFUSALS] == 2);
        HK_CHECK(refusal_reasons() - reasons_before(sched_before.storage) == 2);
#endif
        {
            int refusal_accounted = same_bytes(storage_counts,
                expected_storage, sizeof(storage_counts));

            HK_CHECK(refusal_accounted);
        }
        HK_CHECK(slept_on_runin);
        HK_CHECK(in_core_keeps_sload);
        if (in_core_state == SRUN)
            HK_CHECK(runnable_requeued);
        else
            HK_CHECK(sleeper_not_requeued);
        HK_CHECK(no_swapin);
        HK_CHECK(no_image_bytes);
        HK_CHECK(swapmap_unchanged);
        HK_CHECK(processes_unchanged);
        HK_CHECK(user_unchanged);
        HK_CHECK(pool_unchanged);
#ifdef SWAP_IMAGE_ALIGN
        HK_CHECK(cursor_unchanged);
#endif
#ifdef SWAPRAM
        HK_CHECK(swapram_services == 6);
#endif
    }
}

#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
/*
 * Two runnable processes wait to come in. proc[1] has been out longer and is
 * selected first; its image is in the pool, the pool refuses proc[0] and the
 * 8 free blocks cannot hold an image, so that exchange is refused. proc[2] is a
 * fork child of proc[0] and owns an extent of proc[0]'s span, which proc[0]
 * can take with a zero-block tail. sched() must reach that exchange before
 * it sleeps: a sleep here leaves the child waiting behind proc[1] until the
 * p_time of both saturates.
 */
static void
sched_next_candidate_case(int in_core_state)
{
    uint32_t expected_storage[STORAGE_METRIC_COUNT];
    size_t addresses[3], next = 4, span;

    sched_fixture(in_core_state);
    freeproc = &proc[3];
    proc[1].p_nxt = &proc[2];
    proc[2].p_nxt = NULL;
    proc[2].p_pid = 11;
    proc[2].p_stat = SRUN;
    proc[2].p_time = 3;
    proc[2].p_dsize = proc[0].p_dsize;
    proc[2].p_tsize = proc[0].p_tsize;
    proc[2].p_ssize = proc[0].p_ssize;
    proc[2].p_tip = proc[0].p_tip;
    span = swap_image_span(&proc[0]);
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    HK_CHECK(malloc3_contiguous_next(swapmap,
        btod(proc[2].p_dsize - swaptext(&proc[2])), btod(proc[2].p_ssize),
        btod(USIZE), SWAP_IMAGE_ALIGN, &next, addresses) == span);
    proc[2].p_daddr = addresses[0];
    proc[2].p_saddr = addresses[1];
    proc[2].p_addr = addresses[2];
    bzero(entries, sizeof(entries));
    entries[0].m_addr = addresses[0] + span;
    entries[0].m_size = 8;
    swapnext = entries[0].m_addr;
    sched_make_pool_image();
    sr_admit = 0;
    sched_snapshot_take();
    exchange_begin_expected = 1;
    HK_EXPECT_PANIC("in-place exchange began", sched_call);
    hk_ipl = 0;
    {
        int reached_next_candidate = exchange_begins == 1 &&
            exchange_begin_block >= proc[2].p_daddr &&
            exchange_begin_block < proc[2].p_daddr + span &&
            (exchange_begin_block - proc[2].p_daddr) % SWAP_IMAGE_ALIGN == 0;
        int no_sleep_before_exchange = sched_sleeps == 0 && runin == 0 &&
            runout == 0 && sched_spins == 4;
        int refused_candidate_stays_out = (proc[1].p_flag & SLOAD) == 0 &&
            swapram_present(&proc[1]) && cnt.v_swpin == 0 &&
            same_bytes(&proc[1], &sched_before.procs[1], sizeof(proc[1]));
        int resident_leaves_through_exchange =
            (proc[0].p_flag & (SLOAD | SLOCK)) == SLOCK &&
            u.u_ru.ru_nswap == 1 && writes == 0 && swap_reads == 0;
        int runnable_requeued_once = remrqs == 2 && requeues == 1 &&
            requeued == (caddr_t)&proc[0];
        int sleeper_not_requeued = remrqs == 0 && requeues == 0;
        int swapmap_unchanged = same_bytes(entries, sched_before.entries,
            sizeof(entries)) && swapnext == sched_before.cursor &&
            publications == sched_before.cursor_publications;
        int pool_unchanged = same_bytes(sr_tab, sched_before.slots,
                sizeof(sr_tab)) &&
            same_bytes(sr_seg, sched_before.segments, sizeof(sr_seg)) &&
            same_bytes(&sr_map, &sched_before.pool, sizeof(sr_map)) &&
            same_bytes(sr_pool, sched_before.pool_bytes, sizeof(sr_pool));

        /* One refusal and the start of one exchange, counted as an attempt. */
        bcopy(sched_before.storage, expected_storage, sizeof(storage_counts));
        expected_storage[STORAGE_SWAPRAM_ATTEMPTS] += 2;
        probe_ignore(expected_storage);
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_SCHED_REFUSALS] -
            sched_before.storage[STORAGE_SWAPRAM_SCHED_REFUSALS] == 1);
        /* The fixture stops at the first media call: no completion yet. */
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_EXCHANGE_SWAPOUTS] -
            sched_before.storage[STORAGE_SWAPRAM_EXCHANGE_SWAPOUTS] == 0);
        HK_CHECK(flash_span_total(storage_counts) ==
            flash_span_total(sched_before.storage));
        HK_CHECK(refusal_reasons() - reasons_before(sched_before.storage) == 2);
        {
            int attempts_accounted = same_bytes(storage_counts,
                expected_storage, sizeof(storage_counts));

            HK_CHECK(attempts_accounted);
        }
        HK_CHECK(reached_next_candidate);
        HK_CHECK(no_sleep_before_exchange);
        HK_CHECK(refused_candidate_stays_out);
        HK_CHECK(resident_leaves_through_exchange);
        if (in_core_state == SRUN)
            HK_CHECK(runnable_requeued_once);
        else
            HK_CHECK(sleeper_not_requeued);
        HK_CHECK(swapmap_unchanged);
        HK_CHECK(pool_unchanged);
        HK_CHECK(swapram_services == 4);
    }
}
#endif

static void
sched_refusals(void)
{
#ifdef SWAP_IMAGE_ALIGN
    const unsigned int first_cursor = 4, last_cursor = 380;
#else
    const unsigned int first_cursor = 0, last_cursor = 0;
#endif
    unsigned int shape, cursor, state;

    for (state = 0; state < 2; state++)
    for (shape = 0; shape < 3; shape++)
    for (cursor = first_cursor; cursor <= last_cursor; cursor += 4)
        sched_refusal_case(state ? SSLEEP : SRUN, shape, cursor);
#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
    sched_next_candidate_case(SRUN);
    sched_next_candidate_case(SSLEEP);
#endif
}

/*
 * With room in the selected tier the second pass swaps proc[0] out and
 * proc[1] in, and the third selection finds every candidate ineligible and sleeps on
 * runin.
 */
static void
sched_success_case(int ram_tier)
{
#ifdef SWAP_IMAGE_ALIGN
    size_t addresses[3], next;
#else
    unsigned int span_in, span_out;
#endif
    unsigned int free_before;

    sched_fixture(SRUN);
#ifdef SWAP_IMAGE_ALIGN
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    next = 4;
    if (ram_tier)
        sched_make_pool_image();
    else {
        HK_CHECK(malloc3_contiguous_next(swapmap,
            btod(proc[1].p_dsize - swaptext(&proc[1])),
            btod(proc[1].p_ssize), btod(USIZE), SWAP_IMAGE_ALIGN,
            &next, addresses) == swap_image_span(&proc[1]));
        proc[1].p_daddr = addresses[0];
        proc[1].p_saddr = addresses[1];
        proc[1].p_addr = addresses[2];
    }
    swapnext = next;
#else
    geometry_data = btod(proc[0].p_dsize - swaptext(&proc[0]));
    geometry_stack = btod(proc[0].p_ssize);
    geometry_uarea = btod(USIZE);
    seed_runs(geometry_data + 1, geometry_stack + 1, geometry_uarea + 2);
#endif
    sr_admit = 0;
    swap_reads_allowed = 1;
#ifndef SWAP_IMAGE_ALIGN
    span_out = swap_image_span(&proc[0]);
    span_in = swap_image_span(&proc[1]);
#endif
    free_before = free_total();
    HK_EXPECT_PANIC("sched slept", sched_call);
    hk_ipl = 0;
    {
        int slept_on_runin = sched_sleeps == 1 && sched_runin_sleeps == 1 &&
            sched_spins == 2 && sched_sleep_channel == (caddr_t)&runin &&
            sched_sleep_priority == PSWP && runin == 1;
        int in_core_swapped_out = (proc[0].p_flag & (SLOAD | SLOCK)) == 0 &&
            proc[0].p_stat == SRUN && proc[0].p_time == 0 &&
            cnt.v_swpout == 1 && u.u_ru.ru_nswap == 1;
        int out_image_committed;
        int swapped_in = (proc[1].p_flag & SLOAD) != 0 &&
            cnt.v_swpin == 1 && swap_reads == (ram_tier ? 0U : 3U) &&
            remrqs == 1 &&
            requeues == 1 && requeued == (caddr_t)&proc[1];

#ifdef SWAP_IMAGE_ALIGN
        if (ram_tier)
            out_image_committed = !swapram_present(&proc[0]) &&
                proc[0].p_daddr >= 4 && writes == 3 &&
                io_waits == 3 && free_total() ==
                free_before - swap_image_span(&proc[0]);
        else
            out_image_committed = !swapram_present(&proc[0]) &&
                proc[0].p_daddr == addresses[0] && writes == 3 &&
                io_waits == 3 && free_total() == free_before;
#else
        (void)ram_tier;
            out_image_committed = !swapram_present(&proc[0]) &&
                proc[0].p_daddr == 10 && proc[0].p_saddr == 200 &&
                proc[0].p_addr == 300 && writes == 3 && io_waits == 3 &&
                free_total() == free_before - span_out + span_in;
#endif
        HK_CHECK(slept_on_runin);
        HK_CHECK(in_core_swapped_out);
        HK_CHECK(out_image_committed);
        HK_CHECK(swapped_in);
#ifdef SWAPRAM
        HK_CHECK(swapram_services == 2);
#endif
    }
}

static void
sched_successes(void)
{
#ifdef SWAPRAM
    sched_success_case(1);
#else
    sched_success_case(0);
#endif
}

/*
 * The room of sched_success_case() with proc[0] in the given state, and one
 * entry of the holder tables written: a locked inode or a busy buffer, or
 * neither flag set, tagged with the given proc slot. Returns 1 when sched()
 * leaves proc[0] resident and sleeps on runin, 0 when it selects proc[0] to
 * go out, and -1 for any other end. The swapper is current, so a device
 * transfer finds a running caller.
 */
enum holder_kind { HOLDS_INODE, HOLDS_BUFFER, HOLDS_TAG_ALONE };

static int
sched_holder_stays(enum holder_kind kind, int slot, int in_core_state,
    int priority, int slept)
{
#ifdef SWAP_IMAGE_ALIGN
    size_t addresses[3], next = 4;
#endif

    sched_fixture(in_core_state);
    proc[0].p_flag &= ~P_SINTR;
    proc[0].p_pri = priority;
    proc[0].p_slptime = slept;
    proc[3].p_stat = SRUN;
    proc[3].p_flag = SLOAD | SSYS;
    u.u_procp = &proc[3];
    if (kind == HOLDS_BUFFER) {
        buf[NBUF - 1].b_flags = B_BUSY;
        buf_holder[NBUF - 1] = slot;
    } else {
        inode[NINODE - 1].i_flag = kind == HOLDS_INODE ? ILOCKED : 0;
        inode_holder[NINODE - 1] = slot;
    }
#ifdef SWAP_IMAGE_ALIGN
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    if (malloc3_contiguous_next(swapmap,
        btod(proc[1].p_dsize - swaptext(&proc[1])),
        btod(proc[1].p_ssize), btod(USIZE), SWAP_IMAGE_ALIGN,
        &next, addresses) != swap_image_span(&proc[1]))
        return -1;
    proc[1].p_daddr = addresses[0];
    proc[1].p_saddr = addresses[1];
    proc[1].p_addr = addresses[2];
    swapnext = next;
#else
    geometry_data = btod(proc[0].p_dsize - swaptext(&proc[0]));
    geometry_stack = btod(proc[0].p_ssize);
    geometry_uarea = btod(USIZE);
    seed_runs(geometry_data + 1, geometry_stack + 1, geometry_uarea + 2);
#endif
    sr_admit = 0;
    swap_reads_allowed = 1;
    sched_escapes = 1;
    if (hk_catch(kernel_sched) != 1)
        return -1;
    sched_escapes = 0;
    hk_ipl = 0;
    if ((proc[0].p_flag & SLOAD) == 0)
        return 0;
    if ((proc[1].p_flag & SLOAD) == 0 && writes == 0 && swap_reads == 0 &&
        cnt.v_swpout == 0 && cnt.v_swpin == 0 && sched_sleeps == 1 &&
        sched_sleep_channel == (caddr_t)&runin)
        return 1;
    return -1;
}

/*
 * swapin takes inode locks and cache buffers, so sched() keeps their holder
 * resident while it is runnable or has slept under two seconds.
 */
static void
sched_holders(void)
{
    int runnable_inode_holder_stays =
        sched_holder_stays(HOLDS_INODE, 0, SRUN, PUSER, 0) == 1;
    int briefly_asleep_holder_stays =
        sched_holder_stays(HOLDS_INODE, 0, SSLEEP, PRIBIO, 1) == 1;
    int holder_asleep_two_seconds_goes_out =
        sched_holder_stays(HOLDS_INODE, 0, SSLEEP, PRIBIO, 2) == 0;
    int pribio_sleeper_holding_nothing_goes_out =
        sched_holder_stays(HOLDS_TAG_ALONE, NPROC, SSLEEP, PRIBIO, 0) == 0;
    int buffer_holder_asleep_at_pswp_stays =
        sched_holder_stays(HOLDS_BUFFER, 0, SSLEEP, PSWP, 0) == 1;
    int lock_of_another_slot_does_not_protect =
        sched_holder_stays(HOLDS_INODE, 1, SRUN, PUSER, 0) == 0;
    int tag_without_flag_does_not_protect =
        sched_holder_stays(HOLDS_TAG_ALONE, 0, SRUN, PUSER, 0) == 0;

    HK_CHECK(runnable_inode_holder_stays);
    HK_CHECK(briefly_asleep_holder_stays);
    HK_CHECK(holder_asleep_two_seconds_goes_out);
    HK_CHECK(pribio_sleeper_holding_nothing_goes_out);
    HK_CHECK(buffer_holder_asleep_at_pswp_stays);
    HK_CHECK(lock_of_another_slot_does_not_protect);
    HK_CHECK(tag_without_flag_does_not_protect);
}

/*
 * swapout() copies into a reservation the caller holds and cannot reserve on
 * its own: a missing or unreserved one is a kernel defect.
 */
static struct swap_image_reservation unreserved;

#ifdef SDSWAP_ENABLED
/*
 * A swap device that leaves (swap_lost, sys/systm.h). Each scenario runs
 * with the device model failing transfer n for every n the operation makes.
 */
static int lost_result;

static void
lost_fork_call(void)
{
    lost_result = newproc(0);
}

/* The slot newproc() took is back on freeproc and does not name a process. */
static int
lost_child_slot_free(void)
{
    return freeproc == &proc[1] && proc[1].p_nxt == &proc[2] &&
        proc[1].p_stat == 0 && proc[1].p_pid == 0 && proc[1].p_flag == 0 &&
        proc[1].p_tip == NULL && proc[1].p_pptr == NULL;
}

static void
lost_fork_cases(void)
{
    struct proc parent_before;
    int n;

    for (n = 0; n < 3; n++) {
        reset_fixture();
        entries[0].m_addr = 4;
        entries[0].m_size = 164;
        proc[0].p_tsize = 0;
        swap_removable = 1;
        swap_fail_at = n;
        bcopy(&proc[0], &parent_before, sizeof(parent_before));
        lost_fork_call();
        HK_CHECK(lost_result == -1);
        HK_CHECK(swap_lost == SWAP_LOST_NEW);
        HK_CHECK(allproc == &proc[0] && proc[0].p_nxt == NULL);
        HK_CHECK(lost_child_slot_free());
        HK_CHECK(pidhash[PIDHASH(mpid)] != pid_slot(&proc[1]));
        HK_CHECK(descriptor.f_count == 1);
        HK_CHECK(directory.i_count == 2);
        HK_CHECK(text_inode.i_count == 1);
        HK_CHECK(u.u_procp == &proc[0]);
        HK_CHECK(same_bytes(&proc[0], &parent_before, sizeof(parent_before)));
        HK_CHECK(free_total() == 164);
        HK_CHECK(cnt.v_swpout == 0);

        /* The lost device takes no later reservation and no transfer. */
        swap_transfers = 0;
        publications = 0;
        lost_fork_call();
        HK_CHECK(lost_result == -1);
        HK_CHECK(swap_transfers == 0 && publications == 0);
        HK_CHECK(lost_child_slot_free());
        HK_CHECK(free_total() == 164);
    }
}

/* proc[1] swapped to the device, linked as the kernel links a process. */
static void
lost_sched_fixture(void)
{
    size_t addresses[3], next = 4;

    sched_fixture(SRUN);
    /* reset_fixture() left the free list's link in proc[1]. */
    proc[1].p_nxt = NULL;
    proc[1].p_prev = &proc[0].p_nxt;
    proc[1].p_pptr = &proc[0];
    proc[1].p_hash = pidhash[PIDHASH(10)];
    pidhash[PIDHASH(10)] = pid_slot(&proc[1]);
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    HK_CHECK(malloc3_contiguous_next(swapmap,
        btod(proc[1].p_dsize - swaptext(&proc[1])),
        btod(proc[1].p_ssize), btod(USIZE), SWAP_IMAGE_ALIGN,
        &next, addresses) == swap_image_span(&proc[1]));
    proc[1].p_daddr = addresses[0];
    proc[1].p_saddr = addresses[1];
    proc[1].p_addr = addresses[2];
    swapnext = next;
    sr_admit = 0;
    swap_reads_allowed = 1;
    swap_removable = 1;
}

static int
lost_zombie(const struct proc *p)
{
    return p->p_stat == SZOMB && p->p_xstat == SIGKILL &&
        pidhash[PIDHASH(p->p_pid)] != pid_slot(p);
}

static void
lost_sched_cases(void)
{
    int n;

    /* The device holds: a fresh extent takes proc[0], never an exchange. */
    lost_sched_fixture();
    HK_EXPECT_PANIC("sched slept", sched_call);
    hk_ipl = 0;
    HK_CHECK(swap_lost == 0);
    HK_CHECK((proc[0].p_flag & SLOAD) == 0 && proc[0].p_daddr != 4);
    HK_CHECK((proc[1].p_flag & SLOAD) != 0 && cnt.v_swpin == 1);

    /* The device leaves during the swap-out: proc[0] stays, proc[1] goes. */
    for (n = 0; n < 3; n++) {
        lost_sched_fixture();
        swap_fail_at = n;
        HK_EXPECT_PANIC("sched slept", sched_call);
        hk_ipl = 0;
        HK_CHECK(swap_lost == SWAP_LOST_SWEPT);
        HK_CHECK((proc[0].p_flag & (SLOAD | SLOCK)) == SLOAD);
        HK_CHECK(proc[0].p_stat == SRUN && proc[0].p_daddr == 0x20000000);
        HK_CHECK(requeued == (caddr_t)&proc[0]);
        HK_CHECK(cnt.v_swpout == 0 && cnt.v_swpin == 0 && swap_reads == 0);
        HK_CHECK(lost_zombie(&proc[1]));
        HK_CHECK(allproc == &proc[0] && proc[0].p_nxt == NULL);
        HK_CHECK(zombproc == &proc[1]);
        /* The retired image's blocks are back: the lost map is empty. */
        HK_CHECK(free_total() == 380);
        HK_CHECK(signal_to[0] == 1 << SIGCHLD);
        HK_CHECK(sched_sleep_channel == (caddr_t)&runout);
    }

    /* The device leaves during the swap-in: both images were on it. */
    for (n = 3; n < 6; n++) {
        lost_sched_fixture();
        swap_fail_at = n;
        HK_EXPECT_PANIC("sched slept", sched_call);
        hk_ipl = 0;
        HK_CHECK(swap_lost == SWAP_LOST_SWEPT);
        HK_CHECK(cnt.v_swpout == 1 && cnt.v_swpin == 0);
        HK_CHECK(lost_zombie(&proc[0]) && lost_zombie(&proc[1]));
        HK_CHECK((proc[1].p_flag & SLOAD) == 0);
        HK_CHECK(allproc == NULL);
        HK_CHECK(free_total() == 380);
    }
}

static void
lost_sweep_call(void)
{
    swap_lost_sweep();
}

static void
lost_sweep_cases(void)
{
    int n;

    /* A pool image, a system process and the resident stay. */
    lost_sched_fixture();
    sched_make_pool_image();
    freeproc = &proc[3];
    proc[1].p_nxt = &proc[2];
    proc[2].p_prev = &proc[1].p_nxt;
    proc[2].p_pid = 11;
    proc[2].p_stat = SSLEEP;
    proc[2].p_flag = SSYS;
    proc[2].p_pptr = &proc[0];
    proc[2].p_hash = pidhash[PIDHASH(11)];
    pidhash[PIDHASH(11)] = pid_slot(&proc[2]);
    swap_lost = SWAP_LOST_NEW;
    lost_sweep_call();
    HK_CHECK(swap_lost == SWAP_LOST_SWEPT);
    HK_CHECK(proc[0].p_stat == SRUN && proc[1].p_stat == SRUN &&
        proc[2].p_stat == SSLEEP);
    HK_CHECK(zombproc == NULL && swapram_present(&proc[1]));

    /*
     * A timed sleeper leaves its wait queue and its tsleep() callout, which
     * would otherwise fire on the slot after wait4() frees it; the raw key
     * session it owns ends; its children pass to init as exit() passes
     * them: a traced one (stopped as well) loses P_TRACED and gets
     * SIGKILL, a stopped one SIGHUP and SIGCONT, a running one nothing.
     */
    lost_sched_fixture();
    freeproc = &proc[5];
    proc[1].p_stat = SSLEEP;
    proc[1].p_wchan = (caddr_t)&lost_result;
    tsleep_armed[1] = 1;
    proc[1].p_nxt = &proc[2];
    proc[2].p_prev = &proc[1].p_nxt;
    proc[2].p_pid = 11;
    proc[2].p_stat = SRUN;
    proc[2].p_flag = SLOAD;
    proc[2].p_pptr = &proc[1];
    proc[2].p_nxt = &proc[3];
    proc[3].p_prev = &proc[2].p_nxt;
    proc[3].p_pid = 12;
    proc[3].p_stat = SSTOP;
    proc[3].p_flag = SLOAD | P_TRACED;
    proc[3].p_pptr = &proc[1];
    proc[3].p_nxt = &proc[4];
    proc[4].p_prev = &proc[3].p_nxt;
    proc[4].p_pid = 13;
    proc[4].p_stat = SSTOP;
    proc[4].p_flag = SLOAD;
    proc[4].p_pptr = &proc[1];
    tsleep_armed[2] = 1;
    swap_lost = SWAP_LOST_NEW;
    lost_sweep_call();
    HK_CHECK(lost_zombie(&proc[1]) && unsleeps == 1 &&
        proc[1].p_wchan == NULL);
    HK_CHECK(tsleep_armed[1] == 0 && tsleep_armed[2] == 1);
    HK_CHECK(keyevs_ended[1] == 1 && keyevs_pid[1] == 10);
    HK_CHECK(keyevs_ended[0] == 0 && keyevs_ended[2] == 0);
    HK_CHECK(proc[2].p_ppid == 1 && proc[3].p_ppid == 1 &&
        proc[4].p_ppid == 1);
    HK_CHECK(proc[2].p_stat == SRUN && proc[0].p_nxt == &proc[2]);
    HK_CHECK(signal_to[2] == 0 && (proc[2].p_flag & P_TRACED) == 0);
    HK_CHECK((proc[3].p_flag & P_TRACED) == 0);
    HK_CHECK(signal_to[3] == 1 << SIGKILL);
    HK_CHECK((proc[4].p_flag & P_TRACED) == 0);
    HK_CHECK(signal_to[4] == (1 << SIGHUP | 1 << SIGCONT));
    HK_CHECK(proc[3].p_stat == SSTOP && proc[4].p_stat == SSTOP);

    /*
     * A vfork child returns the loan empty and wakes its parent, which exits
     * in newproc() (lost_vfork_parent_case()); the retirement sends it no
     * signal.
     */
    lost_sched_fixture();
    proc[1].p_flag = SVFORK;
    swap_lost = SWAP_LOST_NEW;
    lost_sweep_call();
    HK_CHECK(lost_zombie(&proc[1]));
    HK_CHECK((proc[1].p_flag & SVFORK) == 0);
    HK_CHECK(signal_to[0] == 1 << SIGCHLD);

    /*
     * A vfork parent out of core leaves with the device while its child
     * runs on the lent image (how 0) or waits in endvfork() for SVFDONE
     * (how 1): the child keeps the image, SVFORK clears so it never waits
     * for a parent that is gone, SVFDONE releases a waiting one, and the
     * wakeup reaches it on the parent's address. The fixture's proc[1]
     * is also the slot the kernel's init has, so the reparenting to init
     * wakes the same address once; the release must add a second wakeup.
     */
    for (n = 0; n < 2; n++) {
        unsigned w;
        int woke = 0;


        lost_sched_fixture();
        freeproc = &proc[3];
        proc[1].p_stat = SSLEEP;
        proc[1].p_flag = SVFPRNT;
        proc[1].p_nxt = &proc[2];
        proc[2].p_prev = &proc[1].p_nxt;
        proc[2].p_pid = 11;
        proc[2].p_stat = n == 0 ? SRUN : SSLEEP;
        proc[2].p_flag = SLOAD | (n == 0 ? SVFORK : SLOCK);
        proc[2].p_pptr = &proc[1];
        proc[2].p_dsize = 4096;
        proc[2].p_ssize = 2048;
        swap_lost = SWAP_LOST_NEW;
        lost_sweep_call();
        HK_CHECK(lost_zombie(&proc[1]));
        HK_CHECK((proc[2].p_flag & SVFORK) == 0);
        HK_CHECK((proc[2].p_flag & SVFDONE) != 0);
        HK_CHECK(proc[2].p_dsize == 4096 && proc[2].p_ssize == 2048);
        HK_CHECK(proc[2].p_ppid == 1 && signal_to[2] == 0);
        for (w = 0; w < wakeups && w < 8; w++)
            if (wake_channels[w] == (caddr_t)&proc[1])
                woke++;
        HK_CHECK(woke == 2);
    }

    /* init cannot be retired. */
    lost_sched_fixture();
    proc[1].p_pid = 1;
    pidhash[PIDHASH(1)] = pid_slot(&proc[1]);
    swap_lost = SWAP_LOST_NEW;
    HK_EXPECT_PANIC("init lost with the swap device", lost_sweep_call);
}

#ifdef FORK_SWAP_EXCHANGE_PROBE
/*
 * The layout in which a fixed device starts the in-place exchange
 * (sched_next_candidate_case()): a removable one refuses the pair instead,
 * since eight free blocks cannot hold a fresh extent, and proc[0] stays resident.
 */
static void
lost_no_exchange_case(void)
{
    size_t addresses[3], next = 4, span;

    sched_fixture(SRUN);
    freeproc = &proc[3];
    proc[1].p_nxt = &proc[2];
    proc[2].p_nxt = NULL;
    proc[2].p_pid = 11;
    proc[2].p_stat = SRUN;
    proc[2].p_time = 3;
    proc[2].p_dsize = proc[0].p_dsize;
    proc[2].p_tsize = proc[0].p_tsize;
    proc[2].p_ssize = proc[0].p_ssize;
    proc[2].p_tip = proc[0].p_tip;
    span = swap_image_span(&proc[0]);
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    HK_CHECK(malloc3_contiguous_next(swapmap,
        btod(proc[2].p_dsize - swaptext(&proc[2])), btod(proc[2].p_ssize),
        btod(USIZE), SWAP_IMAGE_ALIGN, &next, addresses) == span);
    proc[2].p_daddr = addresses[0];
    proc[2].p_saddr = addresses[1];
    proc[2].p_addr = addresses[2];
    bzero(entries, sizeof(entries));
    entries[0].m_addr = addresses[0] + span;
    entries[0].m_size = 8;
    swapnext = entries[0].m_addr;
    sched_make_pool_image();
    sr_admit = 0;
    swap_removable = 1;
    HK_EXPECT_PANIC("sched slept", sched_call);
    hk_ipl = 0;
    HK_CHECK(exchange_begins == 0 && writes == 0 && swap_reads == 0);
    HK_CHECK((proc[0].p_flag & SLOAD) != 0);
    HK_CHECK((proc[2].p_flag & SLOAD) == 0 && cnt.v_swpin == 0);
}
#endif

#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
/*
 * The device left and its images were retired. proc[1] waits in the SwapRAM
 * pool, the pool refuses the resident proc[0], and the lost device refuses the
 * reservation. With the lost device's map empty (held == 0) swap returns to
 * the fixed device, whose map then takes proc[0], and proc[1] comes in from
 * the pool; with an extent still held (a temporary swap unit, held == 1), or
 * a fixed device that cannot take swap (held == 2), the pair is refused and
 * proc[0] stays resident.
 */
static void
lost_fallback_case(int held)
{
    sched_fixture(SRUN);
    sched_make_pool_image();
    sr_admit = 0;
    swap_removable = 1;
    swap_lost = SWAP_LOST_SWEPT;
    nswap = 512;
    swapmap->m_ring_first = 4;
    swapmap->m_ring_end = 512;
    swapmap->m_guard = 196;
    entries[0].m_addr = 4;
    entries[0].m_size = 508;
    if (held == 1) {
        entries[0].m_size = 100;
        entries[1].m_addr = 112;
        entries[1].m_size = 400;
    }
    fallback_calls = 0;
    fallback_blocks = held == 2 ? 0 : 384;
    swapnext = 4;
    HK_EXPECT_PANIC("sched slept", sched_call);
    hk_ipl = 0;
    if (held == 0) {
        HK_CHECK(fallback_calls == 1);
        HK_CHECK(swap_lost == 0 && swap_removable == 0);
        HK_CHECK(nswap == 384 && swapmap->m_ring_end == 384);
        HK_CHECK((proc[0].p_flag & SLOAD) == 0 && cnt.v_swpout == 1);
        HK_CHECK(proc[0].p_daddr >= 4 && proc[0].p_daddr < 384);
        HK_CHECK((proc[1].p_flag & SLOAD) != 0);
        HK_CHECK(swapram_present(&proc[1]) == 0);
    } else {
        /* A device that cannot take swap is asked again on each pass. */
        HK_CHECK(held == 2 ? fallback_calls >= 1 : fallback_calls == 0);
        HK_CHECK(swap_lost == SWAP_LOST_SWEPT && swap_removable == 1);
        HK_CHECK(nswap == 512 && swapmap->m_ring_end == 512);
        HK_CHECK((proc[0].p_flag & SLOAD) != 0 && cnt.v_swpout == 0);
        HK_CHECK((proc[1].p_flag & SLOAD) == 0 && swapram_present(&proc[1]));
    }
    nswap = 0;
}
#endif

static void
lost_vfork_call(void)
{
    lost_result = newproc(1);
}

/*
 * The parent of a vfork child whose lent image went with the device, the
 * child retired as a zombie (how 1, and how 3 once swap is back on fl1) or
 * exiting after lending the image on to a vfork child of its own that went
 * (how 2, swap back on fl1): the parent calls exit(SIGKILL) itself rather than return behind
 * a signal a tracer or process 1 could escape, takes zero size from the
 * child, releases it with SVFDONE and does not keep an image.
 */
static void
lost_vfork_parent_case(int how)
{
    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 164;
    proc[0].p_tsize = 0;
    swap_removable = 1;
    lost_vfork_child = how;
    lost_result = -2;
    HK_CHECK(hk_catch(lost_vfork_call) == 1);
    HK_CHECK(exit_status == SIGKILL && lost_result == -2 && sleeps == 1);
    if (how != 2)
        HK_CHECK(proc[1].p_stat == SZOMB && proc[1].p_xstat == SIGKILL);
    HK_CHECK((proc[1].p_flag & SVFDONE) != 0);
    HK_CHECK(proc[0].p_dsize == 0 && proc[0].p_ssize == 0);
    HK_CHECK((proc[0].p_flag & SVFPRNT) == 0);
    HK_CHECK(signal_to[0] == 0);
}

static void
swap_lost_cases(void)
{
    lost_fork_cases();
    lost_vfork_parent_case(1);
    lost_vfork_parent_case(2);
    lost_vfork_parent_case(3);
    lost_sched_cases();
    lost_sweep_cases();
#ifdef FORK_SWAP_EXCHANGE_PROBE
    lost_no_exchange_case();
#endif
#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
    lost_fallback_case(0);
    lost_fallback_case(1);
    lost_fallback_case(2);
#endif
}
#endif /* SDSWAP_ENABLED */

static void
null_reservation_call(void)
{
    swapout(&proc[0], X_FREECORE, X_OLDSIZE, X_OLDSIZE, NULL);
}

static void
empty_reservation_call(void)
{
    swapout(&proc[0], X_FREECORE, X_OLDSIZE, X_OLDSIZE, &unreserved);
}

static void
unreserved_swapout(void)
{
    reset_fixture();
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    bzero(&unreserved, sizeof(unreserved));
    HK_CHECK(unreserved.state == SWAP_IMAGE_EMPTY);
    HK_EXPECT_PANIC("K66", null_reservation_call);
    HK_EXPECT_PANIC("K66", empty_reservation_call);
    HK_CHECK(unreserved.state == SWAP_IMAGE_EMPTY);
    HK_CHECK(writes == 0 && free_total() == 380);
    HK_CHECK((proc[0].p_flag & (SLOAD | SLOCK)) == SLOAD);
}

static void boot_refusal_call(void) { fork_swap_boot(); panic("boot child"); }

#if defined(SWAP_IMAGE_ALIGN) && defined(SWAPRAM)
/*
 * Pool refusals: a pool whose free runs are set by hand, one reservation of
 * a known size, and the exact reason, sums and shortfall bin the probe must
 * record. The data segment encodes to d bytes (the fixture's encoder gives
 * one per 32), the stack is empty, and the u area reserves SR_WORST(USIZE),
 * so the demand is d + SR_WORST(USIZE) rounded up to the pool grain. A bin
 * counts the shortfall (demand minus the largest run) in KiB steps: bin 0
 * holds 1..1024 bytes, bin 7 everything above 7168.
 */
struct probe_pool_case {
    unsigned int runs[3];       /* free run sizes, zero ends the list */
    unsigned int d;
    int fragment;               /* enough free bytes, no single run */
    unsigned int bin;
    int data_fits;
};

static void
probe_pool_case(const struct probe_pool_case *c)
{
    unsigned int index, runs = 0, total = 0, largest = 0, want, need, bin;
    unsigned int shortfall, expected;
    enum storage_metric reasons[5] = { STORAGE_SWAPRAM_REFUSED_CLOSED,
        STORAGE_SWAPRAM_REFUSED_CODEC, STORAGE_SWAPRAM_REFUSED_ENCODE,
        STORAGE_SWAPRAM_REFUSED_NOSPACE, STORAGE_SWAPRAM_REFUSED_FRAGMENT };

    reset_fixture();
    sr_admit = 1;
    for (index = 0; index < 3 && c->runs[index] != 0; index++) {
        sr_seg[index].s_off = index * 4096;
        sr_seg[index].s_size = c->runs[index];
        total += c->runs[index];
        if (c->runs[index] > largest)
            largest = c->runs[index];
        runs++;
    }
    sr_map.p_used = runs;
    want = c->d + SR_WORST(USIZE);
    need = (want + SWAPRAM_GRAIN - 1) & ~(unsigned int)(SWAPRAM_GRAIN - 1);
    HK_CHECK(need > largest && (need > total) == !c->fragment);
    shortfall = need - largest;
    bin = (shortfall + 1023) / 1024 - 1;
    HK_CHECK((bin > 7 ? 7 : bin) == c->bin);

    HK_CHECK(swapram_reserve(&proc[1], (caddr_t)0x20000000, c->d * 32, NULL,
        0, USIZE) == 0);
    for (index = 0; index < 5; index++) {
        expected = reasons[index] == (c->fragment ?
            STORAGE_SWAPRAM_REFUSED_FRAGMENT :
            STORAGE_SWAPRAM_REFUSED_NOSPACE);
        HK_CHECK(storage_counts[reasons[index]] == expected);
    }
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_REFUSED_WANT_BYTES] == want);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_REFUSED_FREE_BYTES] == total);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_REFUSED_LARGEST_BYTES] == largest);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_REFUSED_DATA_FITS] ==
        (unsigned int)c->data_fits);
    for (index = 0; index < 8; index++)
        HK_CHECK(storage_counts[STORAGE_SWAPRAM_SHORT_1K + index] ==
            (index == c->bin));
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_REFUSE_SCAN_BYTES] == c->d * 32);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_ADMIT_SCAN_BYTES] == 0);
    HK_CHECK(storage_counts[STORAGE_SWAPRAM_ADMITTED_DATA_BYTES] == 0);
    HK_CHECK(sr_map.p_used == runs && swapram_pool_avail(&sr_map) == total);
}

static void
probe_pool_refusals(void)
{
    static const struct probe_pool_case cases[] = {
        /* Too few free bytes, either side of the 1 KiB bin edge. */
        { { 4000 }, 1564, 0, 0, 1 },
        { { 4000 }, 1565, 0, 1, 1 },
        /* The demand is one grain over the free total, then equal to it. */
        { { 2500, 2496 }, 1540, 0, 2, 1 },
        { { 2500, 2500 }, 1540, 1, 2, 1 },
        /* Enough free bytes in two runs, either side of 1 and 2 KiB. */
        { { 4000, 4000 }, 1564, 1, 0, 1 },
        { { 4000, 4000 }, 1568, 1, 1, 1 },
        { { 3000, 3000 }, 1588, 1, 1, 1 },
        { { 3000, 3000 }, 1592, 1, 2, 1 },
        /* The compressed data alone fits the largest run, then does not. */
        { { 4000, 4000 }, 4000, 1, 3, 1 },
        { { 4000, 4000 }, 4001, 1, 3, 0 },
        { { 4000, 4000 }, 4100, 1, 3, 0 },
        /* The top of the 7 KiB bin and the open bin above it. */
        { { 1000 }, 4708, 0, 6, 0 },
        { { 1000 }, 4712, 0, 7, 0 },
    };
    unsigned int index;

    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); index++)
        probe_pool_case(&cases[index]);
}
#endif

/* A zombie retains its real owner after its user area is released. */
static void
real_uid_quota(void)
{
    int i;
    const uid_t owner = 70001;

    reset_fixture();
    u.u_uid = 42;
    u.u_ruid = owner;
    for (i = 0; i < CHILD_PROC_LIMIT - 1; i++) {
        proc[i].p_uid = 43;
        proc[i].p_ruid = owner;
        proc[i].p_nxt = &proc[i + 1];
    }
    proc[i - 1].p_nxt = NULL;
    zombproc = &proc[i++];
    zombproc->p_ruid = owner;
    zombproc->p_stat = SZOMB;
    freeproc = &proc[i++];
    freeproc->p_nxt = &proc[i];
    kernel_fork();
    HK_CHECK(u.u_error == EAGAIN);
    /* Below the quota the empty swap map becomes the deciding refusal. */
    zombproc->p_ruid = owner + 1;
    u.u_error = 0;
    kernel_fork();
    HK_CHECK(u.u_error == ENOMEM);

    reset_fixture();
    u.u_procp->p_uid = u.u_uid = 42;
    u.u_procp->p_ruid = u.u_ruid = owner;
    entries[0].m_addr = 4;
    entries[0].m_size = 380;
    kernel_fork();
    HK_CHECK(u.u_error == 0 && proc[1].p_ruid == owner && proc[1].p_uid == 42);
}

int
main(void)
{
    unsigned int index;

    for (index = 0; index < sizeof(media); index++)
        media[index] = (index * 17 + 3) & 255;
    for (index = 0; index < sizeof(parent_bytes); index++)
        parent_bytes[index] = (index * 11 + 9) & 255;
    newproc_refusal_result();
#ifdef SWAP_IMAGE_ALIGN
    recorded_refusals();
    for (index = 0; index < sizeof(media); index++)
        if (media[index] != ((index * 17 + 3) & 255))
            break;
    HK_CHECK(index == sizeof(media));
    for (index = 0; index < sizeof(parent_bytes); index++)
        if (parent_bytes[index] != ((index * 11 + 9) & 255))
            break;
    HK_CHECK(index == sizeof(parent_bytes));
    if (hk_failures)
        return hk_verdict("fork swap refusal and reservation");
    newproc_results();
    boot_process_one();
    successful_forks();
    if (hk_failures)
        return hk_verdict("fork swap refusal and reservation");
    reservation_lifecycle();
    ring_reservation_lifecycle();
#ifdef SWAPRAM
    swapram_lifecycle();
    swapin_ram_release();
    probe_pool_refusals();
#endif
#else
    nonaligned_success_and_cancel();
    nonaligned_partial_refusal();
    nonaligned_release();
    newproc_results();
    boot_process_one();
#endif
    invalid_reservation_transitions();
    full_descriptor_reservation();
    process_limit_refusals();
    reset_fixture();
    HK_EXPECT_PANIC("cannot reserve init swap", boot_refusal_call);
    reset_fixture();
    unreserved_swapout();
    sched_refusals();
    sched_successes();
    sched_holders();
#ifdef SDSWAP_ENABLED
    swap_lost_cases();
#endif
    real_uid_quota();
    return hk_verdict("fork swap refusal and reservation");
}
