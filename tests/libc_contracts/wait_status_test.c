/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * The W* macros of the tree's <sys/wait.h> applied to int and union wait
 * rvalues. This unit is built against the tree headers; a host <sys/wait.h>
 * would accept the same expressions and prove nothing about the tree.
 */
#include <sys/types.h>
#include <sys/wait.h>

void wait_status_contract(void (*check)(int, const char *));

static unsigned int calls;

static int
next_int(int status)
{
	calls++;
	return status;
}

static union wait
next_union(int status)
{
	union wait value;

	calls++;
	value.w_status = status;
	return value;
}

#define EXITED		0x0300		/* exit(3) */
#define SIGNALED	0x008b		/* signal 11 with a core */
#define STOPPED		0x137f		/* stopped by signal 19 */
#define CLEAN		0x0000		/* exit(0) */
#define NOCORE		0x000b		/* signal 11 without a core */
#define EXITMAX		0xff00		/* exit(255) */

#define BOTH(macro, status, expected) do {				\
	calls = 0;							\
	check(macro(next_int(status)) == (expected),			\
	    #macro "(" #status ") on an int rvalue");			\
	check(calls == 1, #macro " evaluates an int argument once");	\
	calls = 0;							\
	check(macro(next_union(status)) == (expected),			\
	    #macro "(" #status ") on a union wait rvalue");		\
	check(calls == 1, #macro " evaluates a union argument once");	\
} while (0)

void
wait_status_contract(void (*check)(int, const char *))
{
	BOTH(WIFEXITED, EXITED, 1);
	BOTH(WIFEXITED, SIGNALED, 0);
	BOTH(WIFEXITED, STOPPED, 0);
	BOTH(WIFSIGNALED, EXITED, 0);
	BOTH(WIFSIGNALED, SIGNALED, 1);
	BOTH(WIFSIGNALED, STOPPED, 0);
	BOTH(WIFSTOPPED, EXITED, 0);
	BOTH(WIFSTOPPED, STOPPED, 1);
	BOTH(WEXITSTATUS, EXITED, 3);
	BOTH(WTERMSIG, SIGNALED, 11);
	BOTH(WCOREDUMP, SIGNALED, 1);
	BOTH(WSTOPSIG, STOPPED, 19);
	BOTH(WIFEXITED, CLEAN, 1);
	BOTH(WCOREDUMP, NOCORE, 0);
	BOTH(WEXITSTATUS, EXITMAX, 255);
}
