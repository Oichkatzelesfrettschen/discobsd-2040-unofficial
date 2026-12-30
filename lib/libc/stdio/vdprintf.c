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
#include <unistd.h>

/*
 * vdprintf formats the whole result into one buffer, then writes it to fd
 * in a loop that continues after a short write. A write() error, EINTR
 * included, returns -1 with its errno, as POSIX.1-2024 gives dprintf() the
 * errors of fputc(). A write that returns 0 sets EIO, so the loop always
 * makes progress or ends. It returns the number of bytes formatted, or -1
 * with errno set when the format or a write fails.
 */
int
vdprintf(int fd, const char *fmt, va_list ap)
{
	char *buf;
	int len;
	int off;
	int saved;
	ssize_t n;

	len = vasprintf(&buf, fmt, ap);
	if (len < 0) {
		return (-1);
	}
	off = 0;
	while (off < len) {
		n = write(fd, buf + off, (size_t)(len - off));
		if (n < 0) {
			saved = errno;
			free(buf);
			errno = saved;
			return (-1);
		}
		if (n == 0) {
			free(buf);
			errno = EIO;
			return (-1);
		}
		off += (int)n;
	}
	free(buf);
	return (len);
}
