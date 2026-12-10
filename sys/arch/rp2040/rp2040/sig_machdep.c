/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 *	@(#)machdep.c	2.4 (2.11BSD) 1999/9/13
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/signalvar.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/buf.h>
#include <sys/map.h>
#include <sys/syslog.h>

#include <machine/frame.h>
#include <machine/scb.h>
#include <machine/user_context.h>

struct sigframe {
	u_int	sf_hwframe[8];
	struct	sigcontext sf_sc;
	u_int	sf_r12;
	struct	divider_state sf_div;
};

/*
 * sigaltstack() accepts any stack of MINSIGSTKSZ bytes or more, and sendsig
 * places the frame below the top rounded down to eight bytes, so the frame
 * and up to seven bytes of rounding must fit the smallest stack it accepts.
 */
_Static_assert(sizeof(struct sigframe) + 7U <= MINSIGSTKSZ,
    "a minimum-size alternate stack must hold the signal frame");

/*
 * Send an interrupt to process.
 *
 * Stack is set up to allow trampoline code stored at u.u_sigtramp (as
 * specified by the user process) to call the user's real signal catch
 * routine, followed by sys sigreturn to the sigreturn routine below
 * (see lib/libc/arm/sys/sigaction.S).  After sigreturn resets the signal
 * mask, the stack, and the frame pointer, it returns to the user specified
 * pc and regs.
 */
void
sendsig(sig_t p, int sig, long mask)
{
	/*
	 * The exception return that enters the handler pops an eight-word
	 * frame (r0-r3, r12, lr, pc, xPSR; ARMv6-M ARM B1.5.6) from the
	 * PSP the kernel sets in tf_sp. That frame is written at sfp, so
	 * sf_hwframe reserves its 32 bytes and the saved context starts
	 * above it. A four-word gap here let the hardware frame land on
	 * sc_onstack, sc_mask, sc_r0 and sc_r1, so every sigreturn restored
	 * the trampoline address as the signal mask and the handler address
	 * as r0. After the context, sf_r12 and sf_div hold the interrupted r12
	 * and SIO divider state, which struct sigcontext lacks a field for
	 * and an asynchronous system trap can interrupt live (machine/frame.h
	 * struct userframe); sigreturn reads them back from the same offsets,
	 * so the layout is private to this file and sigtramp. sizeof(struct
	 * sigframe) is 128, a multiple of eight, so a frame carved from an
	 * eight-byte-aligned tf_sp keeps AAPCS alignment at the handler entry.
	 */
	struct trapframe *regs = u.u_frame;
	struct userframe *uf = USERFRAME(regs);
	struct sigframe *sfp;
	int oonstack;
	int use_altstack;

	oonstack = u.u_sigstk.ss_flags & SA_ONSTACK;

	/*
	 * Allocate and validate space for the signal frame.
	 */
	use_altstack = (u.u_psflags & SAS_ALTSTACK) &&
	    !(u.u_sigstk.ss_flags & SA_ONSTACK) &&
	    (u.u_sigonstack & sigmask(sig));
	if (use_altstack) {
		sfp = (struct sigframe *)(((u_int)u.u_sigstk.ss_base +
		    u.u_sigstk.ss_size) & ~7U);
	} else
		sfp = (struct sigframe *)(regs->tf_sp & ~7U);

	sfp--;
	if (baduaddr_span((caddr_t)sfp, sizeof(*sfp))) {
		if (SYSTRACE_ON(SYSTRACE_SIGNAL))
			printf("[%u] sendsig %d rejected: frame=%#x outside "
			    "user memory sp=%#x\n", u.u_procp->p_pid, sig,
			    (u_int)sfp, regs->tf_sp);
		fatalsig(SIGILL);
		return;
	}
	if (use_altstack)
		u.u_sigstk.ss_flags |= SA_ONSTACK;
	if (!(u.u_sigstk.ss_flags & SA_ONSTACK)) {
		if ((caddr_t)sfp < (caddr_t)u.u_procp->p_daddr + u.u_dsize) {
			/*
			 * Process has trashed its stack; give it an illegal
			 * instruction violation to halt it in its tracks.
			 */
			if (SYSTRACE_ON(SYSTRACE_SIGNAL))
				printf("[%u] sendsig %d rejected: frame=%#x "
				    "below data end=%#x sp=%#x\n",
				    u.u_procp->p_pid, sig, (u_int)sfp,
				    (u_int)u.u_procp->p_daddr + u.u_dsize,
				    regs->tf_sp);
			fatalsig(SIGILL);
			return;
		}
		if (u.u_procp->p_ssize < USER_TOP(u.u_procp) - (u_int)sfp) {
			/*
			 * A frame deeper than RLIMIT_STACK ends the process
			 * as a frame in the data does.
			 */
			if (!rlimit_stack_admits(USER_TOP(u.u_procp) -
			    (u_int)sfp)) {
				if (SYSTRACE_ON(SYSTRACE_SIGNAL))
					printf("[%u] sendsig %d rejected: "
					    "frame=%#x past the stack limit "
					    "sp=%#x\n", u.u_procp->p_pid, sig,
					    (u_int)sfp, regs->tf_sp);
				fatalsig(SIGILL);
				return;
			}
			u.u_procp->p_ssize = USER_TOP(u.u_procp) - (u_int)sfp;
			u.u_procp->p_saddr = (u_int)sfp;
			u.u_ssize = u.u_procp->p_ssize;
		}
	}

	/*
	 * Build the signal context to be used by sigreturn.
	 */
	sfp->sf_sc.sc_onstack = oonstack;
	sfp->sf_sc.sc_mask = mask;
	sfp->sf_sc.sc_r0  = regs->tf_r0;
	sfp->sf_sc.sc_r1  = regs->tf_r1;
	sfp->sf_sc.sc_r2  = regs->tf_r2;
	sfp->sf_sc.sc_r3  = regs->tf_r3;
	sfp->sf_sc.sc_sp  = regs->tf_sp;
	sfp->sf_sc.sc_lr  = regs->tf_lr;
	sfp->sf_sc.sc_pc  = regs->tf_pc;
	sfp->sf_sc.sc_psr = regs->tf_psr;
	sfp->sf_sc.sc_r4  = regs->tf_r4;
	sfp->sf_sc.sc_r5  = regs->tf_r5;
	sfp->sf_sc.sc_r6  = regs->tf_r6;
	sfp->sf_sc.sc_r7  = regs->tf_r7;
	sfp->sf_sc.sc_r8  = regs->tf_r8;
	sfp->sf_sc.sc_r9  = regs->tf_r9;
	sfp->sf_sc.sc_r10 = regs->tf_r10;
	sfp->sf_sc.sc_r11 = regs->tf_r11;
	/*
	 * Every entry saved the whole divider (divider_save), so the frame
	 * carries the interrupted state for sigreturn whatever the handler
	 * divides in between.
	 */
	sfp->sf_r12 = uf->uf_r12;
	sfp->sf_div = uf->uf_div;

	/* Call signal handler. */
	regs->tf_r0 = sig;			/* $a1 - signal number */
	regs->tf_r1 = u.u_code;			/* $a2 - code */
	regs->tf_r2 = (int)&sfp->sf_sc;		/* $a3 - addr of sigcontext */
	regs->tf_lr = (int)u.u_sigtramp;	/* $lr - sigtramp */
	regs->tf_sp = (int)sfp;			/* $sp - stack */
	regs->tf_pc = (int)p;			/* $pc - handler */
	/*
	 * The original xPSR is in sc_psr. The frame popped into the
	 * handler must not carry STKALIGN (xPSR bit 9), or the exception
	 * return adds four to sp (ARMv6-M ARM B1.5.8) and the handler
	 * starts on a misaligned stack; sigreturn restores sc_psr, so the
	 * interrupted context gets its own adjustment back.
	 */
	regs->tf_psr &= ~XPSR_STKALIGN;

	if (SYSTRACE_ON(SYSTRACE_SIGNAL))
		printf("[%u] sendsig %d handler=%#x frame=%#x sc=%#x "
		    "from pc=%#x sp=%#x psr=%#x mask=%#x code=%#x "
		    "tramp=%#x\n",
		    u.u_procp->p_pid, sig, (u_int)p, (u_int)sfp,
		    (u_int)&sfp->sf_sc, sfp->sf_sc.sc_pc, sfp->sf_sc.sc_sp,
		    sfp->sf_sc.sc_psr, (u_int)mask, (u_int)u.u_code,
		    u.u_sigtramp);
}

/* The exception return reads eight words and may consume one padding word. */
#define SIGRETURN_EXCEPTION_FRAME_SIZE (8U * sizeof(u_int))
#define SIGRETURN_PSR_THUMB (1UL << 24U)
#define SIGRETURN_PSR_ALLOWED \
	(PSR_NZCV | SIGRETURN_PSR_THUMB | XPSR_STKALIGN)

static int
sigreturn_psr_valid(u_int processor_status)
{
	if ((processor_status & SIGRETURN_PSR_THUMB) == 0)
		return 0;

	return (processor_status & ~SIGRETURN_PSR_ALLOWED) == 0;
}

static int
sigreturn_context_valid(const struct sigcontext *context)
{
	u_int frame_size = SIGRETURN_EXCEPTION_FRAME_SIZE;

	if (!sigreturn_psr_valid(context->sc_psr))
		return 0;
	if (context->sc_psr & XPSR_STKALIGN)
		frame_size += sizeof(u_int);
	if (!machine_user_pc_valid(context->sc_pc))
		return 0;

	return machine_user_stack_valid(context->sc_sp, frame_size);
}

/*
 * Every rejection of sigreturn() sets u_error here, so kern.systrace bit 2
 * records the reason with the stack pointer the call entered on.
 */
static void
sigreturn_reject(const struct trapframe *regs, int error, const char *why)
{
	u.u_error = error;
	if (SYSTRACE_ON(SYSTRACE_SIGNAL))
		printf("[%u] sigreturn rejected: %s sp=%#x\n",
		    u.u_procp->p_pid, why, regs->tf_sp);
}

/*
 * System call to cleanup state after a signal
 * has been taken.  Reset signal mask and
 * stack state from context left by sendsig (above).
 * Return to previous pc and ps as specified by
 * context left by sendsig. Check carefully to
 * make sure that the user has not modified the
 * ps to gain improper priviledges or to cause
 * a machine fault.
 */
void
sigreturn(void)
{
	struct trapframe *regs = u.u_frame;
	struct userframe *uf = USERFRAME(regs);
	struct sigframe saved;
	struct sigcontext *scp = &saved.sf_sc;
	u_int user_context;
	/*
	 * sigtramp issues the sigreturn SVC with sp at the handler entry
	 * value, sfp + 32, and the SVC entry pushes its own eight-word
	 * frame there, so tf_sp is sfp again and the context sits past
	 * sf_hwframe.
	 */
	if (regs->tf_sp > ~0U - 32U) {
		sigreturn_reject(regs, EFAULT, "sp wraps");
		return;
	}
	user_context = regs->tf_sp + 32U;
	if (copyin((caddr_t)user_context, (caddr_t)scp,
	    sizeof(saved) - sizeof(saved.sf_hwframe)) != 0) {
		sigreturn_reject(regs, EFAULT, "context unreadable");
		return;
	}
	if (!sigreturn_context_valid(scp)) {
		sigreturn_reject(regs, EINVAL, "context invalid");
		return;
	}

	u.u_error = EJUSTRETURN;
	if (scp->sc_onstack & SA_ONSTACK)
		u.u_sigstk.ss_flags |= SA_ONSTACK;
	else
		u.u_sigstk.ss_flags &= ~SA_ONSTACK;
	u.u_procp->p_sigmask = scp->sc_mask & ~sigcantmask;

	if (SYSTRACE_ON(SYSTRACE_SIGNAL))
		printf("[%u] sigreturn sc=%#x to pc=%#x sp=%#x psr=%#x "
		    "mask=%#x onstack=%d from sp=%#x\n", u.u_procp->p_pid,
		    user_context, scp->sc_pc, scp->sc_sp, scp->sc_psr,
		    (u_int)scp->sc_mask, scp->sc_onstack, regs->tf_sp);

	/* Return from signal handler. */
	regs->tf_r0  = scp->sc_r0;
	regs->tf_r1  = scp->sc_r1;
	regs->tf_r2  = scp->sc_r2;
	regs->tf_r3  = scp->sc_r3;
	regs->tf_sp  = scp->sc_sp;
	regs->tf_lr  = scp->sc_lr;
	regs->tf_pc  = scp->sc_pc;
	regs->tf_psr = scp->sc_psr;
	regs->tf_r4  = scp->sc_r4;
	regs->tf_r5  = scp->sc_r5;
	regs->tf_r6  = scp->sc_r6;
	regs->tf_r7  = scp->sc_r7;
	regs->tf_r8  = scp->sc_r8;
	regs->tf_r9  = scp->sc_r9;
	regs->tf_r10 = scp->sc_r10;
	regs->tf_r11 = scp->sc_r11;
	uf->uf_r12 = saved.sf_r12;
	uf->uf_div = saved.sf_div;
}
