/*
 * Copyright (c) 2026 GizmoBSD
 * Licensed under the BSD 3-Clause conditions in NOTICE section 1.
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <unistd.h>

/* _gettemp() in mktemp.c replaces the trailing X's and reports a free name. */
int _gettemp(char *as, int *doopen);

char *
mkdtemp(char *as)
{
	if (!_gettemp(as, (int *)NULL))
		return (char *)NULL;
	if (mkdir(as, 0700) == -1)
		return (char *)NULL;
	return as;
}
