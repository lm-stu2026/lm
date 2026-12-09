#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* ---- 野火指南者按键：KEY1 = PA0，KEY2 = PC13，按下接地 ---- */
#define KEY1_PORT            GPIOA
#define KEY1_PIN             GPIO_Pin_0
#define KEY1_GPIO_CLK        RCC_APB2Periph_GPIOA

#define KEY2_PORT            GPIOC
#define KEY2_PIN             GPIO_Pin_13
#define KEY2_GPIO_CLK        RCC_APB2Periph_GPIOC

#define KEY_PRESSED_LEVEL    0      /* 按下读到低电平；若你的板子按下是高电平，改成 1 */

void    KEY_Init(void);             /* 按键引脚初始化（上拉输入） */
uint8_t KEY1_Pressed(void);         /* 每 1ms 调用一次；检测到一次按下返回 1，长按只算一次 */
uint8_t KEY2_Pressed(void);

#endif
