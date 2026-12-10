/*-
 * Copyright (c) 1990 The Regents of the University of California.
 * All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Hugh Smith at The University of Guelph.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
#ifdef CROSS
#   include <sys/types.h>
#   include <sys/select.h>
#   include <sys/stat.h>
#   include <sys/time.h>
#   include <sys/fcntl.h>
#   include <stdint.h>
#   include <stdio.h>
#   include <fcntl.h>
#   include <unistd.h>
#   include <errno.h>
#else
#   include <sys/param.h>
#   include <sys/stat.h>
#   include <sys/dir.h>
#   include <sys/time.h>
#   include <stdio.h>
#   include <unistd.h>
#   include <errno.h>
#   include <fcntl.h>
#endif
#include <string.h>
#include "archive.h"
#include "extern.h"

static int
current_member(const struct stat *sb)
{
	return (stored_date(sb->st_mtime) >= chdr.date);
}

/* Open an existing output only for an explicit update; never truncate on open. */
static int
open_member(const char *file, int afd, int *keep)
{
	struct stat leaf, sb, input;
	int fd, saved_errno;

	*keep = 0;
	fd = open(file, O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW, 0200);
	if (fd >= 0 || errno != EEXIST || !(options & AR_U))
		return (fd);
	if (lstat(file, &leaf) < 0)
		return (-1);
	if (!S_ISREG(leaf.st_mode)) {
		errno = EINVAL;
		return (-1);
	}
	if (current_member(&leaf)) {
		*keep = 1;
		return (-1);
	}
	fd = open(file, O_WRONLY|O_NOFOLLOW|O_NONBLOCK|O_NOCTTY);
	if (fd < 0)
		return (-1);
	if (fstat(fd, &sb) < 0 || fstat(afd, &input) < 0)
		goto fail;
	if (!S_ISREG(sb.st_mode) || sb.st_dev != leaf.st_dev ||
	    sb.st_ino != leaf.st_ino || sb.st_nlink != 1 ||
	    sb.st_uid != getuid() || (sb.st_mode & (S_ISUID | S_ISGID)) ||
	    (sb.st_dev == input.st_dev && sb.st_ino == input.st_ino)) {
		errno = EPERM;
		goto fail;
	}
	if (current_member(&sb)) {
		*keep = 1;
		goto fail;
	}
	if (ftruncate(fd, 0) == 0)
		return (fd);
fail:
	saved_errno = errno;
	(void)close(fd);
	errno = saved_errno;
	return (-1);
}

/*
 * extract --
 *	Extract files from the named archive - if member names given only
 *	extract those members otherwise extract all members.  If 'o' option
 *	selected modify date of newly created file to be same as archive
 *	members date otherwise date is time of extraction.  Does not modify
 *	archive.
 */
int
extract(char **argv)
{
	register int afd, all, tfd;
	struct timeval tv[2];
	int keep, failed = 0;
	CF cf;
	char *file;

	tv[0].tv_usec = tv[1].tv_usec = 0;

	afd = open_archive(O_RDONLY);

	/* Read from an archive, write to disk; pad on read. */
	SETCF(afd, archive, 0, NULL, RPAD);
	for (all = !*argv; get_arobj(afd);) {
		if (chdr.name[0] == '\0' || strchr(chdr.name, '/') != NULL ||
		    strcmp(chdr.name, ".") == 0 || strcmp(chdr.name, "..") == 0) {
			(void)fprintf(stderr, "ar: unsafe member name %s.\n",
			    chdr.name);
			skip_arobj(afd);
			continue;
		}
		if (all)
			file = chdr.name;
		else if (!(file = files(argv))) {
			skip_arobj(afd);
			continue;
		}

		tfd = open_member(file, afd, &keep);
		if (tfd < 0) {
			if (!keep) {
				(void)fprintf(stderr, "ar: %s: %s.\n",
				    file, strerror(errno));
				failed = 1;
			}
			skip_arobj(afd);
			continue;
		}

		if (options & AR_V)
			(void)printf("x - %s\n", file);

		cf.wfd = tfd;
		cf.wname = file;
		copy_ar(&cf, chdr.size, chdr.lname);

		if (fchmod(tfd, (short)chdr.mode & 0777)) {
			(void)fprintf(stderr, "ar: %s: chmod: %s\n",
			    file, strerror(errno));
		}
		if (options & AR_O) {
			/*
			 * The kernel reads the count 4294967295 as "leave this
			 * time alone" and reports success, while the 64-bit
			 * view of time refuses it, so ar reports it and does
			 * not call, as it reports a failed utimes.
			 */
			tv[0].tv_sec = tv[1].tv_sec = (time_t)chdr.date;
			if (chdr.date == AR_DATE_MAX) {
				(void)fprintf(stderr,
				    "ar: %s: utimes: time %lu cannot be stored\n",
				    file, chdr.date);
			} else if (futimes(tfd, tv)) {
				(void)fprintf(stderr, "ar: %s: utimes: %s\n",
				    file, strerror(errno));
			}
		}
		(void)close(tfd);
		if (!all && !*argv)
			break;
	}
	close_archive(afd);

	if (*argv) {
		orphans(argv);
		return(1);
	}
	return(failed);
}
