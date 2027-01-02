/*-
 * Copyright (c) 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Kevin Ruddy.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A positive long width leaves room for a tab step in unsigned long. */
static unsigned long
advance(unsigned long col, int c, int bytes)
{
	if (c == '\n')
		return 0;
	if (!bytes) {
		if (c == '\r')
			return 0;
		if (c == '\b')
			return col ? col - 1 : 0;
		if (c == '\t')
			return (col + 8) & ~7UL;
	}
	return col + 1;
}

/* Only bytes following a possible break need storage. Repeated
 * backspaces can make this suffix arbitrarily long at constant width. */
#define PENDING_MAX 2048

int
main(int argc, char **argv)
{
	unsigned long width = 80;
	int bytes = 0, spaces = 0;

	while (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
		const char *p = *++argv + 1;
		char *end;
		argc--;
		if (strcmp(p, "-") == 0)
			break;
		while (*p == 'b' || *p == 's') {
			if (*p == 's')
				spaces = 1;
			else
				bytes = 1;
			p++;
		}
		if (!*p)
			continue;
		if (*p == 'w') {
			p++;
			if (!*p && argc > 1) {
				p = *++argv;
				argc--;
			}
		}
		errno = 0;
		long value = strtol(p, &end, 10);
		if (*p < '0' || *p > '9' || value <= 0 || *end || errno) {
			fputs("usage: fold [-bs] [-w width] [file ...]\n", stderr);
			return 1;
		}
		width = (unsigned long)value;
	}

	unsigned char *pending = spaces ? malloc(PENDING_MAX) : NULL;
	if (spaces && !pending) {
		perror("fold");
		return 1;
	}
	char **file = argv + 1;
	do {
		const char *name = *file;
		FILE *fp = !name || strcmp(name, "-") == 0 ? stdin : fopen(name, "r");
		unsigned long col = 0;
		int c;

		if (!fp) {
			perror(name);
			return 1;
		}
		int used = -1, blank = 0;
		for (;;) {
			c = fgetc(fp);
			/* A backspace or CR vetoes the preceding blank. A negative
			 * count streams directly, zero starts a deferred suffix. */
			if (c == EOF || c == '\n' ||
			    (blank && (bytes || (c != '\b' && c != '\r')))) {
				if (used > 0 && fwrite(pending, 1, used, stdout) != (size_t)used)
					goto output_error;
				if (c == EOF)
					break;
				used = c == '\n' ? -1 : 0;
			}
			col = advance(col, c, bytes);
			while (col > width) {
				if (fputc('\n', stdout) == EOF)
					goto output_error;
				if (used <= 0) {
					used = -1;
					col = advance(0, c, bytes);
					break;
				}
				/* The suffix starts after the last eligible break. Replay
				 * from zero preserves or reduces its column. */
				col = 0;
				for (int i = 0; i < used; i++) {
					col = advance(col, pending[i], bytes);
					if (fputc(pending[i], stdout) == EOF)
						goto output_error;
				}
				used = -1;
				col = advance(col, c, bytes);
			}
			blank = spaces && (c == ' ' || c == '\t');
			if (used < 0) {
				if (fputc(c, stdout) == EOF)
					goto output_error;
			} else if (used == PENDING_MAX) {
				fputs("fold: pending word too long\n", stderr);
				return 1;
			} else
				pending[used++] = (unsigned char)c;
		}
		if (ferror(fp)) {
			perror(name ? name : "fold");
			return 1;
		}
		if (fp != stdin)
			fclose(fp);
	} while (*file && *++file);
	free(pending);
	if (fflush(stdout) == 0 && !ferror(stdout))
		return 0;
output_error:
	perror("fold");
	return 1;
}
