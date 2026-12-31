/*
 * Copyright (c) 2026 GizmoBSD
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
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
 * The 8254 of pc.c while the host runs late, through its ports and
 * pc_poll() with a host clock this file moves (tests/check.py). A pause of
 * the clock between two polls is a host that slept past counter 0's
 * deadlines, so every value below is exact. Each case runs in a child of
 * its own, since pc.c keeps its state in static variables. Prints
 * "pit: N cases pass" and exits 0, or "FAIL case: ..." for each failed
 * check and exits 1.
 */
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../i86.h"
#include "../mem.h"
#include "../pc.h"

#define PERIOD	1193u		/* counter 0's count: 1 kHz */
#define PAUSE	5500u		/* us: five periods and 597 clocks */
#define GONE	6562u		/* the clocks of PAUSE */

static struct i86 cpu;
static unsigned long host = 5000000UL;	/* the host's clock in us */
static const char *name;
static int failed;

/* What main.c supplies to pc.c. */
int
host_ready(int ms)
{
	(void)ms;
	return (0);
}

int
host_getc(void)
{
	return (-1);
}

void
host_write(const char *p, unsigned n)
{
	(void)fwrite(p, 1, n, stderr);
}

unsigned long
host_ms(void)
{
	return (host / 1000UL);
}

unsigned long
host_us(void)
{
	return (host);
}

void
host_sleep(unsigned ms)
{
	host += ms * 1000UL;
}

void
host_exit(int code)
{
	fprintf(stderr, "pittest: the emulator exits %d\n", code);
	_exit(2);
}

static void
want(const char *what, unsigned long got, unsigned long expect)
{
	if (got != expect) {
		failed = 1;
		printf("FAIL %s: %s: %lu, expected %lu\n", name, what, got, expect);
	}
}

/* A poll after the host's clock moved us with no instruction run. */
static void
idle(unsigned long us)
{
	pc_step = 0;
	host += us;
	pc_poll(&cpu);
	pc_step = 0;
}

static void
out(unsigned port, unsigned v)
{
	pc_out(&cpu, port, v, 0);
}

static void
load(unsigned n, unsigned mode, unsigned count)
{
	out(0x43, n << 6 | 0x30 | mode << 1);
	out(0x40 + n, count & 0xff);
	out(0x40 + n, count >> 8 & 0xff);
}

/* Counter n, latched. */
static unsigned
count(unsigned n)
{
	unsigned v;

	out(0x43, n << 6);
	v = pc_in(&cpu, 0x40 + n, 0);
	return (v | pc_in(&cpu, 0x40 + n, 0) << 8);
}

/* The clocks counter 2 counted in mode 0 from FFFFh. */
static unsigned
gone(void)
{
	return (0xffffu - count(2));
}

/* Whether the processor takes a timer interrupt, whose handler ends. */
static unsigned
tick(void)
{
	if (!cpu.irq || !(cpu.fl & F_IF))
		return (0);
	(void)pc_inta(&cpu);
	out(0x20, 0x20);
	return (1);
}

/* The interrupts taken with a poll after each and the host's clock still. */
static unsigned
drain(void)
{
	unsigned n = 0, k;

	for (k = 0; k < 40; k++) {
		n += tick();
		idle(0);
	}
	return (n);
}

/* Counter 0 at 1 kHz and counter 2 from FFFFh in mode 0, both loaded at
 * one instant with every earlier interrupt taken. */
static void
start(void)
{
	idle(0);
	(void)drain();
	out(0x61, 1);
	load(0, 2, PERIOD);
	load(2, 0, 0xffff);
}

/* The same, then a pause that leaves one interrupt raised and four
 * waiting, the oldest due at two periods. */
static void
late(void)
{
	start();
	idle(PAUSE);
}

static void
hold(void)
{
	unsigned k;

	late();
	for (k = 2; k <= 5; k++) {
		want("clocks at a waiting interrupt", gone(), k * PERIOD);
		want("an interrupt is raised", tick(), 1);
		idle(0);
	}
	want("clocks with the last one raised", gone(), GONE);
	want("the last interrupt", tick(), 1);
	want("interrupts left", drain(), 0);
}

/* A count written while interrupts wait starts whole, at the time reads
 * show, and so does counter 2 when its gate opens. */
