/*
 * wc line and word count
 *
 * Copyright (c) 1980 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */
#include <stdio.h>
#include <string.h>

enum { LINES, WORDS, BYTES, FIELDS };
static unsigned long counts[FIELDS], total[FIELDS];
static int status;
static unsigned char fields[FIELDS], explicit_fields;

static void
report(unsigned long *values, const char *name)
{
    const char *format = "%lu";

    for (int i = 0; i < FIELDS; i++) {
        if (!explicit_fields || fields[i]) {
            printf(format, values[i]);
            format = " %lu";
        }
        if (values != total) {
            total[i] += values[i];
            values[i] = 0;
        }
    }
    printf(name ? " %s\n" : "\n", name);
}

int
main(int argc, char **argv)
{
    const char *const options = "lwc";

    while (argv[1] && argv[1][0] == '-') {
        const char *p = *++argv + 1;
        argc--;
        if (p[0] == '-' && !p[1])
            break;
        explicit_fields = 1;
        do {
            /* In the single-byte locale, -m and -c select the same field. */
            const char *opt = strchr(options, *p == 'm' ? 'c' : *p);
            if (!opt || !*p) {
                fprintf(stderr, "Usage: wc [-lw] [-c|-m] [files]\n");
                return 1;
            }
            fields[opt - options] = 1;
        } while (*++p);
    }

    char **file = argv + 1;
    do {
        const char *name = *file;
        FILE *fp = name ? fopen(name, "r") : stdin;
        int in_word = 0, c;

        while (fp && (c = fgetc(fp)) != EOF) {
            counts[BYTES]++;
            if (c == '\n')
                counts[LINES]++;
            if (c == ' ' || (c >= '\t' && c <= '\r'))
                in_word = 0;
            else if (!in_word) {
                counts[WORDS]++;
                in_word = 1;
            }
        }
        if (!fp || ferror(fp)) {
            perror(name);
            status = 1;
        }
        if (fp) {
            report(counts, name);
            fclose(fp);
        }
    } while (*file && *++file);
    if (argc > 2)
        report(total, "total");
    return status;
}
