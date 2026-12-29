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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <errno.h>

/*
 * vasprintf sizes the result with a counting pass over a copy of ap, then
 * formats into a buffer of exactly that length. vsnprintf with a NULL
 * buffer and size 0 writes no output bytes and returns the length the
 * format needs. On failure *strp is NULL and the return value is -1.
 */
int
vasprintf(char **strp, const char *fmt, va_list ap)
{
	va_list count;
	char *buf;
	int len;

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
	(void)vsnprintf(buf, (size_t)len + 1, fmt, ap);
	*strp = buf;
	return (len);
}