static void
loads(void)
{
	late();
	load(2, 0, 1000);
	want("a count just loaded", count(2), 1000);
	want("its output, low", pc_in(&cpu, 0x61, 0) & 0x20, 0);
	(void)drain();
	want("the count once none wait", count(2),
	    (0x10000u + 1000 + 2 * PERIOD - GONE) & 0xffff);
}

/* A read-back status shows OUT at that time too: low, both bytes, mode 0. */
static void
status(void)
{
	late();
	load(2, 0, 1000);
	out(0x43, 0xe8);
	want("counter 2's status", pc_in(&cpu, 0x42, 0), 0x30);
}

static void
gate(void)
{
	late();
	want("clocks before the gate closes", gone(), 2 * PERIOD);
	out(0x61, 0);
	want("clocks with the gate closed", gone(), 2 * PERIOD);
	out(0x61, 1);
	want("clocks with the gate open again", gone(), 2 * PERIOD);
	(void)drain();
	want("clocks once none wait", gone(), GONE);
}

/* The interrupts a new count finds waiting belong to the period it ends:
 * the one raised is taken, and the next comes a new period after the time
 * the guest wrote the count at. */
static void
reload(void)
{
	late();
	out(0x40, 0);
	out(0x40, 0);
	want("clocks of counter 2 at the reload", gone(), 2 * PERIOD);
	want("the new count", count(0), 0);
	want("interrupts after a reload", drain(), 1);
	want("clocks of counter 2 once it is taken", gone(), 2 * PERIOD);
	/* 65536 clocks from 2386 end 61360 from here: 51425.4 us. */
	idle(51400);
	want("interrupts before the new period ends", drain(), 0);
	idle(50);
	want("interrupts at the end of the new period", drain(), 1);
	/* 56950 us in all are 67951 clocks. */
	want("clocks with that interrupt taken", gone(), 67951 - 0x10000);
}

/* The same for a control word, which stops the counter. */
static void
control(void)
{
	late();
	out(0x43, 0x34);
	want("interrupts after a control word", drain(), 1);
	idle(5000);
	want("interrupts of a stopped counter", drain(), 0);
}

/* A handler that ends its interrupt, opens interrupts and reads the timer
 * takes the next waiting one at a later poll. */
static void
handler(void)
{
	late();
	want("the first interrupt", tick(), 1);
	(void)count(0);
	want("a request raised by the read", cpu.irq, 0);
	want("the interrupts left", drain(), 4);
}

/* A handler that reloads counter 0 to a period the pause already covers
 * owes interrupts at the new rate, the first at a later poll too: 6562 -
 * 2386 clocks hold two periods of 2000. */
static void
faster(void)
{
	late();
	want("the first interrupt", tick(), 1);
	out(0x40, 2000 & 0xff);
	out(0x40, 2000 >> 8);
	want("clocks of counter 2 at the reload", gone(), 2 * PERIOD);
	want("the new count", count(0), 2000);
	want("a request raised in the handler", cpu.irq, 0);
	want("interrupts at the new rate", drain(), 2);
}

/* While interrupts wait a guest that cannot take one ends its run soon
 * after it can. */
static void
soon(void)
{
	idle(0);
	(void)drain();
	load(0, 2, 0);
	i86_setfl(&cpu, 0);
	idle(54950);		/* one raised and not taken */
	idle(54000);
	pc_step = 1000;		/* the second falls due in this run */
	(void)count(0);
	i86_setfl(&cpu, F_IF);
	want("the raised interrupt", tick(), 1);
	(void)count(0);
	want("the next one comes within 64 steps",
	    cpu.irq || pc_slice <= pc_step + 64, 1);
}

/* With interrupts off time goes on from where the guest last saw it, and
 * opening them again leaves the reads in step with the interrupts. */
static void
closed(void)
{
	unsigned k, was, now;

	late();
	i86_setfl(&cpu, 0);
	want("clocks with interrupts off", gone(), 2 * PERIOD);
	i86_setfl(&cpu, F_IF);
	want("clocks with interrupts on", gone(), 2 * PERIOD);
	want("an interrupt is raised", tick(), 1);
	idle(0);
	want("clocks at the next interrupt", gone(), 3 * PERIOD);
	i86_setfl(&cpu, 0);
	was = gone();
	for (k = 0; k < 200; k++) {
		pc_step = 64;
		host += 190;	/* 64 steps, and 14 us of the host's own */
		pc_poll(&cpu);
		pc_step = 0;
		now = gone();
		want("a closed poll loop moves", now > was, 1);
		was = now;
	}
	/* 200 polls of 190 us are 45341 clocks. */
	want("it moves at the rate of the host's clock",
	    was > 3 * PERIOD + 45000 && was < 3 * PERIOD + 45700, 1);
}

