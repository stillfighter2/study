#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FRAME_SIZE 5u
#define FRAME_SOF 0xAAu

typedef struct {
    uint8_t id;
    uint16_t value;
} SensorFrame;

static bool frame_parse(const uint8_t *data,
                        size_t len,
                        SensorFrame *out)
{
    if (data == NULL || out == NULL || len != FRAME_SIZE) {
        return false;
    }

    if (data[0] != FRAME_SOF) {
        return false;
    }

    const uint8_t checksum =
        (uint8_t)(data[1] + data[2] + data[3]);

    if (checksum != data[4]) {
        return false;
    }

    const uint16_t value =
        (uint16_t)((uint16_t)data[2]
                   | ((uint16_t)data[3] << 8));

    out->id = data[1];
    out->value = value;

    return true;
}

static void test_frame(const char *name,
                       const uint8_t *data,
                       size_t len)
{
    SensorFrame frame = {0};

    if (frame_parse(data, len, &frame)) {
        printf("%s: OK id=%u value=%u\n",
               name,
               (unsigned int)frame.id,
               (unsigned int)frame.value);
    } else {
        printf("%s: INVALID\n", name);
    }
}

int main(void)
{
    const uint8_t valid[] = {
        0xAA, 0x01, 0x34, 0x12, 0x47
    };

    const uint8_t wrapped_checksum[] = {
        0xAA, 0x02, 0xFF, 0x00, 0x01
    };

    const uint8_t bad_header[] = {
        0x55, 0x01, 0x34, 0x12, 0x47
    };

    const uint8_t bad_checksum[] = {
        0xAA, 0x01, 0x34, 0x12, 0x00
    };

    test_frame("valid", valid, sizeof(valid));

    test_frame("wrapped checksum",
               wrapped_checksum,
               sizeof(wrapped_checksum));

    test_frame("bad header", bad_header, sizeof(bad_header));

    test_frame("bad checksum",
               bad_checksum,
               sizeof(bad_checksum));

    test_frame("short frame", valid, 3u);
    test_frame("null input", NULL, FRAME_SIZE);

    return 0;
}
