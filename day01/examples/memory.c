#include <stdint.h>
#include <stdio.h>

static void change_by_value(int value)
{
    value = 100;
    printf("Inside change_by_value: %d\n", value);
}

static void change_by_pointer(int *value)
{
    if (value != NULL)
    {
        *value = 100;
    }
}

int main(void)
{
    int speed = 60;
    int *p = &speed;

    printf("=== Type sizes ===\n");
    printf("sizeof(char)     = %zu\n", sizeof(char));
    printf("sizeof(int)      = %zu\n", sizeof(int));
    printf("sizeof(long)     = %zu\n", sizeof(long));
    printf("sizeof(uint8_t)  = %zu\n", sizeof(uint8_t));
    printf("sizeof(uint16_t) = %zu\n", sizeof(uint16_t));
    printf("sizeof(uint32_t) = %zu\n", sizeof(uint32_t));
    printf("sizeof(p)        = %zu\n", sizeof(p));

    printf("\n=== Pointer ===\n");
    printf("speed  = %d\n", speed);
    printf("&speed = %p\n", (void *)&speed);
    printf("p      = %p\n", (void *)p);
    printf("*p     = %d\n", *p);
    printf("&p     = %p\n", (void *)&p);

    *p = 80;
    printf("\nAfter *p = 80: speed = %d\n", speed);

    change_by_value(speed);
    printf("After value call: speed = %d\n", speed);

    change_by_pointer(&speed);
    printf("After pointer call: speed = %d\n", speed);

    int rpm = 1500;
    p = &rpm;
    *p = 2000;
    printf("speed = %d\n", speed);
    printf("rpm = %d\n", rpm); 


    return 0;
}
