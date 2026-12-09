#include "stm32f10x.h"

/**
  ******************************************************************************
  * @file    main.c
  * @brief   蜂鸣器（BEEP）实验 —— 2026-12-09
  *          PB8 推挽输出驱动蜂鸣器，周期鸣叫
  ******************************************************************************
  */

/* ---------------------- 用户可修改的配置 ---------------------- */
#define BEEP_PORT          GPIOB                    /* 蜂鸣器所在端口 */
#define BEEP_PIN           GPIO_Pin_8               /* 蜂鸣器所在引脚 */
#define BEEP_GPIO_RCC      RCC_APB2Periph_GPIOB     /* 端口时钟 */
#define BEEP_ON_LEVEL      Bit_SET                  /* 高电平鸣叫；低电平驱动改成 Bit_RESET */

/* 蜂鸣器 GPIO 初始化 */
static void BEEP_GPIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(BEEP_GPIO_RCC, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

	/* 上电默认关闭蜂鸣器 */
	if (BEEP_ON_LEVEL == Bit_SET)
	{
		GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
	}
	else
	{
		GPIO_SetBits(BEEP_PORT, BEEP_PIN);
	}
}

/* 蜂鸣器鸣叫 */
static void BEEP_On(void)
{
	if (BEEP_ON_LEVEL == Bit_SET)
	{
		GPIO_SetBits(BEEP_PORT, BEEP_PIN);
	}
	else
	{
		GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
	}
}

/* 蜂鸣器静音 */
static void BEEP_Off(void)
{
	if (BEEP_ON_LEVEL == Bit_SET)
	{
		GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
	}
	else
	{
		GPIO_SetBits(BEEP_PORT, BEEP_PIN);
	}
}

/* 粗略毫秒延时（主频 72MHz，软件循环，仅用于蜂鸣器节拍） */
static void Delay_ms(uint32_t ms)
{
	volatile uint32_t i;

	while (ms--)
	{
		for (i = 0; i < 7200; i++)
		{
			__NOP();
		}
	}
}

int main(void)
{
	uint8_t i;

	BEEP_GPIO_Init();

	/* 开机三短鸣，确认蜂鸣器工作正常 */
	for (i = 0; i < 3; i++)
	{
		BEEP_On();
		Delay_ms(100);
		BEEP_Off();
		Delay_ms(100);
	}

	Delay_ms(500);

	/* 主循环：鸣叫 200ms，静音 800ms */
	while (1)
	{
		BEEP_On();
		Delay_ms(200);

		BEEP_Off();
		Delay_ms(800);
	}
}

/*********************************************END OF FILE**********************/