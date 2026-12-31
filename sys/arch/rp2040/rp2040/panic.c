/*
 * Copyright (c) 2026 GizmoBSD
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * The entry of panic() and of a kernel fault: both leave the stack they were
 * raised on, which may be nearly spent, and never return to it.
 *
 * A PicoCalc kernel restarts at the top of the render stack
 * (dev/lcdcons.c). The frames it overwrites there cannot resume, and the
 * renderer is more urgent than PendSV, so a panic raised on the u area finds
 * the render stack idle. The u areas stay intact for the crash dump.
 *
 * A kernel without the panel restarts in the current u-area stack. It does
 * not have a dump device, so nothing reads the overwritten frames after the halt.
 * The restart point is the user frame u.u_frame names, when that frame lies
 * in the top FRAME_SPAN bytes, so that the fault report still reads the
 * system call it interrupted; otherwise it is the top of the stack.
 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>

#include <machine/fault.h>
#include <machine/frame.h>

void core1_park(void);
void usbabandon(void);
void lcdabandon(void);

#ifdef PICOCALC_ENABLED
extern void *const lcd_render_sp;
#else
extern char _estack[];
#define	FRAME_SPAN	256
#endif

__attribute__((used)) static u_int
panic_stack_top(void)
{
#ifdef PICOCALC_ENABLED
	return (u_int)lcd_render_sp;
#else
	u_int top = (u_int)_estack, frame = (u_int)u.u_frame;

	if (frame < top && top - frame <= FRAME_SPAN)
		return frame & ~7U;
	return top;
#endif
}

/*
 * Release what the interrupted code holds and will never give back: the USB
 * console's re-entry guard, the panel's drawing flag, and core 1, which
 * would read the masked time that follows as a stall.
 */
void
panic_release(void)
{
#ifdef UARTUSB_ENABLED
	usbabandon();
#endif
#ifdef CORE1
	core1_park();
#endif
#ifdef PICOCALC_ENABLED
	lcdabandon();
#endif
}

/*
 * panic(msg). Interrupts stay masked from here to the halt. The raising SP
 * and LR go in the top two words of the new stack, where a crash dump finds
 * them; panic_body() (kern/subr_prf.c) does the rest.
 */
__attribute__((naked)) void
panic(char *s __unused)
{
__asm volatile (
"	.syntax	unified		\n\t"
"	.thumb			\n\t"
"	cpsid	i		\n\t"
"	mov	r4, r0		\n\t"	/* The message. */
"	mov	r5, sp		\n\t"
"	mov	r6, lr		\n\t"
"	bl	panic_stack_top	\n\t"
"	mov	sp, r0		\n\t"
"	push	{r5, r6}	\n\t"
"	bl	panic_release	\n\t"
"	mov	r0, r4		\n\t"
"	bl	panic_body	\n\t"
"	.ltorg			\n\t"
);
}

/*
 * fault_restart(frame, fault_lr): the kernel-fault branch of
 * HardFault_Handler. Copy the exception frame to the top of the safe stack
 * and call arm_fault() with the copy. All eight words are loaded before any
 * is stored, so the copy may overlap the frame it reads. arm_fault() ends
 * in panic_body() and does not return.
 */
__attribute__((naked)) void
fault_restart(struct faultframe *frame __unused, u_int fault_lr __unused)
{
__asm volatile (
"	.syntax	unified		\n\t"
"	.thumb			\n\t"
"	mov	r4, r0		\n\t"
"	mov	r5, r1		\n\t"
"	bl	panic_stack_top	\n\t"
"	subs	r0, #32		\n\t"	/* sizeof(struct faultframe). */
"	mov	r6, r0		\n\t"
"	ldmia	r4!, {r0-r3}	\n\t"
"	mov	r8, r0		\n\t"
"	mov	r9, r1		\n\t"
"	mov	r10, r2		\n\t"
"	mov	r11, r3		\n\t"
"	ldmia	r4!, {r0-r3}	\n\t"
"	mov	sp, r6		\n\t"
"	adds	r6, #16		\n\t"
"	stmia	r6!, {r0-r3}	\n\t"
"	mov	r0, r8		\n\t"
"	mov	r1, r9		\n\t"
"	mov	r2, r10		\n\t"
"	mov	r3, r11		\n\t"
"	subs	r6, #32		\n\t"
"	stmia	r6!, {r0-r3}	\n\t"
"	mov	r0, sp		\n\t"
"	mov	r1, r5		\n\t"
"	bl	arm_fault	\n\t"
"	.ltorg			\n\t"
);
}
