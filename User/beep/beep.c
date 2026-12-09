#include "beep.h"

/**
  * @brief  蜂鸣器初始化：PA8 推挽输出，上电默认不响
  */
void BEEP_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

	BEEP_Off();
}

/**
  * @brief  蜂鸣器响
  */
void BEEP_On(void)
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

/**
  * @brief  蜂鸣器不响
  */
void BEEP_Off(void)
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

/**
  * @brief  按状态设置蜂鸣器
  * @param  state：BEEP_STATE_ON 响，BEEP_STATE_OFF 不响
  */
void BEEP_Set(BEEP_State_t state)
{
	if (state == BEEP_STATE_ON)
	{
		BEEP_On();
	}
	else
	{
		BEEP_Off();
	}
}

/**
  * @brief  状态取反
  * @param  state：当前状态
  * @retval 取反后的状态
  */
BEEP_State_t BEEP_Toggle(BEEP_State_t state)
{
	if (state == BEEP_STATE_ON)
	{
		return BEEP_STATE_OFF;
	}
	return BEEP_STATE_ON;
}