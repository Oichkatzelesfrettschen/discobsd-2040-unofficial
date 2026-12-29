/*
 * Copyright (c) 2026 GizmoBSD
 * Licensed under the BSD 3-Clause conditions in NOTICE section 1.
 */
/*
 * Tree-header shim for the strsignal/mkdtemp contract. It supplies the
 * mktemp.c errno cell (mktemp.c is built with errno renamed to
 * mktemp_test_errno) and a stat() that copies st_mode from the host helper
 * into the tree's struct stat.
 */
#include <sys/types.h>
#include <sys/stat.h>

int mktemp_test_errno;

int host_stat_mode(const char *, unsigned *, int *);

int
stat(const char *p, struct stat *sb)
{
	unsigned m = 0;
	int e = 0;
	int r = host_stat_mode(p, &m, &e);

	if (r == 0)
		sb->st_mode = (mode_t)m;
	else
		mktemp_test_errno = e;
	return r;
}
