#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);          /* 初始化延时模块（计算 SysTick 的 1us 计数） */
void Delay_us(uint32_t x);      /* 微秒级延时，x 单位：us */
void Delay_ms(uint32_t x);      /* 毫秒级延时，x 单位：ms，可自定义，如 Delay_ms(100) */

#endif