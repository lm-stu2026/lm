#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

#define KEY1_PORT  GPIOA
#define KEY1_PIN   GPIO_Pin_0

#define KEY2_PORT  GPIOC
#define KEY2_PIN   GPIO_Pin_13

// 返回值定义
#define KEY_NONE   0
#define KEY1_PRESS 1
#define KEY2_PRESS 2

void Key_Init(void);
uint8_t Key_Scan(void); // 扫描按键，每10ms调用一次

#endif