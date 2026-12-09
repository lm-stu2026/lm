#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* ---- 野火指南者：PA8(网络标号 BEEP) -> R19 1K -> SS8050 -> 蜂鸣器，高电平鸣叫 ---- */
#define BEEP_PORT        GPIOA
#define BEEP_PIN         GPIO_Pin_8
#define BEEP_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BEEP_ON_LEVEL    Bit_SET

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Set(uint8_t on);

void Buzzer_SOS_Task(void);   /* 非阻塞 SOS 状态机，主循环每 1ms 调用一次 */
void Buzzer_SOS_Reset(void);  /* 停止 SOS 并复位到第一个状态 */

/* 兼容小写写法 */
#define Beep_Init   BEEP_Init
#define Beep_On     BEEP_On
#define Beep_Off    BEEP_Off

#endif
