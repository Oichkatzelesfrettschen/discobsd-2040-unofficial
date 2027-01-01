/* See LICENSE file for copyright and license details. */
/* LICENSE: usr.bin/textbox/LICENSE (sbase, MIT/X). */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "compat.h"

static int ret = 0;
/* POSIX CRC, most significant bit first. Each entry advances four
 * bits through polynomial 0x04c11db7, without a reflected input. */
static const uint32_t crctab[16] = {
	0x00000000, 0x04c11db7, 0x09823b6e, 0x0d4326d9,
	0x130476dc, 0x17c56b6b, 0x1a864db2, 0x1e475005,
	0x2608edb8, 0x22c9f00f, 0x2f8ad6d6, 0x2b4bcb61,
	0x350c9b64, 0x31cd86d3, 0x3c8ea00a, 0x384fbdbd
};

static uint32_t
crcbyte(uint32_t crc, unsigned char byte)
{
	crc ^= (uint32_t)byte << 24;
	crc = (crc << 4) ^ crctab[crc >> 28];
	return (crc << 4) ^ crctab[crc >> 28];
}

static void
cksum(int fd, const char *s)
{
	ssize_t n;
	size_t len = 0, i;
	uint32_t ck = 0;
	unsigned char buf[BUFSIZ];

	while ((n = read(fd, buf, sizeof(buf))) > 0) {
		for (i = 0; i < (size_t)n; i++)
			ck = crcbyte(ck, buf[i]);
		len += n;
	}
	if (n < 0) {
		weprintf("read %s:", s ? s : "<stdin>");
		ret = 1;
		return;
	}

	for (i = len; i; i >>= 8)
		ck = crcbyte(ck, (unsigned char)i);

	printf("%lu %lu", (unsigned long)~ck, (unsigned long)len);
	if (s) {
		putchar(' ');
		fputs(s, stdout);
	}
	putchar('\n');
}

static void
usage(void)
{
	eprintf("usage: %s [file ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
	int fd;

	ARGBEGIN {
	default:
		usage();
	} ARGEND

	if (!argc) {
		cksum(0, NULL);
	} else {
		for (; *argv; argc--, argv++) {
			if (!strcmp(*argv, "-")) {
				*argv = "<stdin>";
				fd = 0;
			} else if ((fd = open(*argv, O_RDONLY)) < 0) {
				weprintf("open %s:", *argv);
				ret = 1;
				continue;
			}
			cksum(fd, *argv);
			if (fd != 0)
				close(fd);
		}
	}

	ret |= fshut(stdout, "<stdout>");

	return ret;
}
