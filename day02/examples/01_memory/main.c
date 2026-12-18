#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t id;
    uint32_t timestamp;
    uint16_t value;
} SensorA;

typedef struct {
    uint32_t timestamp;
    uint16_t value;
    uint8_t id;
} SensorB;

static void print_array(const int *data, size_t len)
{
    if (data == NULL) {
        return;
    }

    for (size_t i = 0; i < len; ++i) {
        printf("data[%zu] = %d\n", i, *(data + i));
    }
}

int main(void)
{
    int data[] = {10, 20, 30, 40};
    const int *p = data;

    const size_t count = sizeof(data) / sizeof(data[0]);

    printf("sizeof(data) = %zu\n", sizeof(data));
    printf("sizeof(p) = %zu\n", sizeof(p));
    printf("element count = %zu\n", count);
    printf("uint32_t bits = %zu\n",
           sizeof(uint32_t) * CHAR_BIT);

    print_array(data, count);

    printf("SensorA size = %zu, alignment = %zu\n",
           sizeof(SensorA), _Alignof(SensorA));

    printf("SensorA offsets: id=%zu timestamp=%zu value=%zu\n",
           offsetof(SensorA, id),
           offsetof(SensorA, timestamp),
           offsetof(SensorA, value));

    printf("SensorB size = %zu, alignment = %zu\n",
           sizeof(SensorB), _Alignof(SensorB));

    printf("SensorB offsets: timestamp=%zu value=%zu id=%zu\n",
           offsetof(SensorB, timestamp),
           offsetof(SensorB, value),
           offsetof(SensorB, id));

    uint16_t number = 0x1234;
    const unsigned char *bytes =
        (const unsigned char *)&number;

    printf("memory bytes: %02X %02X\n",
           (unsigned int)bytes[0],
           (unsigned int)bytes[1]);

    if (bytes[0] == 0x34) {
        puts("little endian");
    } else {
        puts("big endian");
    }

    return 0;
}
