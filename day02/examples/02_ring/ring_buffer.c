#include "ring_buffer.h"

void rb_init(RingBuffer *rb)
{
    if (rb == NULL) {
        return;
    }

    *rb = (RingBuffer){0};
}

bool rb_push(RingBuffer *rb, uint8_t value)
{
    if (rb == NULL || rb->count >= RB_CAPACITY) {
        return false;
    }

    rb->data[rb->tail] = value;

    rb->tail = (rb->tail + 1u) % RB_CAPACITY;
    rb->count++;

    return true;
}

bool rb_pop(RingBuffer *rb, uint8_t *out)
{
    if (rb == NULL || out == NULL || rb->count == 0u) {
        return false;
    }

    *out = rb->data[rb->head];

    rb->head = (rb->head + 1u) % RB_CAPACITY;
    rb->count--;

    return true;
}

size_t rb_size(const RingBuffer *rb)
{
    if (rb == NULL) {
        return 0u;
    }

    return rb->count;
}
