/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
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
 * Contract test for asprintf, vasprintf, dprintf and vdprintf. The tree's
 * objects are built under db_ names so they link beside the host libc; see
 * the asprintf-contract rules in the Makefile.
 */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int db_asprintf(char **, const char *, ...);
int db_vasprintf(char **, const char *, va_list);
int db_dprintf(int, const char *, ...);
int db_vdprintf(int, const char *, va_list);
extern int alloc_fail;

static int failures;

static void
check(int condition, const char *message)
{
	if (!condition) {
		failures++;
		(void)write(2, message, strlen(message));
		(void)write(2, "\n", 1);
	}
}

static int
vasprintf_wrap(char **strp, const char *fmt, ...)
{
	va_list ap;
	int len;

	va_start(ap, fmt);
	len = db_vasprintf(strp, fmt, ap);
	va_end(ap);
	return (len);
}

static int
vdprintf_wrap(int fd, const char *fmt, ...)
{
	va_list ap;
	int len;

	va_start(ap, fmt);
	len = db_vdprintf(fd, fmt, ap);
	va_end(ap);
	return (len);
}

int
main(void)
{
	char *p;
	char big[301];
	int fds[2];
	char got[64];
	ssize_t n;
	int r;

	r = db_asprintf(&p, "%d-%s", 42, "ab");
	check(r == 5 && p != NULL && strcmp(p, "42-ab") == 0,
	    "asprintf: length and content of a formatted string");
	free(p);

	r = db_asprintf(&p, "");
	check(r == 0 && p != NULL && p[0] == '\0',
	    "asprintf: an empty format yields length 0 and an empty string");
	free(p);

	memset(big, 'x', 300);
	big[300] = '\0';
	r = db_asprintf(&p, "%s", big);
	check(r == 300 && p != NULL && strcmp(p, big) == 0,
	    "asprintf: a 300-byte result is sized exactly");
	free(p);

	p = (char *)0;
	errno = 0;
	alloc_fail = 1;
	r = db_asprintf(&p, "%s", "fail");
	alloc_fail = 0;
	check(r == -1 && p == NULL && errno == ENOMEM,
	    "asprintf: allocation failure returns -1, sets *strp NULL and errno ENOMEM");

	r = vasprintf_wrap(&p, "%c%c", 'o', 'k');
	check(r == 2 && strcmp(p, "ok") == 0,
	    "vasprintf: the va_list form formats like asprintf");
	free(p);

	check(pipe(fds) == 0, "dprintf: pipe creation failed");
	r = db_dprintf(fds[1], "v=%d\n", 7);
	check(r == 4, "dprintf: returns the number of bytes written");
	r = vdprintf_wrap(fds[1], "%s", "ab");
	check(r == 2, "vdprintf: returns the number of bytes written");
	(void)close(fds[1]);
	n = read(fds[0], got, sizeof got);
	check(n == 6 && memcmp(got, "v=7\nab", 6) == 0,
	    "dprintf and vdprintf: the pipe receives the formatted bytes in order");
	(void)close(fds[0]);

	if (failures != 0) {
		(void)write(2, "asprintf contract tests failed\n", 32);
		return (1);
	}
	(void)write(1, "asprintf contract tests passed\n", 32);
	return (0);
}
