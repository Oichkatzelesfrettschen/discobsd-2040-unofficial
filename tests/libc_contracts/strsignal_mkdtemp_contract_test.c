/*
 * Copyright (c) 2026 GizmoBSD
 * Licensed under the BSD 3-Clause conditions in NOTICE section 1.
 */
/*
 * Contract gate for strsignal() and mkdtemp(). strsignal maps a signal
 * number through sys_siglist and returns "Unknown signal" outside 0..NSIG-1.
 * mkdtemp replaces the trailing X's, creates a directory mode 0700, and
 * returns the template it wrote.
 */
#include <sys/types.h>
#include <sys/stat.h>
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

	if (failures == 0)
		printf("strsignal_mkdtemp_contract: pass\n");
	return failures ? 1 : 0;
}
