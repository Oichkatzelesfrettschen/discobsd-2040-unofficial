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
	flrom.connect();
	flrom.exit_xip();
	sink = *(volatile unsigned int *)0x18000028UL;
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
	flash_enter_xip();
#ifdef BAD_LATE
	ram_late();
#endif
	flash_note();
}

/* The entry runs from flash and keeps flash_erase() and its slots linked. */
void
entry(void)
{
	flrom.connect = unknown_call;
	flrom.exit_xip = unknown_call;
	flrom.flush = unknown_call;
	flash_erase(sink);
#ifdef BAD_ORPHAN
	ram_orphan();
#endif
}
