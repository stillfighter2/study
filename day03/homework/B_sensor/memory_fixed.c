#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void release_buffer(int *buffer)
{
    free(buffer);
}

static int run_leak(void)
{
    unsigned char *buffer = malloc(64);

    if (buffer == NULL) {
        fputs("allocation failed\n", stderr);
        return 1;
    }

    buffer[0] = 42;

    printf("leak sample=%u\n", (unsigned int)buffer[0]);

    return 0;
}

static int run_uaf(void)
{
    int *buffer = malloc(4 * sizeof *buffer);

    if (buffer == NULL) {
        fputs("allocation failed\n", stderr);
        return 1;
    }

    buffer[0] = 2026;

    release_buffer(buffer);

    printf("uaf sample=%d\n", buffer[0]);

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s leak|uaf\n", argv[0]);
        return 2;
    }

    if (strcmp(argv[1], "leak") == 0) {
        return run_leak();
    }

    if (strcmp(argv[1], "uaf") == 0) {
        return run_uaf();
    }

    fprintf(stderr, "Unknown mode: %s\n", argv[1]);

    return 2;
}
