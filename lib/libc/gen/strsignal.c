/*
 * Copyright (c) 2026 GizmoBSD
 * Licensed under the BSD 3-Clause conditions in NOTICE section 1.
 */
#include <signal.h>
#include <string.h>

/* sys_siglist is the table psignal() indexes; NSIG bounds the valid numbers. */
extern char *sys_siglist[];

char *
strsignal(int sig)
{
	if (sig < 0 || sig >= NSIG)
		return "Unknown signal";
	return sys_siglist[sig];
}
