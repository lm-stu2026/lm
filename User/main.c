#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "freertos_task.h"
#include "dht11.h"
#include "lcd_demo.h"

/**
  * @brief  DHT11 温湿度传感器 + 串口1 显示
  * @note   串口 115200 8-N-1，每 2 秒读一次，输出 "Temp:29C Humi:16%"
  *         K1 切换 RGB 彩灯循环，K2 开关 SOS 蜂鸣器，串口收到字符原样回显。
  *         DHT11 的微秒时序用 DWT 周期计数器实现，SysTick 1ms 中断照常工作。
  */

#define DHT11_SAMPLE_MS   2000          /* 采样周期，DHT11 最快 1 秒一次 */

/* 串口发送一个无符号整数（不依赖 printf，省 Flash） */
static void USART_SendUInt(uint32_t value)
{
	char    buf[10];
	uint8_t i = 0;

	if (value == 0)
	{
		USART_SendByte('0');
		return;
	}

	while (value > 0)
	{
		buf[i++] = (char)('0' + (value % 10));
		value /= 10;
	}

	while (i > 0)
	{
		USART_SendByte((uint8_t)buf[--i]);
	}
}

/* 读一次并打印一行结果 */
static void DHT11_Report(void)
{
	DHT11_Data_t data;
	uint8_t      ret;
	uint8_t      temp;

	ret = DHT11_Read(&data);

	if (ret == 0)
	{
		/* 温度最高位为 1 表示零下，取低 7 位 */
		temp = data.temp_int;

		USART_SendString("Temp:");
		if (temp & 0x80)
		{
			USART_SendByte('-');
			temp &= 0x7F;
		}
		USART_SendUInt(temp);
		if (data.temp_dec != 0)
		{
			USART_SendByte('.');
			USART_SendUInt(data.temp_dec);
		}

		USART_SendString("C Humi:");
		USART_SendUInt(data.humi_int);
		if (data.humi_dec != 0)
		{
			USART_SendByte('.');
			USART_SendUInt(data.humi_dec);
		}
		USART_SendString("%\r\n");
	}
	else if (ret == 1)
	{
		USART_SendString("DHT11 ERROR: no response (check VCC/DATA/GND and pull-up)\r\n");
	}
	else if (ret == 2)
	{
		USART_SendString("DHT11 ERROR: checksum\r\n");
	}
	else
	{
		USART_SendString("DHT11 ERROR: bad parameter\r\n");
	}
}

int main(void)
{
	uint8_t  led_on  = 0;           /* 彩灯循环开关标志，0 = 关 */
	uint8_t  beep_on = 0;           /* 蜂鸣器 SOS 开关标志，0 = 关 */
	uint8_t  ch;                    /* 串口收到的字节 */
	uint32_t last_tick;             /* 上一次 1ms 处理的时刻 */
	uint32_t last_sample;           /* 上一次采集 DHT11 的时刻 */

	Delay_Init();                   /* SysTick 1ms 中断，给按键和彩灯做时基 */
	USART_Config();                 /* 串口1 115200，PA9 = TX，PA10 = RX */
	KEY_Init();                     /* K1 = PA0，K2 = PC13，外部中断 */
	BEEP_Init();                    /* 蜂鸣器 PA8 */
	LED_Init();                     /* RGB 灯 PB0/PB1/PB5 */
	DHT11_Init();                   /* 温湿度传感器 PB13 */
	LCD_Demo_Init();               /* 液晶显示姓名/学号 + 触摸（新增） */

	LED_All_Off();
	BEEP_Off();

	USART_SendString("\r\n----- DHT11 -> USART1 -> PC (DWT timing) -----\r\n");
	USART_SendString("Baud 115200 8-N-1. Sampling DHT11 every 2 seconds.\r\n");
	USART_SendString("KEY1 toggles LED, KEY2 toggles BEEP. Type a char to echo.\r\n");

	last_tick   = Delay_GetTick();
	last_sample = last_tick;

	/* ---- 用 FreeRTOS 接管：建任务并启动调度器，本函数不再返回，下面的 while 不会执行 ---- */
	FreeRTOS_Start();

	while (1)
	{
		/* ---------- 每 1ms 处理一次按键、彩灯、蜂鸣器 ---------- */
		if (Delay_GetTick() != last_tick)
		{
			last_tick = Delay_GetTick();

			/* K1：按一下开始彩灯循环，再按一下全灭 */
			if (KEY1_Pressed())
			{
				led_on = !led_on;

				if (led_on)
				{
					LED_RGB_Start();
				}
				else
				{
					LED_RGB_Stop();
				}
			}

			/* K2：按一下响 SOS，再按一下停 */
			if (KEY2_Pressed())
			{
				beep_on = !beep_on;

				Buzzer_SOS_Reset();
				if (!beep_on)
				{
					BEEP_Off();
				}
			}

			LED_RGB_Task();
			if (beep_on)
			{
				Buzzer_SOS_Task();
			}
		}

		/* ---------- 每 2 秒读一次温湿度并打印 ---------- */
		if ((uint32_t)(Delay_GetTick() - last_sample) >= DHT11_SAMPLE_MS)
		{
			last_sample = Delay_GetTick();
			DHT11_Report();
		}

		/* ---------- 串口命令：1 = 亮红灯，2 = 灭灯，其它字符回显 ---------- */
		if (USART_ReceiveByte(&ch))
		{
			if (ch == '1')
			{
				led_on = 0;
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
				USART_SendString("\r\n");
			}
			else
			{
				USART_SendByte(ch);
			}
		}
	}
}
