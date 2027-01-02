/*	$OpenBSD: strtonum.c,v 1.7 2013/04/17 18:40:58 tedu Exp $	*/

/*
 * Copyright (c) 2004 Ted Unangst and Todd Miller
 * All rights reserved.
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */
/*
 * Adapted from sbase's libutil/strtonum.c: this libc has no strtoll(3)
 * or "long long", so the range narrows to strtol(3)'s long -- ample
 * for the byte counts and line numbers these tools bound -- and the
 * enstrtonum status indirection drops since every caller here exits 1.
 */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "compat.h"

#define	INVALID		1
#define	TOOSMALL	2
#define	TOOLARGE	3

long
strtonum(const char *numstr, long minval, long maxval, const char **errstrp)
{
	long lval = 0;
	int error = 0;
	char *ep;
	struct errval {
		const char *errstr;
		int err;
	} ev[4] = {
		{ NULL,		0 },
		{ "invalid",	EINVAL },
		{ "too small",	ERANGE },
		{ "too large",	ERANGE },
	};

	ev[0].err = errno;
	errno = 0;
	if (minval > maxval) {
		error = INVALID;
	} else {
		lval = strtol(numstr, &ep, 10);
		if (numstr == ep || *ep != '\0')
			error = INVALID;
		else if ((lval == LONG_MIN && errno == ERANGE) || lval < minval)
			error = TOOSMALL;
		else if ((lval == LONG_MAX && errno == ERANGE) || lval > maxval)
			error = TOOLARGE;
	}
	if (errstrp != NULL)
		*errstrp = ev[error].errstr;
	errno = ev[error].err;
	if (error)
		lval = 0;

	return lval;
}

long
estrtonum(const char *numstr, long minval, long maxval)
{
	const char *errstr;
	long lval;

	lval = strtonum(numstr, minval, maxval, &errstr);
	if (errstr)
		eprintf("strtonum %s: %s\n", numstr, errstr);
	return lval;
}

/* A valid list has at least one separator between successive numbers.
 * Allocate once for that upper bound. A single stop repeats indefinitely. */
size_t
parse_tablist(const char *s, size_t **stops)
{
	size_t n = 0, limit = strlen(s) / 2 + 1;
	if (limit > SIZE_T_MAX / sizeof **stops ||
	    (*stops = malloc(limit * sizeof **stops)) == NULL)
		eprintf("tablist too long\n");
	for (;;) {
		char *end;
		errno = 0;
		long value = strtol(s, &end, 10);
		if (*s < '0' || *s > '9' || errno || value <= 0 ||
		    (n && (size_t)value <= (*stops)[n - 1]))
			eprintf("invalid tablist\n");
		(*stops)[n++] = (size_t)value;
		if (!*end)
			return n;
		if (*end != ',' && *end != ' ' && *end != '\t')
			eprintf("invalid tablist\n");
		s = end + 1;
		while (*s == ' ' || *s == '\t')
			s++;
	}
}
