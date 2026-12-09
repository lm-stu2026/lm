#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);          /* 初始化延时模块 */
void Delay_us(uint32_t us);     /* 微秒延时 */
void Delay_ms(uint32_t x);      /* 毫秒延时，Delay_ms(100) = 100ms */

#define Delay_a(x)  Delay_ms(x) /* 兼容旧写法：Delay_a(1) 等价 1ms */

#endif
