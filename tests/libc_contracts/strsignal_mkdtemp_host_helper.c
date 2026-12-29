/*
 * Copyright (c) 2026 GizmoBSD
 * Licensed under the BSD 3-Clause conditions in NOTICE section 1.
 */
/*
 * Host-side stat helper for the strsignal/mkdtemp contract. The tree's
 * struct stat is 56 bytes and the host's is 88, so this file is compiled
 * with host headers and reports only st_mode and errno through plain ints.
 * fstatat() replaces stat() so the link does not resolve to the shim.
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
		*e = errno;
		return -1;
	}
	*m = (unsigned)h.st_mode;
	*e = 0;
	return 0;
}
