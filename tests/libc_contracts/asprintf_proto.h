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

#ifndef ASPRINTF_PROTO_H
#define ASPRINTF_PROTO_H

/*
 * Host-build prototypes for the stdio functions the asprintf objects call;
 * the tree build takes them from include/stdio.h.
 */
#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>
int vasprintf(char **, const char *, va_list);
int vdprintf(int, const char *, va_list);

/*
 * The shims stand in for malloc, free, vsnprintf and write inside the
 * objects under test; asprintf_alloc_shim.c defines them and their controls.
 */
void *shim_malloc(size_t);
void shim_free(void *);
int shim_vsnprintf(char *, size_t, const char *, va_list);
ssize_t shim_write(int, const void *, size_t);

extern int alloc_fail;		/* shim_malloc returns NULL */
extern int alloc_live;		/* buffers allocated and not freed */
extern size_t alloc_last_size;	/* size of the last request */
extern int count_forced;	/* the counting pass returns count_result */
extern int count_result;
extern int count_errno;
extern int format_skew;		/* added to the formatting pass's result */
extern size_t write_limit;	/* largest write accepted; 0 is unlimited */
extern int write_fail_call;	/* this call fails once; 0 is never */
extern int write_errno;
extern int write_zero;		/* the next call returns 0 */
extern int write_calls;

#endif /* ASPRINTF_PROTO_H */
