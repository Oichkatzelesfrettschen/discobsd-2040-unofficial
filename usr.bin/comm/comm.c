#include <stdio.h>
#include <stdlib.h>

#define LB 256

static FILE *
openfil(const char *name)
{
    FILE *file;

    if (name[0] == '-' && name[1] == '\0')
        return stdin;
    file = fopen(name, "r");
    if (file == NULL) {
        perror(name);
        exit(1);
    }
    return file;
}

static int
read_record(FILE *file, char buf[LB])
{
    for (int i = 0; i < LB; ++i) {
        int c = getc(file);

        if (c == EOF)
            return 0;
        if (c == '\n' || i == LB - 1) {
            buf[i] = '\0';
            return 1;
        }
        buf[i] = (char)c;
    }
    return 0;
}

static int
record_order(const char *a, const char *b)
{
    while (*a == *b && *a != '\0') {
        ++a;
        ++b;
    }
    return *a - *b;
}

static unsigned hidden;

static void
write_column(const char *record, int column)
{
    if (hidden & (1u << column))
        return;
    int tabs = (column >= 1 && !(hidden & 1)) +
               (column == 2 && !(hidden & 2));
    printf("%s%s\n", "\t\t" + (2 - tabs), record);
}

int
main(int argc, char **argv)
{
    char left[LB], right[LB];
    hidden = 0;

    if (argc > 1 && argv[1][0] == '-' && argv[1][1] != '\0') {
        for (const char *p = argv[1] + 1; *p != '\0'; ++p) {
            if (*p < '1' || *p > '3') {
                fprintf(stderr, "comm: illegal flag\n");
                return 1;
            }
            hidden |= 1u << (*p - '1');
        }
        --argc;
        ++argv;
    }
    if (argc < 3) {
        fprintf(stderr, "comm: arg count\n");
        return 1;
    }

    FILE *first = openfil(argv[1]);
    FILE *second = openfil(argv[2]);
    int have_left = read_record(first, left);
    int have_right = read_record(second, right);

    while (have_left || have_right) {
        int order;

        if (!have_left)
            order = 1;
        else if (!have_right)
            order = -1;
        else
            order = record_order(left, right);

        if (order < 0) {
            write_column(left, 0);
            have_left = read_record(first, left);
        } else if (order > 0) {
            write_column(right, 1);
            have_right = read_record(second, right);
        } else {
            write_column(left, 2);
            have_left = read_record(first, left);
            have_right = read_record(second, right);
        }
    }
    return 0;
}
