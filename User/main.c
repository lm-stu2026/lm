#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "led.h"
#include "key.h"
#include "usart.h"

/**
  * @brief  K1 控制 RGB 灯循环，K2 控制 SOS 蜂鸣器，串口收 1 亮红灯、收 2 灭灯
  * @note   时基：SysTick 1ms 中断，灯的颜色切换、蜂鸣器节奏、按键消抖都由它计时；
  *         K1 按一下开始 红->绿->蓝->白 循环（每色 1s），再按一下全灭；
  *         K2 按一下蜂鸣器 SOS，再按一下停止；
  *         串口1 波特率 115200，上电/复位先发 reset，之后收 '1' 亮红灯、收 '2' 灭灯；
  *         上电默认灯灭、蜂鸣器不响。
  */
int main(void)
{
	uint8_t  led_on  = 0;       /* 灯循环开关标志，0 = 关 */
	uint8_t  beep_on = 0;       /* 蜂鸣器开关标志，0 = 关 */
	uint8_t  ch;                /* 串口收发的临时字节 */
	uint32_t last_tick;         /* 上一次处理的 ms 时刻 */

	Delay_Init();               /* 配 SysTick 1ms 中断，整个程序的时间基准 */
	USART_Config();             /* 串口1：115200，PA9 = TX，PA10 = RX */
	KEY_Init();                 /* K1 = PA0，K2 = PC13，外部中断 */
	BEEP_Init();                /* 蜂鸣器 PA8 */
	LED_Init();                 /* RGB 灯 PB0/PB1/PB5 */

	LED_All_Off();              /* 上电默认全关 */
	BEEP_Off();

	/* 上电或按 reset 后先给电脑发一句 reset，用来确认串口通了 */
	USART_SendString("reset\r\n");

	last_tick = Delay_GetTick();

	while (1)
	{
		/* ---------- 每 1ms 处理一次：按键、灯、蜂鸣器 ---------- */
		if (Delay_GetTick() != last_tick)
		{
			last_tick = Delay_GetTick();

			/* K1：按一下开始灯循环，再按一下全灭 */
			if (KEY1_Pressed())
			{
				led_on = !led_on;

				if (led_on)
				{
					LED_RGB_Start();        /* 从红灯开始，SysTick 计时换色 */
				}
				else
				{
					LED_RGB_Stop();
				}
			}

			/* K2：按一下响，再按一下停 */
			if (KEY2_Pressed())
			{
				beep_on = !beep_on;

				Buzzer_SOS_Reset();         /* 每次切换都从 SOS 第一声开始 */
				if (!beep_on)
				{
					BEEP_Off();
				}
			}

			LED_RGB_Task();                 /* 灯：按 ms 计数换色 */
			if (beep_on)
			{
				Buzzer_SOS_Task();          /* 蜂鸣器：按 ms 计数走 SOS */
			}
		}

		/* ---------- 串口指令：1 = 亮红灯，2 = 灭灯 ---------- */
		if (USART_ReceiveByte(&ch))
		{
			if (ch == '1')
			{
				led_on = 0;                 /* 关掉循环，交给手动控制 */
				LED_Red_Only();
				USART_SendString("LED:RED\r\n");
			}
			else if (ch == '2')
			{
				led_on = 0;
				LED_RGB_Stop();
				USART_SendString("LED:OFF\r\n");
			}
			else if ((ch == '\r') || (ch == '\n'))
			{
				USART_SendString("\r\n");   /* 回车统一回显成换行 */
			}
			else
			{
				USART_SendByte(ch);         /* 其他字符原样回显 */
			}
		}
	}
}
