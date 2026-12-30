/*
 * Copyright (c) 1987 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>

#define	YES	1
#define	NO	0

int _gettemp(char *as, int *doopen, int domkdir);

/*
 * Replace the trailing X's of the template and claim the name: open the
 * file when doopen is given, make the directory when domkdir is set, and
 * otherwise report a name that stat() does not find. The scan for X's
 * stops at the first byte of the template. On failure the result is NO,
 * errno is set and the template's directory part is intact.
 */
int
_gettemp(char *as, int *doopen, int domkdir)
{
	register char	*start, *trv;
	struct stat	sbuf;
	u_int	pid;
	int	rv;

	pid = getpid();

	/* extra X's get set to 0's */
	for (trv = as; *trv; ++trv);
	while (trv > as && trv[-1] == 'X') {
		*--trv = (pid % 10) + '0';
		pid /= 10;
	}

	/*
	 * check for write permission on target directory; if you have
	 * six X's and you can't write the directory, this will run for
	 * a *very* long time.
	 */
	for (start = trv; trv > as && *trv != '/'; --trv);
	if (*trv == '/') {
		if (trv == as)
			rv = stat("/", &sbuf);
		else {
			*trv = '\0';
			rv = stat(as, &sbuf);
			*trv = '/';
		}
		if (rv)
			return(NO);
		if ((sbuf.st_mode & S_IFMT) != S_IFDIR) {
			errno = ENOTDIR;
			return(NO);
		}
	}
	else if (stat(".", &sbuf) == -1)
		return(NO);

	for (;;) {
		if (doopen) {
		    if ((*doopen = open(as, O_CREAT|O_EXCL|O_RDWR, 0600)) >= 0)
			return(YES);
		    if (errno != EEXIST)
			return(NO);
		}
		else if (domkdir) {
		    if (mkdir(as, 0700) == 0)
			return(YES);
		    if (errno != EEXIST)
			return(NO);
		}
		else if (stat(as, &sbuf))
			return(errno == ENOENT ? YES : NO);

		/* tricky little algorithm for backward compatibility */
		for (trv = start;;) {
			if (!*trv) {
				errno = EEXIST;
				return(NO);
			}
			if (*trv == 'z')
				*trv++ = 'a';
			else {
				if (isdigit(*trv))
					*trv = 'a';
				else
					++*trv;
				break;
			}
		}
	}
	/*NOTREACHED*/
}

int
mkstemp(char *as)
{
	int	fd;

	return (_gettemp(as, &fd, 0) ? fd : -1);
}

char *
mktemp(char *as)
{
	return(_gettemp(as, (int *)NULL, 0) ? as : (char *)NULL);
}
