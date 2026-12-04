#pragma once
#include <stddef.h>
#include <stdlib.h>

#define malloc(size) breakit_malloc(size, __FILE__, __LINE__)

void *breakit_malloc(size_t size, const char *file, int line);
