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
 * they were. The scan for X's stays inside the template; a name mkdir()
 * reports as existing is passed over for the next one; every other failure
 * returns NULL with errno set and the directory part of the template intact.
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

/* The mkdir of strsignal_mkdtemp_host_stat.c: its call count and refusals. */
extern int mkdir_refusal;
extern int mkdir_calls;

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

static void
check_failures_and_retry(void)
{
	char bare[8] = "XXXXXXX";	/* bare[0] stands ahead of the template */
	char tmpl[64];
	char orig[64];
	char *dir;
	struct stat sb;

	/* A template of six X's and nothing else, made in the working directory. */
	check(chdir("/tmp") == 0, "chdir /tmp");
	dir = mkdtemp(bare + 1);
	check(bare[0] == 'X', "the byte ahead of a bare template is left alone");
	check(dir == bare + 1 && stat(bare + 1, &sb) == 0 &&
	    S_ISDIR(sb.st_mode), "a bare six-X template names a directory");
	if (dir != NULL)
		(void)rmdir(bare + 1);

	/* mkdir() finds the first name taken: the next name is tried. */
	snprintf(tmpl, sizeof(tmpl), "/tmp/strsignal_mkdtemp_r_XXXXXX");
	mkdir_calls = 0;
	mkdir_refusal = 1;
	dir = mkdtemp(tmpl);
	check(dir == tmpl && mkdir_calls == 2 && stat(tmpl, &sb) == 0 &&
	    S_ISDIR(sb.st_mode), "a name that exists is passed over");
	if (dir != NULL)
		(void)rmdir(tmpl);

	/* mkdir() fails for another reason: NULL, its errno, one attempt. */
	snprintf(tmpl, sizeof(tmpl), "/tmp/strsignal_mkdtemp_a_XXXXXX");
	mkdir_calls = 0;
	mkdir_refusal = 2;
	errno = 0;
	dir = mkdtemp(tmpl);
	check(dir == NULL && errno == EACCES && mkdir_calls == 1,
	    "a mkdir failure other than EEXIST ends the search with its errno");
	mkdir_refusal = 0;

	/* The parent is a file. */
	snprintf(tmpl, sizeof(tmpl), "/etc/passwd/aXXXXXX");
	mkdir_calls = 0;
	errno = 0;
	dir = mkdtemp(tmpl);
	check(dir == NULL && errno == ENOTDIR && mkdir_calls == 0,
	    "a parent that is not a directory: ENOTDIR");
	check(strncmp(tmpl, "/etc/passwd/a", 13) == 0,
	    "the directory part survives a refused parent");

	/* The parent is absent. */
	snprintf(tmpl, sizeof(tmpl), "/tmp/strsignal_mkdtemp_%ld_absent/aXXXXXX",
	    (long)getpid());
	strcpy(orig, tmpl);
	errno = 0;
	dir = mkdtemp(tmpl);
	check(dir == NULL && errno == ENOENT, "an absent parent: ENOENT");
	check(strncmp(tmpl, orig, strlen(orig) - 6) == 0,
	    "the directory part survives an absent parent");

	/* The root directory as parent reaches mkdir(). */
	snprintf(tmpl, sizeof(tmpl), "/XXXXXX");
	mkdir_calls = 0;
	mkdir_refusal = 2;
	dir = mkdtemp(tmpl);
	check(dir == NULL && mkdir_calls == 1 && tmpl[0] == '/',
	    "a template in the root directory reaches mkdir");
	mkdir_refusal = 0;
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

	check_failures_and_retry();

	if (failures == 0)
		printf("strsignal_mkdtemp_contract: pass\n");
	return failures ? 1 : 0;
}
