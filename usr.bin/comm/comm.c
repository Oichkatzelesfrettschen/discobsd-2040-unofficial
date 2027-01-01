#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct input {
    FILE *file;
    char *line;
    size_t size;
    const char *name;
};

static char *
next(struct input *in)
{
    ssize_t len = getline(&in->line, &in->size, in->file);

    if (len < 0 || ferror(in->file)) {
        if (feof(in->file) && !ferror(in->file))
            return NULL;
        perror(in->name);
        exit(1);
    }
    /* A prefix sorts before its extension, even one starting with tab. */
    if (len && in->line[len - 1] == '\n')
        in->line[len - 1] = '\0';
    return in->line;
}

int
main(int argc, char **argv)
{
    int show[] = { 1, 1, 1 };
    struct input in[2] = { 0 };

    while (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
        const char *p = *++argv + 1;
        argc--;
        if (strcmp(p, "-") == 0)
            break;
        for (; *p; p++) {
            if (*p < '1' || *p > '3')
                goto usage;
            show[*p - '1'] = 0;
        }
    }
    if (argc != 3)
        goto usage;
    for (int i = 0; i < 2; i++) {
        const char *name = argv[i + 1];
        in[i].name = name;
        in[i].file = strcmp(name, "-") == 0 ? stdin : fopen(name, "r");
        if (!in[i].file) {
            perror(name);
            return 1;
        }
    }

    char *a = next(&in[0]), *b = next(&in[1]);
    while (a || b) {
        /* The C locale orders bytes and equates only identical strings. */
        int order = !a ? 1 : !b ? -1 : strcmp(a, b);
        int column = order < 0 ? 0 : order > 0 ? 1 : 2;
        if (show[column]) {
            for (int i = 0; i < column; i++)
                if (show[i])
                    fputc('\t', stdout);
            if (puts(order > 0 ? b : a) == EOF || ferror(stdout))
                goto output_error;
        }
        if (order <= 0)
            a = next(&in[0]);
        if (order >= 0)
            b = next(&in[1]);
    }
    for (int i = 0; i < 2; i++) {
        free(in[i].line);
        if (in[i].file != stdin)
            fclose(in[i].file);
    }
    if (fflush(stdout) == 0)
        return 0;
output_error:
    perror("comm");
    return 1;
usage:
    fputs("usage: comm [-123] file1 file2\n", stderr);
    return 1;
}
