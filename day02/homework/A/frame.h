#ifndef FRAME_H
#define FRAME_H

#include "ring_buffer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FRAME_SIZE 5u
#define FRAME_SOF 0xAAu

typedef struct {
    uint8_t id;
    uint16_t value;
} SensorFrame;

bool frame_parse(const uint8_t *data,
                 size_t len,
                 SensorFrame *out);

bool frame_next(RingBuffer *rb, SensorFrame *out);

#endif
