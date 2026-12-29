/* Host-build prototypes for the stdio functions the asprintf objects call; the tree build takes them from include/stdio.h. */
#include <stdarg.h>
int vasprintf(char **, const char *, va_list);
int vdprintf(int, const char *, va_list);
