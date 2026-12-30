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
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <errno.h>

/*
 * vasprintf sizes the result with a counting pass over a copy of ap, then
 * formats into a buffer of exactly that length. vsnprintf with a NULL
 * buffer and size 0 only counts: it reports the length the format needs
 * and leaves memory unwritten.
 *
 * POSIX.1-2024 sets EOVERFLOW for a length greater than INT_MAX. An int
 * cannot carry such a length: vsnprintf returns a negative value with errno
 * EOVERFLOW (emit_bytes in doprnt.c), and that errno passes to the caller.
 * A length of INT_MAX is within the bound, so it reaches malloc, where
 * (size_t)len + 1 does not wrap. The target cannot allocate INT_MAX + 1
 * bytes and returns ENOMEM; this vsnprintf also refuses a size above
 * INT_MAX, so the second pass can succeed only up to INT_MAX - 1.
 *
 * A second pass that disagrees with the count sets EIO. On failure *strp is
 * NULL, the buffer is freed and the return value is -1.
 */
int
vasprintf(char **strp, const char *fmt, va_list ap)
{
	va_list count;
	char *buf;
	int len;
	int got;

	*strp = NULL;
	va_copy(count, ap);
	len = vsnprintf(NULL, 0, fmt, count);
	va_end(count);
	if (len < 0) {
		return (-1);
	}
	buf = malloc((size_t)len + 1);
	if (buf == NULL) {
		errno = ENOMEM;
		return (-1);
	}
	got = vsnprintf(buf, (size_t)len + 1, fmt, ap);
	if (got != len) {
		free(buf);
		errno = EIO;
		return (-1);
	}
	*strp = buf;
	return (len);
}
