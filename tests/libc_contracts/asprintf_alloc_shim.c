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
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "asprintf_proto.h"

/* A request above this size fails, as it does on the target. */
#define ALLOC_CEILING	((size_t)1 << 20)

int alloc_fail;
int alloc_live;
size_t alloc_last_size;
int count_forced;
int count_result;
int count_errno;
int format_skew;
size_t write_limit;
int write_fail_call;
int write_errno;
int write_zero;
int write_calls;

/*
 * The slack keeps a request one byte short from corrupting the host heap, so
 * the size check reports it.
 */
void *
shim_malloc(size_t n)
{
	void *p;

	alloc_last_size = n;
	if (alloc_fail || n > ALLOC_CEILING) {
		return (NULL);
	}
	p = malloc(n + 8);
	if (p != NULL) {
		alloc_live++;
	}
	return (p);
}

/* errno is overwritten so that a caller's saved errno is what survives. */
void
shim_free(void *p)
{
	if (p != NULL) {
		alloc_live--;
	}
	free(p);
	errno = EPERM;
}

int
shim_vsnprintf(char *s, size_t n, const char *fmt, va_list ap)
{
	if (s == NULL && count_forced) {
		errno = count_errno;
		return (count_result);
	}
	if (s == NULL) {
		return (vsnprintf(s, n, fmt, ap));
	}
	return (vsnprintf(s, n, fmt, ap) + format_skew);
}

ssize_t
shim_write(int fd, const void *buf, size_t n)
{
	write_calls++;
	if (write_calls == write_fail_call) {
		errno = write_errno;
		return (-1);
	}
	if (write_zero) {
		write_zero = 0;
		return (0);
	}
	if (write_limit != 0 && n > write_limit) {
		n = write_limit;
	}
	return (write(fd, buf, n));
}
