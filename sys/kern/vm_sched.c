/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/param.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/vm.h>
#ifdef DIAGNOSTIC
#include <sys/inode.h>
#include <sys/buf.h>
#endif
#ifdef SWAPRAM
#include <machine/swapram.h>
#endif
#include <sys/kernel.h>
#include <sys/systm.h>
#include <machine/debug.h>
#include <sys/storage_stats.h>

#define MINFINITY   -32767      /* minus infinity */

int     maxslp = MAXSLP;
size_t freemem;
u_short avefree;
u_short avefree30;
struct forkstat forkstat;
struct vmrate cnt, rate;
struct vmsum sum;
struct vmtotal total;
char    runin;                  /* scheduling flag */
char    runout;                 /* scheduling flag */

#ifdef DIAGNOSTIC
/*
 * Whether p holds a locked inode or a busy cache buffer. A holder entry
 * counts only while ILOCKED or B_BUSY of its slot is set.
 */
static int
holds_inode_or_buf(struct proc *p)
{
    int slot = p - proc;
    int i;

    for (i = 0; i < NINODE; i++)
        if ((inode[i].i_flag & ILOCKED) && inode_holder[i] == slot)
            return 1;
    for (i = 0; i < NBUF; i++)
        if ((buf[i].b_flags & B_BUSY) && buf_holder[i] == slot)
            return 1;
    return 0;
}
#endif

/*
 * The main loop of the scheduling (swapping) process.
 * The basic idea is:
 *  see if anyone wants to be swapped in
 *  swap out processes until there is room
 *  swap him in
 *  repeat
 * The runout flag is set whenever someone is swapped out.  Sched sleeps on
 * it awaiting work.  Sched sleeps on runin whenever it cannot find enough
 * core (by swapping out or otherwise) to fit the selected swapped process.
 * It is awakened when the core situation changes and in any case once per
 * second.
 */
