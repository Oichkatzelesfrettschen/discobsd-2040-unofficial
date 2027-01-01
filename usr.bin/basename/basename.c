#include <stdio.h>
#include <string.h>

int
main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--") == 0) {
        argc--;
        argv++;
    }
    if (argc < 2 || argc > 3) {
        fputs("usage: basename string [suffix]\n", stderr);
        return 1;
    }

    char *path = argv[1];
    char *end = path + strlen(path);
    while (end > path && end[-1] == '/')
        end--;

    char *name = end;
    if (end == path) {
        name = *path ? "/" : ".";
    } else {
        *end = '\0';
        while (name > path && name[-1] != '/')
            name--;
        if (argc == 3) {
            size_t len = strlen(argv[2]);
            if (len < (size_t)(end - name) && strcmp(end - len, argv[2]) == 0)
                *(end - len) = '\0';
        }
    }
    if (puts(name) == EOF || fflush(stdout) == EOF || ferror(stdout)) {
        perror("basename");
        return 1;
    }
    return 0;
}
