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
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "asprintf_proto.h"

int db_asprintf(char **, const char *, ...);
int db_vasprintf(char **, const char *, va_list);
int db_dprintf(int, const char *, ...);
int db_vdprintf(int, const char *, va_list);

/* A pointer value that no call under test produces. */
static char sentinel;

static int failures;

static void
emit(int fd, const char *s)
{
	(void)write(fd, s, strlen(s));
}

static void
check(int condition, const char *message)
{
	if (!condition) {
		failures++;
		emit(2, "FAIL ");
		emit(2, message);
		emit(2, "\n");
	}
}

static void
reset(void)
{
	alloc_fail = 0;
	alloc_last_size = 0;
	count_forced = 0;
	format_skew = 0;
	write_limit = 0;
	write_fail_call = 0;
	write_errno = 0;
	write_zero = 0;
	write_calls = 0;
	errno = 0;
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

/* The bytes a pipe holds after the writer closes. */
static int
drain(int fds[2], char *out, size_t size)
{
	ssize_t n;

	(void)close(fds[1]);
	n = read(fds[0], out, size);
	(void)close(fds[0]);
	return ((int)n);
}

static void
allocation_tests(void)
{
	char *p;
	char big[301];
	int r;

	reset();
	r = db_asprintf(&p, "%d-%s", 42, "ab");
	check(r == 5 && strcmp(p, "42-ab") == 0,
	    "asprintf: length and content of a formatted string");
	check(alloc_last_size == 6,
	    "asprintf: the buffer request is the formatted length plus one");
	check(alloc_live == 1, "asprintf: a success leaves one buffer");
	shim_free(p);

	reset();
	r = db_asprintf(&p, "");
	check(r == 0 && p[0] == '\0' && alloc_last_size == 1,
	    "asprintf: an empty format yields length 0 and an empty string");
	shim_free(p);

	reset();
	memset(big, 'x', 300);
	big[300] = '\0';
	r = db_asprintf(&p, "%s", big);
	check(r == 300 && strcmp(p, big) == 0 && alloc_last_size == 301,
	    "asprintf: a 300-byte result is sized exactly");
	shim_free(p);

	reset();
	r = vasprintf_wrap(&p, "%c%c", 'o', 'k');
	check(r == 2 && strcmp(p, "ok") == 0,
	    "vasprintf: the va_list form formats like asprintf");
	shim_free(p);

	reset();
	p = &sentinel;
	alloc_fail = 1;
	r = db_asprintf(&p, "%s", "fail");
	check(r == -1 && errno == ENOMEM,
	    "asprintf: allocation failure returns -1 with ENOMEM");
	check(p == NULL, "asprintf: allocation failure sets *strp NULL");

	/* The report of a length above INT_MAX. */
	reset();
	p = &sentinel;
	count_forced = 1;
	count_result = -1;
	count_errno = EOVERFLOW;
	r = db_asprintf(&p, "%s", "long");
	check(r == -1 && errno == EOVERFLOW && p == NULL &&
	    alloc_last_size == 0 && alloc_live == 0,
	    "vasprintf: a negative counted length returns -1 with its errno "
	    "and allocates nothing");

	reset();
	p = &sentinel;
	count_forced = 1;
	count_result = INT_MAX;
	r = db_asprintf(&p, "%s", "max");
	check(r == -1 && errno == ENOMEM && p == NULL &&
	    alloc_last_size == (size_t)INT_MAX + 1,
	    "vasprintf: a length of INT_MAX is within the bound and reaches "
	    "the allocation");

	reset();
	p = &sentinel;
	format_skew = 1;
	r = db_asprintf(&p, "%s", "skew");
	check(r == -1 && errno == EIO && p == NULL,
	    "vasprintf: a disagreeing second pass returns -1 with EIO");
	check(alloc_live == 0,
	    "vasprintf: a disagreeing second pass frees the buffer");
}

static void
write_tests(void)
{
	int fds[2];
	char got[64];
	int r;

	reset();
	alloc_live = 0;
	check(pipe(fds) == 0, "dprintf: pipe creation");
	r = db_dprintf(fds[1], "v=%d\n", 7);
	check(r == 4, "dprintf: returns the number of bytes written");
	r = vdprintf_wrap(fds[1], "%s", "ab");
	check(r == 2, "vdprintf: returns the number of bytes written");
	r = drain(fds, got, sizeof got);
	check(r == 6 && memcmp(got, "v=7\nab", 6) == 0,
	    "dprintf and vdprintf: the pipe receives the bytes in order");
	check(alloc_live == 0, "vdprintf: a completed write frees the buffer");

	reset();
	alloc_live = 0;
	check(pipe(fds) == 0, "dprintf: pipe creation");
	write_limit = 3;
	r = db_dprintf(fds[1], "%s", "0123456789");
	check(r == 10 && write_calls == 4 &&
	    drain(fds, got, sizeof got) == 10 &&
	    memcmp(got, "0123456789", 10) == 0,
	    "vdprintf: short writes continue until the buffer is written");

	reset();
	alloc_live = 0;
	check(pipe(fds) == 0, "dprintf: pipe creation");
	write_limit = 2;
	write_fail_call = 2;
	write_errno = ENOSPC;
	r = db_dprintf(fds[1], "%s", "abcdef");
	check(r == -1 && errno == ENOSPC && write_calls == 2,
	    "vdprintf: a write error after a short write returns -1 with its "
	    "errno");
	check(alloc_live == 0, "vdprintf: a write error frees the buffer");
	(void)drain(fds, got, sizeof got);

	reset();
	alloc_live = 0;
	check(pipe(fds) == 0, "dprintf: pipe creation");
	write_fail_call = 1;
	write_errno = EINTR;
	r = db_dprintf(fds[1], "%s", "abc");
	check(r == -1 && errno == EINTR && write_calls == 1,
	    "vdprintf: EINTR returns -1 after one write");
	(void)drain(fds, got, sizeof got);

	reset();
	alloc_live = 0;
	check(pipe(fds) == 0, "dprintf: pipe creation");
	write_zero = 1;
	r = db_dprintf(fds[1], "%s", "abc");
	check(r == -1 && errno == EIO && write_calls == 1 && alloc_live == 0,
	    "vdprintf: a write that returns 0 ends with EIO");
	(void)drain(fds, got, sizeof got);
}

int
main(void)
{
	allocation_tests();
	write_tests();

	if (failures != 0) {
		emit(2, "asprintf contract tests failed\n");
		return (1);
	}
	emit(1, "asprintf contract tests passed\n");
	return (0);
}