void
sched(void)
{
    register struct proc *rp;
    struct proc *swapped_out = 0, *in_core = 0;
    register int out_time, rptime;
    struct swap_image_reservation reservation;
    char refused[NPROC];
    int exchange_refusal, refusals = 0;
    int s;

    for (;;) {
        /* Perform swap-out/swap-in action. */
        spl0();
        exchange_refusal = 0;
#ifdef SDSWAP_ENABLED
        if (swap_lost == SWAP_LOST_SWEPT)
            swap_lost_fallback ();
#endif
#ifdef SWAPRAM
        swapram_service ();
#endif
        /*
         * The selected process is off the run queue with SLOAD clear, so
         * its image cannot change while the reservation runs at spl0. When
         * neither tier has room for the image, it stays resident: SLOAD
         * returns, a runnable process rejoins the run queue and the swap-in
         * waits.
         *
         * A refusal belongs to one pair: swap_exchange_switch() gives the
         * outgoing image the extent of a flash-backed incoming image, so
         * another swapped-out process can fit where this one did not. The
         * refused process is marked in refused[], indexed by proc slot, and
         * selection passes over it, so every runnable swapped-out process
         * is tried before sched sleeps. The marks are valid while refusals
         * is nonzero and last until sched sleeps or completes a swap, since
         * either can change what fits; runin then wakes sched for a retry
         * (every sleep, every exit, and once a second from schedcpu).
         */
        if (swapped_out && swap_lost != SWAP_LOST_NEW) {
            int pool_backed = 0;

#ifdef SWAPRAM
            pool_backed = swapram_present (swapped_out);
#endif
            if (swap_exchange_switch (&reservation, in_core, swapped_out,
                pool_backed) != 0)
                exchange_refusal = 1;
        }
        /*
         * A swap device that left since the last pass takes the refusal
         * path too: the process selected for swap-out is still whole in
         * core and returns to the run queue. Then every image the device
         * held is retired and selection starts over among what is left.
         */
        if (exchange_refusal || swap_lost == SWAP_LOST_NEW) {
            s = splhigh ();
            if (in_core) {
                in_core->p_flag |= SLOAD;
                if (in_core->p_stat == SRUN)
                    setrq (in_core);
            }
            splx (s);
#ifdef SDSWAP_ENABLED
            if (swap_lost == SWAP_LOST_NEW) {
                in_core = 0;
                swapped_out = 0;
                refusals = 0;
                swap_lost_sweep ();
                continue;
            }
#endif
#ifdef SWAPRAM
            storage_note (STORAGE_SWAPRAM_ATTEMPTS, 1);
            storage_note (STORAGE_SWAPRAM_SCHED_REFUSALS, 1);
#endif
            if (refusals == 0)
                bzero (refused, sizeof (refused));
            refused[swapped_out - proc] = 1;
            ++refusals;
            in_core = 0;
            swapped_out = 0;
            continue;
        }
        if (swapped_out)
            refusals = 0;
        if (in_core && reservation.tier == SWAP_IMAGE_EXCHANGE)
            swap_exchange_inplace (&reservation, in_core, swapped_out);
        else {
            if (in_core) {
                swapout (in_core, X_FREECORE, X_OLDSIZE, X_OLDSIZE,
                    &reservation);
#ifdef SDSWAP_ENABLED
                /*
                 * A device that left during the copy leaves in_core
                 * resident, so nothing may come in over it; the next pass
                 * returns it to the run queue.
                 */
                if (reservation.state != SWAP_IMAGE_COMMITTED) {
                    swapped_out = 0;
                    continue;
                }
#endif
            }
            if (swapped_out)
                swapin (swapped_out);
        }
        splhigh();
        in_core = 0;
        swapped_out = 0;

        /* Find user to swap in; of users ready,
         * select one out longest. */
        out_time = -20000;
        for (rp = allproc; rp; rp = rp->p_nxt) {
            if (rp->p_stat != SRUN || (rp->p_flag & SLOAD))
                continue;
            if (refusals && refused[rp - proc])
                continue;
            rptime = rp->p_time - rp->p_nice * 8;
            if (rptime > out_time) {
                swapped_out = rp;
                out_time = rptime;
            }
        }

        /*
         * If there is no one there, wait. A process becoming runnable wakes
         * runout, which a refused process already is, so capacity for the
         * refused ones is awaited on runin.
         */
        if (! swapped_out) {
            if (refusals) {
                refusals = 0;
                ++runin;
                sleep ((caddr_t) &runin, PSWP);
                continue;
            }
            ++runout;
            sleep ((caddr_t) &runout, PSWP);
            continue;
        }

        /*
         * Look around for somebody to swap out.
         * There may be only one non-system loaded process.
         */
        for (rp = allproc; rp != NULL; rp = rp->p_nxt) {
            if (rp->p_stat != SZOMB &&
                (rp->p_flag & (SSYS | SLOAD)) == SLOAD) {
                in_core = rp;
                break;
            }
        }
        if (! in_core) {
            /* In-core memory is empty. */
            continue;
        }

        /*
         * Swap found user out if sleeping interruptibly, or if he has spent at
         * least 1 second in core and the swapped-out process has spent at
         * least 2 seconds out.  Otherwise wait a bit and try again.  The
         * 2 seconds are out_time, which nice weights.  A p_time of 127,
         * where schedcpu() stops counting, passes whatever the weight:
         * the rank of a high nice never reaches 2.
         */
        if (! (in_core->p_flag & SLOCK) &&
            (in_core->p_stat == SSTOP ||
             (in_core->p_stat == SSLEEP && (in_core->p_flag & P_SINTR)) ||
             ((in_core->p_stat == SRUN || in_core->p_stat == SSLEEP) &&
              (out_time >= 2 || swapped_out->p_time >= 127) &&
              in_core->p_time + in_core->p_nice >= 1)))
        {
#ifdef DIAGNOSTIC
            /*
             * swapin reads clean text through inode locks and cache buffers
             * (exec_text_restore()), so with their holder swapped out it
             * could wait for a lock that the holder alone releases. A
             * process gives up the processor in the kernel only by sleeping.
             * One that holds a lock or a buffer sleeps only for another
             * inode lock or buffer, the buffer free list, a free-list lock
             * of the filesystem or the block-device lock. Each of those is
             * taken only while its own holder is off the processor, so a
             * holder sleeps only where one process needs more than the NBUF
             * buffers by itself, which stops it for good.
             */
            if (holds_inode_or_buf (in_core))
                panic ("K68");
#endif
            /* Swap out in-core process. */
            in_core->p_flag &= ~SLOAD;
            if (in_core->p_stat == SRUN)
                remrq (in_core);
        } else {
            /* Nothing to swap in/out. */
            in_core = 0;
            swapped_out = 0;
            refusals = 0;
            ++runin;
            sleep ((caddr_t) &runin, PSWP);
        }
    }
}

