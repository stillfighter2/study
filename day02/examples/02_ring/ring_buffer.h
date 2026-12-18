#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RB_CAPACITY 4u

typedef struct {
    uint8_t data[RB_CAPACITY];
    size_t head;
    size_t tail;
    size_t count;
} RingBuffer;

void rb_init(RingBuffer *rb);

bool rb_push(RingBuffer *rb, uint8_t value);

bool rb_pop(RingBuffer *rb, uint8_t *out);

size_t rb_size(const RingBuffer *rb);

#endif
