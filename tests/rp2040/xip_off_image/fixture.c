/* Copyright (c) 2026 GizmoBSD
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
/*
 * Fixture for tools/verify_rp2040_xip_off_image.py: a flash routine in the
 * shape of sys/arch/rp2040/dev/flash.c.  Calls into flash before the ROM
 * takes execute-in-place down and after the second stage restores it are
 * legal, so the fixture with no macro defined has to pass.  Each macro adds
 * one defect between the two, or in a routine that never takes it down.
 */

#ifndef RAM
#define	RAM	__attribute__((noinline, section(".ramfunc")))
#endif
#define	NAKED	__attribute__((naked)) RAM

#ifdef DUP_UNIT
/* A second unit whose helper() is harmless; the first unit's calls flash. */
volatile unsigned int dup_sink;

static RAM void
helper(void)
{
	dup_sink++;
}

void
dup_entry(void)
{
	helper();
}
#else

typedef void rom_void_fn(void);
typedef void rom_program_fn(unsigned int, const void *, unsigned int);

static struct {
	rom_void_fn	*connect;
	rom_void_fn	*exit_xip;
	void		(*erase)(unsigned int, unsigned int);
	rom_program_fn	*program;
	rom_void_fn	*flush;
} flrom;

unsigned int boot2_copy[64];
volatile unsigned int sink, divisor;
void (*volatile unknown_call)(void);

struct block {
	unsigned int word[64];
};
struct block block_from, block_to;

__attribute__((noinline)) void
flash_note(void)
{
	sink++;
}

#if defined(BAD_CONNECT_ONLY) || defined(BAD_EXIT_ONLY)
/* A target of its own tells the call in the window from the one before it. */
__attribute__((noinline)) void
flash_other(void)
{
	sink += 2;
}
#endif

#ifdef BAD_MEMCPY
__attribute__((optimize("no-tree-loop-distribute-patterns"))) void *
memcpy(void *to, const void *from, __SIZE_TYPE__ n)
{
	unsigned char *d = to;
	const unsigned char *s = from;

	while (n-- != 0)
		*d++ = *s++;
	return to;
}
#endif

#ifdef BAD_SWITCH
RAM void
ram_switch(unsigned int v)
{
	switch (v) {
	case 0: sink = 11; break;
	case 1: sink += 3; break;
	case 2: sink ^= 5; break;
	case 3: sink <<= 1; break;
	case 4: sink >>= 2; break;
	case 5: sink |= 9; break;
	case 6: sink &= 6; break;
	case 7: sink -= 4; break;
	}
}
#endif

RAM void
flash_enter_xip(void)
{
	((void (*)(void))((unsigned int)boot2_copy + 1))();
}

#ifdef BAD_ORPHAN
/* Never takes XIP down, so it is judged as running with XIP off. */
RAM void
ram_orphan(void)
{
	flash_note();
}
#endif

#ifdef BAD_DUP
void dup_entry(void);

static RAM void
helper(void)
{
	flash_note();
	sink++;
}
#endif

/*
 * One routine per defect, in assembly where the instructions are the case:
 * another compiler may not choose them from C.
 */
