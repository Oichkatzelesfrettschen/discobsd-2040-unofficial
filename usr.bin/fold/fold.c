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

int
main(int argc, char **argv)
{
	unsigned long width = 80;
	int bytes = 0;

	while (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
		const char *p = *++argv + 1;
		char *end;
		argc--;
		if (strcmp(p, "-") == 0)
			break;
		while (*p == 'b') {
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
			fputs("usage: fold [-b] [-w width] [file ...]\n", stderr);
			return 1;
		}
		width = (unsigned long)value;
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
		while ((c = fgetc(fp)) != EOF) {
			col = advance(col, c, bytes);
			if (col > width) {
				if (fputc('\n', stdout) == EOF)
					goto output_error;
				col = advance(0, c, bytes);
			}
			if (fputc(c, stdout) == EOF)
				goto output_error;
		}
		if (ferror(fp)) {
			perror(name ? name : "fold");
			return 1;
		}
		if (fp != stdin)
			fclose(fp);
	} while (*file && *++file);
	if (fflush(stdout) == 0 && !ferror(stdout))
		return 0;
output_error:
	perror("fold");
	return 1;
}
