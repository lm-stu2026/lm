#include "delay.h"

/* 系统时钟 72MHz，SysTick 计数 1ms = 72000 次 */
static uint32_t fac_ms = 72000;
static uint32_t fac_us = 72;

/* 初始化：配置 SysTick 为 1ms 中断周期，仅用于计时 */
void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);  /* 1ms 中断一次 */
}

/* 毫秒延时（查询计数方式，不占用中断） */
void Delay_a(uint32_t ms)
{
    uint32_t start = SysTick->VAL;
    uint32_t reload = SysTick->LOAD + 1;
    uint32_t ticks = ms * fac_ms;   /* 需要等待的节拍数 */

    while (ticks)
    {
        uint32_t now = SysTick->VAL;
        uint32_t elapsed;

        if (now <= start)
            elapsed = start - now;          /* 未回绕 */
        else
            elapsed = reload - now + start; /* 已回绕 */

        if (elapsed >= ticks)
            break;

        ticks -= elapsed;
        start = now;
    }
}

/* 微秒延时（简单循环） */
void Delay_us(uint32_t us)
{
    uint32_t i;
    for (i = 0; i < us * fac_us / 72; i++)
        __NOP();
}