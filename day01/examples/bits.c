#include <stdint.h>
#include <stdio.h>

#define LOW_BEAM     (1u << 0)
#define HIGH_BEAM    (1u << 1)
#define LEFT_SIGNAL  (1u << 2)
#define RIGHT_SIGNAL (1u << 3)

static void print_bits(uint8_t value)
{
    for (int i = 7; i >= 0; --i)
    {
        printf("%u", ((unsigned)value >> i) & 1u);
        if (i == 4)
        {
            putchar(' ');
        }
    }
}

static void show_status(uint8_t reg)
{
    printf("0x%02X | ", (unsigned)reg);
    print_bits(reg);
    putchar('\n');
}

int main(void)
{
    printf("LOW_BEAM=%d\n",LOW_BEAM);
    printf("LOW_BEAM=%d\n",HIGH_BEAM);
    printf("LOW_BEAM=%d\n",LEFT_SIGNAL);
    printf("LOW_BEAM=%d\n",RIGHT_SIGNAL);

    uint8_t reg = 0xA0;

    printf("Initial:       ");
    show_status(reg);

    reg |= LOW_BEAM;
    printf("Low beam ON:   ");
    show_status(reg);

    reg |= LEFT_SIGNAL;
    printf("Left ON:       ");
    show_status(reg);

    reg &= (uint8_t)~LOW_BEAM;
    printf("Low beam OFF:  ");
    show_status(reg);

    reg ^= RIGHT_SIGNAL;
    printf("Right toggle:  ");
    show_status(reg);

    reg ^= RIGHT_SIGNAL;
    printf("Right OFF:     ");
    show_status(reg);

    if ((reg & LEFT_SIGNAL) != 0u)
    {
        printf("Left signal is ON\n");
    }

    return 0;
}
