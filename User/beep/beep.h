#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* -------- 硬件连接：野火指南者 PA8 -> R19 1K -> SS8050 三极管 -> 蜂鸣器 -------- */
#define BEEP_PORT        GPIOA
#define BEEP_PIN         GPIO_Pin_8
#define BEEP_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BEEP_ON_LEVEL    Bit_SET        /* 高电平鸣叫；若你的板子是低电平驱动，改成 Bit_RESET */

/* 蜂鸣器状态机 */
typedef enum
{
	BEEP_STATE_OFF = 0,                 /* 不响 */
	BEEP_STATE_ON  = 1                  /* 响   */
} BEEP_State_t;

void         BEEP_Init(void);                       /* 初始化蜂鸣器引脚 */
void         BEEP_On(void);                         /* 蜂鸣器响 */
void         BEEP_Off(void);                        /* 蜂鸣器不响 */
void         BEEP_Set(BEEP_State_t state);          /* 按状态设置响/不响 */
BEEP_State_t BEEP_Toggle(BEEP_State_t state);       /* 状态取反，返回新状态 */

#endif