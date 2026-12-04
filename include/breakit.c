#include "breakit.h"
#include <string.h>

#undef malloc
void *breakit_malloc(size_t size, __attribute__((unused)) const char *file, __attribute__((unused)) int line) {
    const char *breakit_fail = getenv("BREAKIT_FAIL");
    if (breakit_fail && strcmp(breakit_fail, "1") == 0)
        return NULL;
    return malloc(size);
}