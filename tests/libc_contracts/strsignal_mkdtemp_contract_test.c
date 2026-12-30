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
 * Contract gate for strsignal() and mkdtemp(). strsignal maps a signal
 * number through sys_siglist and returns "Unknown signal" outside 0..NSIG-1.
 * mkdtemp replaces the trailing X's, creates a directory mode 0700, and
 * returns the template it wrote. A template that does not end in six X's
 * fails with EINVAL and leaves both the template and the file system as
 * they were.
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;

static void
check(int ok, const char *what)
{
	if (!ok) {
		printf("FAIL: %s\n", what);
		failures++;
	}
}

static void
check_bad_template(const char *stem, const char *what)
{
	char tmpl[64];
	char orig[64];
	char *dir;

	snprintf(tmpl, sizeof(tmpl), "/tmp/strsignal_mkdtemp_%ld_%s",
	    (long)getpid(), stem);
	strcpy(orig, tmpl);
	errno = 0;
	dir = mkdtemp(tmpl);
	check(dir == NULL && errno == EINVAL &&
	    strcmp(tmpl, orig) == 0, what);
	if (dir != NULL)
		(void)rmdir(tmpl);
}

int
main(void)
{
	char tmpl[] = "/tmp/strsignal_mkdtemp_XXXXXX";
	char *dir;
	struct stat sb;

	check(strcmp(strsignal(SIGINT), "Interrupt") == 0, "strsignal(SIGINT)");
	check(strcmp(strsignal(0), "Signal 0") == 0, "strsignal(0)");
	check(strcmp(strsignal(NSIG), "Unknown signal") == 0, "strsignal(NSIG)");
	check(strcmp(strsignal(-1), "Unknown signal") == 0, "strsignal(-1)");

	dir = mkdtemp(tmpl);
	check(dir == tmpl, "mkdtemp returns its template");
	check(strncmp(tmpl, "/tmp/strsignal_mkdtemp_", 23) == 0, "prefix kept");
	check(strchr(tmpl, 'X') == NULL, "X's replaced");
	check(stat(tmpl, &sb) == 0 && S_ISDIR(sb.st_mode), "directory created");
	check(stat(tmpl, &sb) == 0 && (sb.st_mode & 0777) == 0700, "mode 0700");
	if (dir != NULL)
		check(rmdir(tmpl) == 0, "cleanup rmdir");

	check_bad_template("plain", "no X suffix: EINVAL");
	check_bad_template("XXXXX", "five X suffix: EINVAL");
	check_bad_template("XXXXXXz", "X's not trailing: EINVAL");

	if (failures == 0)
		printf("strsignal_mkdtemp_contract: pass\n");
	return failures ? 1 : 0;
}
