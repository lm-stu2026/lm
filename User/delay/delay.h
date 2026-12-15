#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void     Delay_Init(void);          /* 配置 SysTick 1ms 中断，作为整个程序的时间基准 */
uint32_t Delay_GetTick(void);       /* 取 1ms 计数，单位 ms，溢出自动回绕 */
void     Delay_us(uint32_t us);     /* 微秒延时（循环近似，用于很短的等待） */
void     Delay_ms(uint32_t x);      /* 毫秒延时，基于 SysTick 中断计数，精准 */

#define Delay_a(x)  Delay_ms(x)     /* 兼容旧写法 */

#endif
