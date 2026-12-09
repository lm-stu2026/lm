#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

/* 响、不响的时间，可自行修改（单位 ms） */
#define BEEP_ON_TIME_MS     200
#define BEEP_OFF_TIME_MS    800

/**
  * @brief  蜂鸣器响 / 不响交替（状态机 + 自定义延时）
  * @note   野火指南者：PA8 经 SS8050 驱动蜂鸣器，高电平鸣叫
  */
int main(void)
{
	BEEP_State_t current_state = BEEP_STATE_OFF;    /* 当前状态，初始为“不响” */

	BEEP_Init();                                    /* 蜂鸣器引脚初始化 */
	Delay_Init();                                   /* 延时模块初始化 */

	while (1)
	{
		switch (current_state)
		{
			case BEEP_STATE_ON:                     /* 状态一：响 */
				BEEP_On();
				Delay_ms(BEEP_ON_TIME_MS);
				current_state = BEEP_STATE_OFF;     /* 切到下一个状态 */
				break;

			case BEEP_STATE_OFF:                    /* 状态二：不响 */
				BEEP_Off();
				Delay_ms(BEEP_OFF_TIME_MS);
				current_state = BEEP_STATE_ON;
				break;

			default:                                /* 异常保护，回到“不响” */
				BEEP_Off();
				current_state = BEEP_STATE_OFF;
				break;
		}
	}
}