#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char *string = (char*)malloc(100);

    strncpy(string, "Hello, World!", 100);
    printf("imprime f: %s\n", string);

    free(string);
    return 0;
}
