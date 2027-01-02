/*
 * reverse lines of a file
 */
#include <stdio.h>
#include <stdlib.h>

int
main(int argc, char **argv)
{
    char *line = NULL;
    size_t capacity = 0;

    do {
        const char *name = argc > 1 ? *++argv : NULL;
        FILE *fp = name ? fopen(name, "r") : stdin;
        if (!fp) {
            perror(name);
            return 1;
        }
        ssize_t len;
        while ((len = getline(&line, &capacity, fp)) >= 0) {
            int newline = len && line[len - 1] == '\n';
            len -= newline;
            while (len)
                if (fputc((unsigned char)line[--len], stdout) == EOF)
                    goto output_error;
            if (newline && fputc('\n', stdout) == EOF)
                goto output_error;
        }
        if (!feof(fp) || ferror(fp)) {
            perror(name ? name : "rev");
            return 1;
        }
        if (fp != stdin)
            fclose(fp);
    } while (--argc > 1);
    free(line);
    if (!fflush(stdout) && !ferror(stdout))
        return 0;
output_error:
    perror("rev");
    return 1;
}
