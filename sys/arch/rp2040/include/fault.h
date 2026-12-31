/*
 * Copyright (c) 2023 Christopher Hettrick <chris@structfoo.com>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#ifndef	_MACHINE_FAULT_H_
#define	_MACHINE_FAULT_H_

/*
 * ARMv6-M fault reporting.
 *
 * ARMv7-M raises four fault exceptions and describes each through a status
 * register: HFSR for HardFault, and CFSR split into MMFSR, BFSR, and UFSR,
 * with MMFAR and BFAR holding the offending address. The STM32 edition of
 * this header decodes all of them.
 *
 * ARMv6-M lacks all of that. It raises one fault exception, HardFault, and
 * lacks a fault status and a fault address register, so a fault here
 * arrives without a cause code or faulting address. Losing that diagnosis is a
 * real capability loss rather than a translation, and the RP2040 keeps that
 * information nowhere else.
 *
 * What remains is the exception stack frame the hardware pushes, which holds
 * the return address and xPSR of the faulting context. See <machine/frame.h>.
 * A fault handler reports that and stops.
 */

/*
 * ICSR VECTACTIVE identifies the running exception, which is the only
 * discrimination left: a fault is always exception number 3, HardFault.
 */
#include <machine/scb.h>		/* SCB_ICSR, SCB_ICSR_VECTACTIVE */

#define	EXC_HARDFAULT		3	/* The only fault ARMv6-M raises. */

struct faultframe;

void arm_fault(struct faultframe *frame, unsigned int fault_lr);
/* rp2040/panic.c. */
__attribute__((noreturn)) void fault_restart(struct faultframe *frame,
    unsigned int fault_lr);
__attribute__((noreturn)) void panic_body(char *msg);	/* kern/subr_prf.c */
void panic_release(void);

#endif	/* !_MACHINE_FAULT_H_ */
