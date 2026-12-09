#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);          /* 初始化滴答定时器 */
void Delay_a(uint32_t ms);      /* 毫秒延时，Delay_a(100) = 100ms */
void Delay_us(uint32_t us);     /* 微秒延时 */

#endif