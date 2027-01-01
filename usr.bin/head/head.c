/*
 * head - give the first few lines of a stream or of each of a set of files
 *
 * Bill Joy UCB August 24, 1977
 *
 * Copyright (c) 1980 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int
main(int argc, char **argv)
{
    unsigned long count = 10;
    int bytes = 0;
    int status = 0, printed = 0;

    while (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
        const char *arg = *++argv + 1;
        char *end;
        argc--;
        if (strcmp(arg, "-") == 0)
            break;
        bytes = *arg == 'c';
        if (bytes || *arg == 'n') {
            arg++;
            if (!*arg && argc > 1) {
                arg = *++argv;
                argc--;
            }
        }
        errno = 0;
        count = strtoul(arg, &end, 10);
        if (*arg < '0' || *arg > '9' || *end || errno) {
            fputs("usage: head [-c number | -n number] [file ...]\n", stderr);
            return 1;
        }
    }

    char **file = argv + 1;
    do {
        const char *name = *file;
        FILE *fp = !name || strcmp(name, "-") == 0 ? stdin : fopen(name, "r");
        if (!fp) {
            perror(name);
            status = 1;
            continue;
        }
        if (argc > 2) {
            printf("%s==> %s <==\n", printed ? "\n" : "", name);
            printed = 1;
        }
        unsigned long left = count;
        int c;
        while (left && (c = fgetc(fp)) != EOF) {
            if (fputc(c, stdout) == EOF)
                goto output_error;
            if (bytes || c == '\n')
                left--;
        }
        if (ferror(fp)) {
            perror(name ? name : "head");
            status = 1;
        }
        if (fp != stdin)
            fclose(fp);
    } while (*file && *++file);
    if (fflush(stdout) == 0 && !ferror(stdout))
        return status;
output_error:
    perror("head");
    return 1;
}
