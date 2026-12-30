/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Host-side stat helper for the strsignal/mkdtemp contract. The tree's
 * struct stat is 56 bytes and the host's is 88, so this file is compiled
 * with host headers and reports only st_mode, and whether a failure is
 * ENOENT, through plain ints. It calls fstatat(), so it depends on no
 * symbol the contract renames. host_mkdir() makes a directory and reports a
 * failure as 1 for EEXIST and 2 for any other error.
 */
#define _GNU_SOURCE
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

int
host_stat_mode(const char *p, unsigned *m, int *e)
{
	struct stat h;

	if (fstatat(AT_FDCWD, p, &h, 0) == -1) {
		*e = errno == ENOENT;
		return -1;
	}
	*m = (unsigned)h.st_mode;
	*e = 0;
	return 0;
}

int
host_mkdir(const char *p, unsigned mode)
{
	if (mkdirat(AT_FDCWD, p, (mode_t)mode) == 0)
		return 0;
	return errno == EEXIST ? 1 : 2;
}