#ifdef UCB_METER
typedef u_int vm_event_count_t;

enum { VM_EVENT_COUNT = 10 };

/* Each byte offset locates the scalar member of its enclosing object. */
#define VM_EVENT_MEMBER(member, slot) \
    _Static_assert(__builtin_offsetof(struct vmrate, member) == \
        (slot) * sizeof(vm_event_count_t) && \
        _Generic(rate.member, vm_event_count_t: 1, default: 0), \
        "vmrate member layout: " #member); \
    _Static_assert(__builtin_offsetof(struct vmsum, member) == \
        (slot) * sizeof(long) && _Generic(sum.member, long: 1, default: 0), \
        "vmsum member layout: " #member)

VM_EVENT_MEMBER(v_swtch, 0);
VM_EVENT_MEMBER(v_trap, 1);
VM_EVENT_MEMBER(v_syscall, 2);
VM_EVENT_MEMBER(v_intr, 3);
VM_EVENT_MEMBER(v_soft, 4);
VM_EVENT_MEMBER(v_fpsim, 5);
VM_EVENT_MEMBER(v_kbin, 6);
VM_EVENT_MEMBER(v_kbout, 7);
VM_EVENT_MEMBER(v_swpin, 8);
VM_EVENT_MEMBER(v_swpout, 9);
#undef VM_EVENT_MEMBER

_Static_assert(sizeof(struct vmrate) == VM_EVENT_COUNT * sizeof(vm_event_count_t) &&
    _Alignof(struct vmrate) >= _Alignof(vm_event_count_t), "vmrate extent and alignment");
_Static_assert(sizeof(struct vmsum) == VM_EVENT_COUNT * sizeof(long) &&
    _Alignof(struct vmsum) >= _Alignof(long), "vmsum extent and alignment");

static inline void
meter_event(vm_event_count_t *events, vm_event_count_t *average, long *total_events)
{
    ave(*average, *events, 5);
    *total_events += *events;
    *events = 0;
}
#endif

/*
 * Count up various things once a second
 */
void
vmmeter(void)
{
#ifdef UCB_METER
    ave(avefree, freemem, 5);
    ave(avefree30, freemem, 30);
    for (unsigned int slot = 0; slot < VM_EVENT_COUNT; ++slot) {
        vm_event_count_t *events =
            (void *)((unsigned char *)&cnt + slot * sizeof(vm_event_count_t));
        vm_event_count_t *average =
            (void *)((unsigned char *)&rate + slot * sizeof(vm_event_count_t));
        long *total_events = (void *)((unsigned char *)&sum + slot * sizeof(long));

        meter_event(events, average, total_events);
    }
#endif

    if (wall_every(time.tv_sec, 5)) {
        vmtotal();
#ifdef UCB_METER
        rate.v_swpin = cnt.v_swpin;
        sum.v_swpin += cnt.v_swpin;
        cnt.v_swpin = 0;
        rate.v_swpout = cnt.v_swpout;
        sum.v_swpout += cnt.v_swpout;
        cnt.v_swpout = 0;
#endif
    }
}

/*
 * Load averages over 1, 5 and 15 minutes, sampled every 5 seconds (12, 60 and
 * 180 samples), as exponential decays toward n, the number of runnable
 * processes, without floating point. Each average keeps LOADAV_FSHIFT
 * fraction bits in loadav_fixed; the decay factor exp(-1/T) has LOADAV_CSHIFT
 * bits. A step sets the average's distance from n to that distance times the
 * factor, truncated toward n, so a held load reaches n exactly; eight bits
 * truncated downward left a load of 1 at 244/256, 205/256 and 129/256.
 * avenrun keeps the 2.11BSD scale of 256 that sysctl, getloadavg and w read,
 * rounded to nearest.
 */
#define LOADAV_FSHIFT	14
#define LOADAV_CSHIFT	13
_Static_assert(((unsigned long long)NPROC << LOADAV_FSHIFT) *
    ((1ULL << LOADAV_CSHIFT) - 1) <= 0xffffffffULL,
    "a full process table's distance times the factor fits 32 bits");

static u_int loadav_fixed[3];

static void
loadav (short *avg, int n)
{
    static const u_int cexp[3] = {
        7537,   /* 8192 * exp(-1/12)  */
        8057,   /* 8192 * exp(-1/60)  */
        8147,   /* 8192 * exp(-1/180) */
    };
    u_int target = (u_int)n << LOADAV_FSHIFT;
    u_int distance;
    int i;

    for (i = 0; i < 3; i++) {
        if (loadav_fixed[i] >= target) {
            distance = (loadav_fixed[i] - target) * cexp[i] >> LOADAV_CSHIFT;
            loadav_fixed[i] = target + distance;
        } else {
            distance = (target - loadav_fixed[i]) * cexp[i] >> LOADAV_CSHIFT;
            loadav_fixed[i] = target - distance;
        }
        avg[i] = (short)((loadav_fixed[i] + (1U << (LOADAV_FSHIFT - 9))) >>
            (LOADAV_FSHIFT - 8));
    }
}

void
vmtotal(void)
{
    register struct proc *p;
    register int nrun = 0;
#ifdef UCB_METER
    total.t_vmtxt = 0;
    total.t_avmtxt = 0;
    total.t_rmtxt = 0;
    total.t_armtxt = 0;
    total.t_vm = 0;
    total.t_avm = 0;
    total.t_rm = 0;
    total.t_arm = 0;
    total.t_rq = 0;
    total.t_dw = 0;
    total.t_sl = 0;
    total.t_sw = 0;
#endif
    for (p = allproc; p != NULL; p = p->p_nxt) {
        if (p->p_flag & SSYS)
            continue;
        if (p->p_stat) {
#ifdef UCB_METER
            if (p->p_stat != SZOMB) {
                total.t_vm += p->p_dsize + p->p_ssize + USIZE;
                if (p->p_flag & SLOAD)
                    total.t_rm += p->p_dsize + p->p_ssize
                        + USIZE;
            }
#endif
            switch (p->p_stat) {

            case SSLEEP:
            case SSTOP:
                if (!(p->p_flag & P_SINTR) && p->p_stat == SSLEEP)
                    nrun++;
#ifdef UCB_METER
                if (p->p_flag & SLOAD) {
                    if  (!(p->p_flag & P_SINTR))
                        total.t_dw++;
                    else if (p->p_slptime < maxslp)
                        total.t_sl++;
                } else if (p->p_slptime < maxslp)
                    total.t_sw++;
                if (p->p_slptime < maxslp)
                    goto active;
#endif
                break;

            case SRUN:
            case SIDL:
                nrun++;
#ifdef UCB_METER
                if (p->p_flag & SLOAD)
                    total.t_rq++;
                else
                    total.t_sw++;
active:
                total.t_avm += p->p_dsize + p->p_ssize + USIZE;
                if (p->p_flag & SLOAD)
                    total.t_arm += p->p_dsize + p->p_ssize
                        + USIZE;
#endif
                break;
            }
        }
    }
#ifdef UCB_METER
    total.t_vm += total.t_vmtxt;
    total.t_avm += total.t_avmtxt;
    total.t_rm += total.t_rmtxt;
    total.t_arm += total.t_armtxt;
    total.t_free = avefree;
#endif
    loadav (avenrun, nrun);
}
