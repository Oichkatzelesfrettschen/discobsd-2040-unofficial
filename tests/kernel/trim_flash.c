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
 * The flash side of trim_order_test.c: the production driver text of
 * dev/flash.c over the NOR model of tests/rp2040/flash_checkpoint, which
 * this file includes with its scenarios left uncalled. The model includes
 * host headers and the kernel-side test includes the kernel's, so the two
 * meet only through trim_flash.h (tests/kernel/hostkern.h states why).
 *
 * tf_reset() discards the driver's RAM state and opens the device again, so
 * the root returns to its last checkpoint. tf_save() and tf_restore() copy
 * the root region, which lets the test rebuild any prefix of a recorded
 * request sequence.
 */

/*
 * While refuse is set the model answers every erase and program with -1, as
 * flash_erase() and flash_program() of dev/flash.c do for a request that
 * flash_write_admitted() refuses, and leaves the chip as it was. A refusal
 * that ends after one request would be absorbed: the journal retries on
 * another block.
 */
static int refuse;
#define	MODEL_ERASE_HOOK(offset, len)		\
	do { if (refuse) return -1; } while (0)
#define	MODEL_PROGRAM_HOOK(offset, data, len)	\
	do { if (refuse) return -1; } while (0)

#define	main	flash_checkpoint_main
#include "flash_checkpoint_test.c"
#undef	main

#include "trim_flash.h"

static u_char saved[FLASH_FS_BYTES];

void
tf_reset(void)
{
	power_cycle("trim-order");
}

int
tf_read(unsigned blkno, unsigned char *data)
{
	return transfer(ROOT_DEV, B_READ, (daddr_t)blkno, data);
}

int
tf_write(unsigned blkno, const unsigned char *data)
{
	u_char copy[DEV_BSIZE];

	memcpy(copy, data, sizeof(copy));
	return transfer(ROOT_DEV, 0, (daddr_t)blkno, copy);
}

int
tf_ioctl(unsigned cmd, void *addr, int flag)
{
	return flioctl(ROOT_DEV, cmd, (caddr_t)addr, flag);
}

int
tf_mapped(unsigned blkno)
{
	dhara_error_t err = DHARA_E_NONE;
	dhara_page_t where;

	return dhara_map_find(&flmap, blkno, &where, &err) == 0;
}

unsigned
tf_live(void)
{
	return (unsigned)dhara_map_size(&flmap);
}

void
tf_refuse(int on)
{
	refuse = on;
}

/* Breaches of the NOR contract and refused opens. */
unsigned
tf_faults(void)
{
	return (unsigned)model_faults + (unsigned)failures;
}

void
tf_save(void)
{
	memcpy(saved, nor + FLASH_FS_OFFSET, sizeof(saved));
}

void
tf_restore(void)
{
	memcpy(nor + FLASH_FS_OFFSET, saved, sizeof(saved));
	tf_reset();
}

static uint32_t
word(const u_char *p, size_t offset)
{
	return (uint32_t)p[offset] | (uint32_t)p[offset + 1] << 8 |
	    (uint32_t)p[offset + 2] << 16 | (uint32_t)p[offset + 3] << 24;
}

/*
 * Write the image as tools/flashimg does: every block except the free ones
 * that do not chain the free list. The superblock of the unpartitioned
 * 2.11BSD filesystem is block 0, with nfree and free[200] at bytes 16 and
 * 20; each chain block holds its own nfree and 200 entries.
 */
int
tf_load(const char *path, unsigned *units, unsigned *skipped)
{
	static u_char image[FLASH_FS_BYTES], skip[FLASH_FS_BYTES / DEV_BSIZE];
	const u_char *list = image;
	uint32_t nfree, b, i;
	size_t n, first = 20;
	unsigned blkno;
	FILE *f;

	fresh_chip("trim-order");
	memset(image, 0, sizeof(image));
	memset(skip, 0, sizeof(skip));
	f = fopen(path, "rb");
	if (f == NULL)
		return -1;
	n = fread(image, 1, sizeof(image), f);
	fclose(f);
	*units = (unsigned)((n + DEV_BSIZE - 1) / DEV_BSIZE);
	nfree = word(image, 16);
	while (nfree != 0 && nfree <= 200) {
		for (i = 1; i < nfree; i++) {
			b = word(list, first + 4 * i);
			if (b < *units)
				skip[b] = 1;
		}
		b = word(list, first);
		if (b == 0 || b >= *units)
			break;
		list = image + (size_t)b * DEV_BSIZE;
		nfree = word(list, 0);
		first = 4;
	}
	*skipped = 0;
	for (blkno = 0; blkno < *units; blkno++) {
		if (skip[blkno]) {
			(*skipped)++;
			continue;
		}
		if (tf_write(blkno, image + (size_t)blkno * DEV_BSIZE) != 0)
			return -1;
	}
	return checkpoint();
}