#ifdef BAD_ADD_PC
NAKED void
ram_case(void)
{
	__asm__("ldr r3, =flash_note\n add pc, r3\n bx lr\n .ltorg");
}
#elif defined(BAD_POP_PC)
NAKED void
ram_case(void)
{
	__asm__("ldr r3, =flash_note\n push {r3}\n pop {pc}\n .ltorg");
}
#elif defined(BAD_JOIN)
NAKED void
ram_case(void)
{
	__asm__("ldr r0, =sink\n ldr r3, =divisor\n ldr r3, [r3]\n"
	    " cmp r3, #0\n beq 1f\n ldr r0, =0x10000040\n"
	    "1: ldr r0, [r0]\n bx lr\n .ltorg");
}
#elif defined(BAD_JOIN_OTHER)
NAKED void
ram_case(void)
{
	__asm__("ldr r0, =0x10000040\n ldr r3, =divisor\n ldr r3, [r3]\n"
	    " cmp r3, #0\n beq 1f\n ldr r0, =sink\n"
	    "1: ldr r0, [r0]\n bx lr\n .ltorg");
}
#elif defined(BAD_TABLE)
NAKED void
ram_case(void)
{
	__asm__("ldr r2, =0x10000128\n ldr r3, =divisor\n ldr r3, [r3]\n"
	    " ldrb r3, [r2, r3]\n bx lr\n .ltorg");
}
#elif defined(BAD_ARGUMENT)
NAKED void
ram_read(void)
{
	__asm__("ldr r0, [r0]\n bx lr");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n ldr r0, =0x10000040\n bl ram_read\n"
	    " pop {pc}\n .ltorg");
}
#elif defined(BAD_RESULT)
NAKED void
ram_where(void)
{
	__asm__("ldr r0, =0x10000040\n bx lr\n .ltorg");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n bl ram_where\n ldr r0, [r0]\n pop {pc}");
}
#elif defined(BAD_LDM)
NAKED void
ram_case(void)
{
	__asm__("ldr r0, =0x10000040\n ldmia r0!, {r1}\n bx lr\n .ltorg");
}
#elif defined(BAD_FRAME)
/* An address in the callee's dead frame aliases the caller's spilled slot. */
NAKED void
ram_frame(void)
{
	__asm__("sub sp, #12\n mov r0, sp\n add sp, #12\n bx lr");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n sub sp, #8\n ldr r3, =flrom\n ldr r3, [r3, #16]\n"
	    " str r3, [sp, #0]\n bl ram_frame\n ldr r3, [r0]\n blx r3\n"
	    " add sp, #8\n pop {pc}\n .ltorg");
}
#elif defined(BAD_NEW_ACCESS)
/* The pointer comes from memory, so the walk cannot compute its value. */
NAKED void
ram_case(void)
{
	__asm__("ldr r0, =unknown_call\n ldr r0, [r0]\n ldr r0, [r0]\n bx lr\n"
	    " .ltorg");
}
#elif defined(BAD_STORE_SLOT)
NAKED void
ram_case(void)
{
	__asm__("ldr r3, =flrom\n ldr r2, =flash_note\n str r2, [r3, #16]\n"
	    " bx lr\n .ltorg");
}
#elif defined(BAD_STALE_STACK)
/* The callee writes through the address of the caller's spilled pointer. */
NAKED void
ram_evil(void)
{
	__asm__("ldr r3, =flash_note\n str r3, [r0]\n bx lr\n .ltorg");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n sub sp, #12\n ldr r3, =flrom\n"
	    " ldr r3, [r3, #16]\n str r3, [sp, #4]\n add r0, sp, #4\n"
	    " bl ram_evil\n ldr r3, [sp, #4]\n blx r3\n add sp, #12\n"
	    " pop {pc}\n .ltorg");
}
#elif defined(BAD_BUILT_ADDRESS)
NAKED void
ram_case(void)
{
	__asm__("mov r0, #0xef\n lsl r0, r0, #24\n mvn r0, r0\n"
	    " ldr r0, [r0]\n bx lr");
}
#elif defined(BAD_UNMODELED)
NAKED void
ram_case(void)
{
	__asm__("mov r0, #1\n adc r0, r0\n bx lr");
}
#elif defined(BAD_TAIL)
/* The load is bad only through the pointer the branching caller hands over. */
NAKED void
ram_away(void)
{
	__asm__("ldr r0, [r0]\n bx lr");
}
NAKED void
ram_case(void)
{
	__asm__("ldr r0, =0x10000040\n b ram_away\n .ltorg");
}
#elif defined(BAD_FALL)
/* No return: execution runs past the end of the function. */
NAKED void
ram_case(void)
{
	__asm__("nop");
}
#elif defined(BAD_FAR)
/* Linked outside SRAM, the ROM and the XIP window. */
__attribute__((naked, section(".far"))) void
far_code(void)
{
	__asm__("bx lr");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n bl far_code\n pop {pc}");
}
#elif defined(BAD_MIDDLE)
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n bl flash_enter_xip + 2\n pop {pc}");
}
#elif defined(BAD_CALLER)
/* A constant register call outside the functions a rule names. */
NAKED void
ram_leaf(void)
{
	__asm__("bx lr");
}
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n ldr r3, =ram_leaf\n blx r3\n pop {pc}\n .ltorg");
}
#elif defined(BAD_BOOT2)
NAKED void
ram_case(void)
{
	__asm__("push {lr}\n ldr r3, =boot2_copy + 1\n blx r3\n pop {pc}\n"
	    " .ltorg");
}
#elif defined(BAD_STACK_DEPTH)
NAKED void
ram_case(void)
{
	__asm__("cmp r0, #0\n beq 1f\n push {r4}\n1: bx lr");
}
#elif defined(BAD_STACK_POINTER)
NAKED void
ram_case(void)
{
	__asm__("mov sp, r0\n bx lr");
}
#else
#define	NO_CASE
#endif

