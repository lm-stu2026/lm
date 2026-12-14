#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* ---- 野火指南者：KEY1 = PA0，KEY2 = PC13，按下接地，用外部中断(EXTI)检测 ---- */
#define KEY1_PORT             GPIOA
#define KEY1_PIN              GPIO_Pin_0
#define KEY1_GPIO_CLK         RCC_APB2Periph_GPIOA
#define KEY1_EXTI_PORT_SOURCE GPIO_PortSourceGPIOA
#define KEY1_EXTI_PIN_SOURCE  GPIO_PinSource0
#define KEY1_EXTI_LINE        EXTI_Line0
#define KEY1_EXTI_IRQn        EXTI0_IRQn

#define KEY2_PORT             GPIOC
#define KEY2_PIN              GPIO_Pin_13
#define KEY2_GPIO_CLK         RCC_APB2Periph_GPIOC
#define KEY2_EXTI_PORT_SOURCE GPIO_PortSourceGPIOC
#define KEY2_EXTI_PIN_SOURCE  GPIO_PinSource13
#define KEY2_EXTI_LINE        EXTI_Line13
#define KEY2_EXTI_IRQn        EXTI15_10_IRQn

#define KEY_PRESSED_LEVEL     0     /* 按下读到低电平；若板子按下是高电平，改成 1 */
#define KEY_CONFIRM_CNT       10    /* 中断来之后，主循环再确认 10 次(约 10ms)电平才认 */

void    KEY_Init(void);             /* 引脚 + EXTI + NVIC 一起配好 */
uint8_t KEY1_Pressed(void);         /* 每 1ms 调用一次；检测到一次按下返回 1，长按只算一次 */
uint8_t KEY2_Pressed(void);

#endif
