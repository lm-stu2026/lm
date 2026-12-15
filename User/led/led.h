#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/* ---- 野火指南者 LED：G=PB0、B=PB1、R=PB5，共阳接法，低电平点亮 ---- */
#define LED_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_PORT        GPIOB
#define LED_G_PIN       GPIO_Pin_0
#define LED_B_PIN       GPIO_Pin_1
#define LED_R_PIN       GPIO_Pin_5

#define LED_ON_LEVEL    Bit_RESET   /* 低电平点亮；若板子是高电平点亮，改成 Bit_SET */

void LED_Init(void);
void LED_G_On(void);   void LED_G_Off(void);
void LED_B_On(void);   void LED_B_Off(void);
void LED_R_On(void);   void LED_R_Off(void);
void LED_All_Off(void);
void LED_White_On(void);    /* 三色同时亮 = 白色 */

void LED_RGB_Start(void);   /* 开始 红->绿->蓝->白 循环（SysTick 精准定时） */
void LED_RGB_Stop(void);    /* 停止循环，状态回到红灯起点，三色全灭 */
void LED_Red_Only(void);    /* 只亮红灯（串口指令 1 用） */
void LED_RGB_Task(void);    /* 1ms 调用一次，用 SysTick 时基判断是否该换色 */

#endif
