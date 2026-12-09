#include "beep.h"

void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    Beep_Off();   /* 上电默认不响 */
}

void Beep_On(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);    /* 高电平驱动（按原理图） */
}

void Beep_Off(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}