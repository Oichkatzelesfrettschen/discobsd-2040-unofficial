/* See LICENSE file for copyright and license details. */
/* LICENSE: usr.bin/textbox/LICENSE (sbase, MIT/X). */
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "compat.h"

static int     aflag      = 0;
static size_t *tablist    = NULL;
static size_t  tablistlen;

/* A zero distance marks the end of a finite tab list. */
static size_t
distance(size_t col)
{
	if (tablistlen == 1)
		return tablist[0] - col % tablist[0];
	for (size_t i = 0; i < tablistlen; i++)
		if (tablist[i] > col)
			return tablist[i] - col;
	return 0;
}

static void
unexpand(const char *file, FILE *fp)
{
	Rune r;
	size_t col = 0, spaces = 0, step = 0;
	int in_run = 1;

	while (efgetrune(&r, fp, file)) {
		if (in_run || aflag) {
			/* One interior space at a stop needs a second blank
			 * before the run qualifies for conversion. */
			if (spaces && spaces == step && (r == ' ' || r == '\t')) {
				efputrune(&(Rune){ '\t' }, stdout, "<stdout>");
				col += spaces;
				spaces = 0;
				in_run = 1;
			}
			if (r == ' ') {
				if (!spaces)
					step = distance(col);
				spaces++;
				if (spaces == step && (in_run || spaces > 1)) {
					col += spaces;
					in_run = 1;
					r = '\t';
					spaces = 0;
					efputrune(&r, stdout, "<stdout>");
				}
				continue;
			}
			if (r == '\t') {
				step = distance(col);
				if (step) {
					col += step;
					in_run = 1;
					spaces = 0;
					efputrune(&r, stdout, "<stdout>");
					continue;
				}
			}
		}
		/* A literal tab past the final stop preserves earlier spaces. */
		col += spaces;
		while (spaces) {
			fputc(' ', stdout);
			spaces--;
		}
		if (r == '\n')
			col = 0;
		else if (r == '\b')
			col -= col > 0;
		else
			col++;
		in_run = r == '\n';
		efputrune(&r, stdout, "<stdout>");
	}
	while (spaces--)
		fputc(' ', stdout);
}

static void
usage(void)
{
	eprintf("usage: %s [-a] [-t tablist] [file ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
	FILE *fp;
	int ret = 0;
	char *tl = "8";

	ARGBEGIN {
	case 't':
		tl = EARGF(usage());
		if (!*tl)
			eprintf("tablist cannot be empty\n");
		/* fallthrough -- -t implies -a */
	case 'a':
		aflag = 1;
		break;
	default:
		usage();
	} ARGEND

	tablistlen = parse_tablist(tl, &tablist);

	if (!argc) {
		unexpand("<stdin>", stdin);
	} else {
		for (; *argv; argc--, argv++) {
			if (!strcmp(*argv, "-")) {
				*argv = "<stdin>";
				fp = stdin;
			} else if (!(fp = fopen(*argv, "r"))) {
				weprintf("fopen %s:", *argv);
				ret = 1;
				continue;
			}
			unexpand(*argv, fp);
			if (fp != stdin && fshut(fp, *argv))
				ret = 1;
		}
	}

	ret |= fshut(stdin, "<stdin>") | fshut(stdout, "<stdout>");

	free(tablist);
	return ret;
}