/* A pause that falls while interrupts are off. */
static void
offpause(void)
{
	start();
	i86_setfl(&cpu, 0);
	idle(PAUSE);
	want("clocks with interrupts off", gone(), 2 * PERIOD);
	i86_setfl(&cpu, F_IF);
	want("the raised interrupt", tick(), 1);
	idle(0);
	want("clocks at the next interrupt", gone(), 3 * PERIOD);
	want("the interrupts left", drain(), 4);
	want("clocks once none wait", gone(), GONE);
}

/* A guest that read past a waiting interrupt with interrupts off reads the
 * same time once they are on, not that interrupt's earlier one. */
static void
forward(void)
{
	late();
	i86_setfl(&cpu, 0);
	idle(500);		/* 597 clocks */
	want("clocks with interrupts off", gone(), 2983);
	i86_setfl(&cpu, F_IF);
	want("clocks with interrupts on", gone(), 2983);
}

/* Half an hour, more than 2^31 clocks, between two reads. */
static void
half_hour(void)
{
	unsigned k, was;

	idle(0);
	(void)drain();
	out(0x61, 1);
	load(2, 2, 0);
	(void)count(2);
	for (k = 0; k < 1900; k++) {
		idle(1000000UL);
		(void)drain();
	}
	was = count(2);
	/* 1900 s are 2267045800 clocks, 24488 past a period of 65536. */
	want("the count after half an hour", was, 0x10000 - 24488);
	idle(1000);
	want("clocks in a millisecond", ((was - count(2)) & 0xffff) / 2,
	    1193 / 2);
}

/* Line 0 masked: the waiting interrupts cannot be taken, and the runs
 * between polls are whole ones. */
static void
line(void)
{
	idle(0);
	(void)drain();
	load(0, 2, 0);
	idle(200000);		/* one raised, two waiting */
	want("steps to the next poll with one waiting", pc_slice, 64);
	out(0x21, 1);
	idle(0);
	want("steps to the next poll with line 0 masked", pc_slice, PC_STEPS);
	out(0x21, 0);
	want("interrupts once unmasked", drain(), 3);
}

int
main(int argc, char **argv)
{
	static const struct {
		const char *name;
		void (*run)(void);
	} cases[] = {
		{ "hold", hold },
		{ "load", loads },
		{ "status", status },
		{ "gate", gate },
		{ "reload", reload },
		{ "control", control },
		{ "handler", handler },
		{ "faster", faster },
		{ "soon", soon },
		{ "interrupts off", closed },
		{ "pause with interrupts off", offpause },
		{ "never back", forward },
		{ "half an hour", half_hour },
		{ "masked line", line },
	};
	struct pc_config cf;
	unsigned i, n = sizeof(cases) / sizeof(cases[0]);
	int status, bad = 0;

	if (argc != 2) {
		fprintf(stderr, "usage: pittest image\n");
		return (2);
	}
	memset(&cf, 0, sizeof(cf));
	cf.disk[0] = argv[1];
	cf.keys = "";
	cf.ram_kb = 64;
	cf.cols = 80;
	cf.khz = 4770;
	cf.cpi10 = 131;
	cf.quiet = 1;
	cf.readonly = 1;
	for (i = 0; i < n; i++) {
		pid_t pid;

		(void)fflush(stdout);
		if ((pid = fork()) == 0) {
			name = cases[i].name;
			if (mem_init(64UL << 10, 64, "pittest.page") != 0)
				_exit(2);
			pc_init(&cpu, &cf);
			cases[i].run();
			(void)fflush(stdout);
			_exit(failed);
		}
		if (pid < 0 || waitpid(pid, &status, 0) != pid ||
		    !WIFEXITED(status) || WEXITSTATUS(status) > 1) {
			fprintf(stderr, "pittest: case %s did not finish\n",
			    cases[i].name);
			return (2);
		}
		bad += WEXITSTATUS(status);
	}
	if (bad)
		return (1);
	printf("pit: %u cases pass\n", n);
	return (0);
}
