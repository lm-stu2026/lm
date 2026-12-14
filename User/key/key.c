#include "key.h"

/* 中断里只置标志，消抖和确认放在主循环做，避免在中断里死等 */
static volatile uint8_t key1_evt = 0;
static volatile uint8_t key2_evt = 0;

void KEY_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	EXTI_InitTypeDef  EXTI_InitStructure;
	NVIC_InitTypeDef  NVIC_InitStructure;

	/* 按键用外部中断，必须开 GPIO 和 AFIO 时钟 */
	RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

	/* --- 引脚：上拉输入，默认高电平，按下变低 --- */
	GPIO_InitStructure.GPIO_Pin  = KEY1_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin  = KEY2_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

	/* --- PA0 映射到 EXTI0，下降沿触发 --- */
	GPIO_EXTILineConfig(KEY1_EXTI_PORT_SOURCE, KEY1_EXTI_PIN_SOURCE);

	EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
	EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);

	/* --- PC13 映射到 EXTI13，下降沿触发（共用 EXTI15_10 中断入口） --- */
	GPIO_EXTILineConfig(KEY2_EXTI_PORT_SOURCE, KEY2_EXTI_PIN_SOURCE);

	EXTI_InitStructure.EXTI_Line    = KEY2_EXTI_LINE;
	EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);

	/* --- NVIC：两组中断，优先级低于 SysTick 之外的其他外设先不管 --- */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_EXTI_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_EXTI_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	/* 上电先清掉可能的挂起标志 */
	EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
	EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
}

/* 通用按键确认：每 1ms 调用一次，靠主循环节拍完成消抖 */
static uint8_t Key_Confirm(GPIO_TypeDef *port, uint16_t pin, volatile uint8_t *evt,
                           uint8_t *cnt, uint8_t *hold)
{
	/* 已经触发过一次，必须等松手 */
	if (*hold)
	{
		if (GPIO_ReadInputDataBit(port, pin) != KEY_PRESSED_LEVEL)
		{
			*hold = 0;
		}
		*evt = 0;
		return 0;
	}

	/* 中断里来了一个下降沿，开始计时确认 */
	if (*evt)
	{
		*evt = 0;
		*cnt = KEY_CONFIRM_CNT;
	}

	if (*cnt)
	{
		(*cnt)--;

		if ((*cnt == 0) && (GPIO_ReadInputDataBit(port, pin) == KEY_PRESSED_LEVEL))
		{
			*hold = 1;              /* 只报一次，长按不重复触发 */
			return 1;
		}
	}

	return 0;
}

uint8_t KEY1_Pressed(void)
{
	static uint8_t cnt  = 0;
	static uint8_t hold = 0;

	return Key_Confirm(KEY1_PORT, KEY1_PIN, &key1_evt, &cnt, &hold);
}

uint8_t KEY2_Pressed(void)
{
	static uint8_t cnt  = 0;
	static uint8_t hold = 0;

	return Key_Confirm(KEY2_PORT, KEY2_PIN, &key2_evt, &cnt, &hold);
}

/* ---------------- 中断服务函数 ---------------- */

/* KEY1：PA0 -> EXTI0 */
void EXTI0_IRQHandler(void)
{
	if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
	{
		key1_evt = 1;                       /* 只记事件，立刻退出中断 */
		EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
	}
}

/* KEY2：PC13 -> EXTI13，和 EXTI10~15 共用一个中断入口 */
void EXTI15_10_IRQHandler(void)
{
	if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
	{
		key2_evt = 1;
		EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
	}
}
