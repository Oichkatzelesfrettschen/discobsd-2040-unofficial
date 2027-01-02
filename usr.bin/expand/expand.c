/* See LICENSE file for copyright and license details. */
/* LICENSE: usr.bin/textbox/LICENSE (sbase, MIT/X). */
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "compat.h"

static int     iflag      = 0;
static size_t *tablist    = NULL;
static size_t  tablistlen = 0;

static void
expand(const char *file, FILE *fp)
{
	size_t bol = 1, col = 0, i;
	Rune r;

	while (efgetrune(&r, fp, file)) {
		switch (r) {
		case '\t':
			if (!bol && iflag) {
				fputc('\t', stdout);
				break;
			}
			if (tablistlen == 1) {
				i = tablist[0] - col % tablist[0];
			} else {
				for (i = 0; i < tablistlen && col >= tablist[i]; i++)
					;
				i = i == tablistlen ? 1 : tablist[i] - col;
			}
			col += i;
			while (i--)
				fputc(' ', stdout);
			break;
		case '\b':
			bol = 0;
			if (col)
				col--;
			fputc('\b', stdout);
			break;
		case '\n':
			bol = 1;
			col = 0;
			fputc('\n', stdout);
			break;
		default:
			col++;
			if (r != ' ')
				bol = 0;
			efputrune(&r, stdout, "<stdout>");
			break;
		}
	}
}

static void
usage(void)
{
	eprintf("usage: %s [-i] [-t tablist] [file ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
	FILE *fp;
	int ret = 0;
	char *tl = "8";

	ARGBEGIN {
	case 'i':
		iflag = 1;
		break;
	case 't':
		tl = EARGF(usage());
		if (!*tl)
			eprintf("tablist cannot be empty\n");
		break;
	default:
		usage();
	} ARGEND

	tablistlen = parse_tablist(tl, &tablist);

	if (!argc) {
		expand("<stdin>", stdin);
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
			expand(*argv, fp);
			if (fp != stdin && fshut(fp, *argv))
				ret = 1;
		}
	}

	ret |= fshut(stdin, "<stdin>") | fshut(stdout, "<stdout>");

	free(tablist);
	return ret;
}
