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
 * Tree-header shim for the strsignal/mkdtemp contract. The build renames
 * stat and errno, so this file defines the errno cell the tree sources see
 * and a stat that copies st_mode from the host helper into the tree's
 * struct stat. _gettemp() takes ENOENT from that stat to mean a free name.
 * mkdir counts its calls and fails the next one on request: with EEXIST
 * (mkdir_refusal 1, cleared after one call) or with EACCES (mkdir_refusal 2).
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

int errno;

int host_stat_mode(const char *, unsigned *, int *);
int host_mkdir(const char *, unsigned);

int mkdir_refusal;
int mkdir_calls;

int
stat(const char *p, struct stat *sb)
{
	unsigned m = 0;
	int absent = 0;
	int r = host_stat_mode(p, &m, &absent);

	if (r == 0)
		sb->st_mode = (mode_t)m;
	else
		errno = absent ? ENOENT : EIO;
	return r;
}

int
mkdir(const char *p, mode_t mode)
{
	int r;

	mkdir_calls++;
	if (mkdir_refusal == 1) {
		mkdir_refusal = 0;
		errno = EEXIST;
		return -1;
	}
	if (mkdir_refusal == 2) {
		errno = EACCES;
		return -1;
	}
	r = host_mkdir(p, (unsigned)mode);
	if (r != 0) {
		errno = r == 1 ? EEXIST : EIO;
		return -1;
	}
	return 0;
}
