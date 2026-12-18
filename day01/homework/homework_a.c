#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DRIVER_DOOR    0u
#define PASSENGER_DOOR 1u
#define SEAT_BELT      2u
#define ENGINE         3u

/* 提示：可以参考 ../examples/bits.c 自己实现一个 print_bits()，方便同时看十六进制和二进制 */

void set_bit(uint8_t *reg, uint8_t bit)
{
    if(reg != NULL && bit <= 7){
        *reg |= 1u << bit;
    }
    /* TODO: 将 *reg 的第 bit 位置 1（不能破坏其他位） */
}

void clear_bit(uint8_t *reg, uint8_t bit)
{
    if(bit<=7){
        *reg &= ~(1u <<bit);
    }
}

void toggle_bit(uint8_t *reg, uint8_t bit)
{

    *reg ^= (1u << bit);
}

bool get_bit(uint8_t reg, uint8_t bit)
{

    if((reg & (1u<<bit)) == 0){
        return false;
    }
    return true;
}

int main(void)
{
    uint8_t body_status = 0xA0;
    uint8_t* p = &body_status;
    /*
     * TODO: 按 Day01_教材.md 3.1.3 顺序完成操作并逐步打印状态：
     * 1. 初始寄存器 0x00
     * 2. 打开主驾驶车门
     * 3. 系好安全带
     * 4. 启动发动机
     * 5. 关闭主驾驶车门
     * 6. 翻转副驾驶车门状态
     * 7. 检查发动机是否运行
     * 8. 检查主驾驶车门是否打开
     */
    printf("Initial: 0x%02X\n", (unsigned)body_status);

    set_bit(p,0);
    printf("step1: 0x%02X\n", (unsigned)body_status);
    set_bit(p,2);
    printf("step2: 0x%02X\n", (unsigned)body_status);
    set_bit(p,3);
    printf("step3: 0x%02X\n", (unsigned)body_status);
    clear_bit(p,0);
    printf("step4: 0x%02X\n", (unsigned)body_status);
    toggle_bit(p,1);
    printf("step5: 0x%02X\n", (unsigned)body_status);
    get_bit(body_status,3);
    printf("step6: 0x%02X\n", (unsigned)body_status);
    get_bit(body_status,0);
    printf("end: 0x%02X\n", (unsigned)body_status);
    set_bit(NULL, 2);
    printf("end: 0x%02X\n", (unsigned)body_status);
    set_bit(&body_status, 8);
    printf("end: 0x%02X\n", (unsigned)body_status);
    clear_bit(&body_status, 255);
    printf("end: 0x%02X\n", (unsigned)body_status);
    return 0;
    
}
