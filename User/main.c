#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "led.h"
#include "key.h"
#include "usart.h"

/**
  * @brief  K1 控制 RGB 灯亮灭，K2 控制 SOS 蜂鸣器开关，串口和电脑收发数据
  * @note   K1 按一下灯开始 红->绿->蓝->白 循环，再按一下全灭；
  *         K2 按一下蜂鸣器开始 SOS 鸣叫，再按一下停止；
  *         两个按键都用外部中断检测：K1=EXTI0(PA0)、K2=EXTI13(PC13)，中断里只置标志；
  *         串口1 波特率 115200，上电/复位先发一句 reset，之后收到什么回什么；
  *         上电默认灯灭、蜂鸣器不响。
  */
int main(void)
{
	uint8_t led_on  = 0;        /* 灯开关标志，0 = 关 */
	uint8_t beep_on = 0;        /* 蜂鸣器开关标志，0 = 关 */
	uint8_t ch;                 /* 串口收发的临时字节 */

	Delay_Init();               /* 延时模块 */
	USART_Config();             /* 串口1：115200，PA9 = TX，PA10 = RX */
	KEY_Init();                 /* K1 = PA0，K2 = PC13 */
	BEEP_Init();                /* 蜂鸣器 PA8 */
	LED_Init();                 /* RGB 灯 PB0/PB1/PB5 */

	LED_All_Off();              /* 上电默认全关 */
	BEEP_Off();

	/* 上电或按 reset 后先给电脑发一句 reset，用来确认串口通了 */
	USART_SendString("reset\r\n");

	while (1)
	{
		Delay_ms(1);            /* 1ms 节拍：按键确认和两个状态机都靠它 */

		/* K1：按一下开灯，再按一下关灯 */
		if (KEY1_Pressed())
		{
			led_on = !led_on;

			if (led_on)
			{
				LED_RGB_Reset();    /* 从红灯开始循环 */
			}
			else
			{
				LED_RGB_Reset();    /* 关灯时复位状态 */
				LED_All_Off();
			}
		}

		/* K2：按一下响，再按一下停 */
		if (KEY2_Pressed())
		{
			beep_on = !beep_on;

			Buzzer_SOS_Reset();     /* 每次切换都从 SOS 第一声开始 */
			if (!beep_on)
			{
				BEEP_Off();
			}
		}

		/* 只有开启时才推进对应状态机 */
		if (led_on)
		{
			LED_RGB_Task();
		}

		if (beep_on)
		{
			Buzzer_SOS_Task();
		}

		/* 串口：收到什么就回什么，方便在电脑的串口助手里验证收发 */
		if (USART_ReceiveByte(&ch))
		{
			if ((ch == '\r') || (ch == '\n'))
			{
				USART_SendString("\r\n");   /* 回车统一回显成换行 */
			}
			else
			{
				USART_SendByte(ch);         /* 其余字符原样回显 */
			}
		}
	}
}
