#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Two chunks, their allocator headers and the arena sentinel fit in
 * one 1 KiB page on ILP32. Only the last chunk can be short. */
struct chunk {
    struct chunk *next;
    char text[500];
};

struct input {
    FILE *file;
    struct chunk *line;
    const char *name;
};

static void
next(struct input *in)
{
    struct chunk **tail = &in->line;
    int c = fgetc(in->file);
    while (c != EOF) {
        struct chunk *part = *tail;
        if (!part) {
            part = malloc(sizeof *part);
            if (!part)
                goto error;
            *tail = part;
            part->next = NULL;
        }
        tail = &part->next;
        size_t n = 0;
        while (c != EOF && c != '\n' && n < sizeof part->text - 1) {
            part->text[n++] = (char)c;
            c = fgetc(in->file);
        }
        part->text[n] = '\0';
        if (c == '\n')
            break;
    }
    /* Reuse the prefix and return excess chunks to the other input. */
    while (*tail) {
        struct chunk *old = *tail;
        *tail = old->next;
        free(old);
    }
    if (!ferror(in->file))
        return;
error:
    perror(in->name);
    exit(1);
}

static int
compare(const struct chunk *a, const struct chunk *b)
{
    while (a && b) {
        int order = strcmp(a->text, b->text);
        if (order)
            return order;
        a = a->next;
        b = b->next;
    }
    return (a != NULL) - (b != NULL);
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

    next(&in[0]);
    next(&in[1]);
    while (in[0].line || in[1].line) {
        struct chunk *a = in[0].line, *b = in[1].line;
        int order = !a ? 1 : !b ? -1 : compare(a, b);
        int column = order < 0 ? 0 : order > 0 ? 1 : 2;
        if (show[column]) {
            for (int i = 0; i < column; i++)
                if (show[i])
                    fputc('\t', stdout);
            for (struct chunk *p = order > 0 ? b : a; p; p = p->next)
                if (fputs(p->text, stdout) == EOF)
                    goto output_error;
            if (fputc('\n', stdout) == EOF || ferror(stdout))
                goto output_error;
        }
        if (order <= 0)
            next(&in[0]);
        if (order >= 0)
            next(&in[1]);
    }
    for (int i = 0; i < 2; i++)
        if (in[i].file != stdin)
            fclose(in[i].file);
    if (fflush(stdout) == 0)
        return 0;
output_error:
    perror("comm");
    return 1;
usage:
    fputs("usage: comm [-123] file1 file2\n", stderr);
    return 1;
}
