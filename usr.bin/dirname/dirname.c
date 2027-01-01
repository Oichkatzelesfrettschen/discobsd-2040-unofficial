/* See LICENSE file for copyright and license details. */
/* LICENSE: usr.bin/textbox/LICENSE (sbase, MIT/X). */
#include <stdio.h>
#include <string.h>

int
main(int argc, char **argv)
{
	int first = argc > 1 && strcmp(argv[1], "--") == 0 ? 2 : 1;
	if (argc != first + 1 ||
	    (first == 1 && argv[1][0] == '-' && argv[1][1])) {
		fputs("usage: dirname path\n", stderr);
		return 1;
	}

	/* The operand is writable and can exceed the libc result buffer. */
	char *path = argv[first];
	char *end = path + strlen(path);
	while (end > path && end[-1] == '/')
		end--;
	while (end > path && end[-1] != '/')
		end--;
	while (end > path && end[-1] == '/')
		end--;
	if (end > path)
		*end = '\0';
	else
		path = *path == '/' ? "/" : ".";

	if (puts(path) == EOF || fflush(stdout) == EOF || ferror(stdout)) {
		perror("dirname");
		return 1;
	}
	return 0;
}