#ifdef BAD_RECURSION
/*
 * An entry that calls itself: the call into flash after the recursive one is
 * bad because that call may come back with XIP down.
 */
NAKED void
ram_again(void)
{
	__asm__("push {r4, lr}\n cmp r0, #0\n beq 1f\n bl ram_again\n"
	    " bl flash_note\n"
	    "1: ldr r4, =flrom\n ldr r3, [r4, #4]\n blx r3\n"
	    " bl flash_enter_xip\n pop {r4, pc}\n .ltorg");
}
#endif

#ifdef BAD_NOTYPE
__asm__(".pushsection .ramfunc, \"ax\"\n .thumb\n ram_untyped:\n"
    " push {lr}\n bl flash_note\n pop {pc}\n .popsection");
#endif

#ifdef BAD_VENEER_NAME
/* A linker veneer's name on a routine that is not one. */
RAM void
__x_veneer(void)
{
	flash_note();
	sink++;
}
#endif

#ifdef BAD_LATE
/* Its one caller has XIP back on; the section holds it to XIP off. */
RAM void
ram_late(void)
{
	flash_note();
}
#endif

RAM void
flash_erase(unsigned int offset)
{
	flash_note();
#ifndef BAD_EXIT_ONLY
	flrom.connect();
#endif
#ifndef BAD_CONNECT_ONLY
	flrom.exit_xip();
#endif
	sink = *(volatile unsigned int *)0x18000028UL;
	sink = *(volatile unsigned int *)0x14000000UL;
#if defined(BAD_CONNECT_ONLY) || defined(BAD_EXIT_ONLY)
	flash_other();
#endif
#ifndef NO_CASE
	ram_case();
#endif
#ifdef BAD_DUP
	helper();
#endif
#ifdef BAD_HELPER
	flash_note();
#endif
#ifdef BAD_SWITCH
	ram_switch(offset);
#endif
#ifdef BAD_DIVIDE
	sink = offset / divisor;
#endif
#ifdef BAD_MEMCPY
	block_to = block_from;
#endif
#ifdef BAD_LITERAL
	sink = *(volatile unsigned int *)0x10001234UL;
#endif
#ifdef BAD_ROMDATA
	flrom.program(offset, (const void *)0x10001234UL, 256);
#endif
#ifdef BAD_INDIRECT
	unknown_call();
#endif
#ifdef BAD_TRAP
	__asm__ volatile("svc #0");
#endif
	flrom.erase(offset, 4096);
	flrom.flush();
#ifdef BAD_RETURNS_OFF
	if (divisor != 0)
#endif
	flash_enter_xip();
#ifdef BAD_LATE
	ram_late();
#endif
#ifndef BAD_RETURNS_OFF
	flash_note();
#endif
}

/* The entry runs from flash and keeps flash_erase() and its slots linked. */
void
entry(void)
{
	flrom.connect = unknown_call;
	flrom.exit_xip = unknown_call;
	flrom.flush = unknown_call;
	flash_erase(sink);
#ifdef BAD_DUP
	dup_entry();
#endif
#ifdef BAD_VENEER_NAME
	__x_veneer();
#endif
#ifdef BAD_RECURSION
	ram_again();
#endif
#ifdef BAD_ORPHAN
	ram_orphan();
#endif
}
#endif
