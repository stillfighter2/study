#include "ring_buffer.h"

#include <stdio.h>

static void show_state(const RingBuffer *rb)
{
    if (rb == NULL) {
        return;
    }

    printf("head=%zu tail=%zu count=%zu\n",
           rb->head, rb->tail, rb_size(rb));
}

int main(void)
{
    RingBuffer rb = {0};
    uint8_t value = 0;

    rb_init(&rb);

    puts("initial:");
    show_state(&rb);

    for (unsigned int i = 1; i <= 4; ++i) {
        if (!rb_push(&rb, (uint8_t)(i * 10u))) {
            return 1;
        }
    }

    puts("after push 10 20 30 40:");
    show_state(&rb);

    if (!rb_push(&rb, 99)) {
        puts("push 99: full");
    }

    for (size_t i = 0; i < 2u; ++i) {
        if (!rb_pop(&rb, &value)) {
            return 1;
        }

        printf("pop %u\n", (unsigned int)value);
    }

    if (!rb_push(&rb, 50) || !rb_push(&rb, 60)) {
        return 1;
    }

    puts("after push 50 60:");
    show_state(&rb);

    while (rb_pop(&rb, &value)) {
        printf("pop %u\n", (unsigned int)value);
    }

    puts("final:");
    show_state(&rb);

    if (!rb_pop(&rb, &value)) {
        puts("pop: empty");
    }

    return 0;
}
