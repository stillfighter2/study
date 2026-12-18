#include <stdio.h>
#include <stdlib.h>

static int build_log(
    char *buffer,
    size_t capacity,
    const char *name,
    int value
)
{
    return snprintf(
        buffer,
        capacity,
        "sensor=%s value=%d",
        name,
        value
    );
}

static void show_log(
    char *buffer,
    size_t capacity,
    const char *name,
    int value
)
{
    int n = build_log(buffer, capacity, name, value);

    if (n < 0) {
        puts("FORMAT ERROR");
        return;
    }

    if ((size_t)n >= capacity) {
        printf(
            "TRUNCATED required=%d capacity=%zu\n",
            n,
            capacity
        );
        return;
    }

    printf("LOG %s\n", buffer);
}

int main(void)
{
    const size_t count = 4;

    int *samples = malloc(count * sizeof *samples);

    if (samples == NULL) {
        fputs("malloc failed\n", stderr);
        return 1;
    }

    int *errors = calloc(count, sizeof *errors);

    if (errors == NULL) {
        fputs("calloc failed\n", stderr);
        free(samples);
        return 1;
    }

    for (size_t i = 0; i < count; ++i) {
        samples[i] = (int)(i + 1) * 10;
    }

    for (size_t i = 0; i < count; ++i) {
        printf(
            "sample[%zu]=%d errors[%zu]=%d\n",
            i,
            samples[i],
            i,
            errors[i]
        );
    }

    char normal_buffer[64];
    char small_buffer[12];

    show_log(
        normal_buffer,
        sizeof normal_buffer,
        "IMU",
        123
    );

    show_log(
        small_buffer,
        sizeof small_buffer,
        "IMU",
        123
    );

    free(errors);
    errors = NULL;

    free(samples);
    samples = NULL;

    puts("memory released");

    return 0;
}
