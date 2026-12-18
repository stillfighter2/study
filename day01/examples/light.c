#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define LOW_BEAM     (1u << 0)
#define HIGH_BEAM    (1u << 1)
#define LEFT_SIGNAL  (1u << 2)
#define RIGHT_SIGNAL (1u << 3)

static void light_on(uint8_t *reg, uint8_t mask)
{
    *reg |= mask;
}

static void light_off(uint8_t *reg, uint8_t mask)
{
    *reg &= (uint8_t)~mask;
}

static void light_toggle(uint8_t *reg, uint8_t mask)
{
    *reg ^= mask;
}

static bool light_is_on(uint8_t reg, uint8_t mask)
{
    return (reg & mask) != 0u;
}

static void show_status(uint8_t reg)
{
    printf("Register = 0x%02X\n", (unsigned)reg);
}

int main(void)
{
    uint8_t light_reg = 0;

    show_status(light_reg);

    light_on(&light_reg, LOW_BEAM);
    show_status(light_reg);

    light_on(&light_reg, LEFT_SIGNAL);
    show_status(light_reg);

    light_off(&light_reg, LOW_BEAM);
    show_status(light_reg);

    light_toggle(&light_reg, RIGHT_SIGNAL);
    show_status(light_reg);

    printf("Left signal: %s\n",
           light_is_on(light_reg, LEFT_SIGNAL) ? "ON" : "OFF");

    return 0;
}
