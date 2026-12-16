#include "freertos_task.h"
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "delay.h"
#include "led.h"
#include "beep.h"
#include "key.h"
#include "usart.h"
#include "dht11.h"

/* SysTick_Handler（stm32f10x_it.c）靠这个标志决定要不要把节拍交给调度器 */
volatile unsigned char g_freertos_started = 0;

static uint8_t led_on  = 0;     /* 灯循环开关 */
static uint8_t beep_on = 0;     /* 蜂鸣器开关 */

/* 串口发送无符号整数 */
static void SendUInt(uint32_t value)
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

/* ---------- 灯任务：10ms 跑一次状态机，换色时间由 SysTick 的 ms 计数决定 ---------- */
static void LED_Task(void *pvParameters)
{
	while (1)
	{
		LED_RGB_Task();
		vTaskDelay(10);
	}
}

/* ---------- 按键任务：1ms 扫一次，Key 模块内部确认 10 次 = 10ms 消抖 ---------- */
static void KEY_Task(void *pvParameters)
{
	while (1)
	{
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

		if (KEY2_Pressed())
		{
			beep_on = !beep_on;
			Buzzer_SOS_Reset();

			if (!beep_on)
			{
				BEEP_Off();
			}
		}

		vTaskDelay(1);
	}
}

/* ---------- 蜂鸣器任务：1ms 跑一次 SOS 状态机 ---------- */
static void BEEP_Task(void *pvParameters)
{
	while (1)
	{
		if (beep_on)
		{
			Buzzer_SOS_Task();
		}

		vTaskDelay(1);
	}
}

/* ---------- 串口任务：收到 1 亮红灯，收到 2 灭灯，其他字符回显 ---------- */
static void UART_Task(void *pvParameters)
{
	uint8_t ch;

	while (1)
	{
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

		vTaskDelay(10);
	}
}

/* ---------- 温湿度任务：每 2 秒读一次 DHT11 并从串口打印 ----------
 * 优先级最高：DHT11 是单总线位操作，读的时候不能被别的任务打断（约 4ms） */
static void DHT11_Task(void *pvParameters)
{
	DHT11_Data_t data;
	uint8_t      ret;
	uint8_t      temp;

	while (1)
	{
		vTaskDelay(2000);

		ret = DHT11_Read(&data);

		if (ret == 0)
		{
			temp = data.temp_int;

			USART_SendString("Temp:");
			if (temp & 0x80)
			{
				USART_SendByte('-');
				temp &= 0x7F;
			}
			SendUInt(temp);
			if (data.temp_dec != 0)
			{
				USART_SendByte('.');
				SendUInt(data.temp_dec);
			}

			USART_SendString("C Humi:");
			SendUInt(data.humi_int);
			if (data.humi_dec != 0)
			{
				USART_SendByte('.');
				SendUInt(data.humi_dec);
			}
			USART_SendString("%\r\n");
		}
		else if (ret == 1)
		{
			USART_SendString("DHT11 ERROR: no response\r\n");
		}
		else
		{
			USART_SendString("DHT11 ERROR: checksum\r\n");
		}
	}
}

void FreeRTOS_Start(void)
{
	xTaskCreate(LED_Task,   "LED",   128, NULL, 2, NULL);
	xTaskCreate(KEY_Task,   "KEY",   128, NULL, 3, NULL);
	xTaskCreate(BEEP_Task,  "BEEP",  128, NULL, 2, NULL);
	xTaskCreate(UART_Task,  "UART",  192, NULL, 2, NULL);
	xTaskCreate(DHT11_Task, "DHT11", 192, NULL, 4, NULL);

	/* 先关掉 SysTick 中断，等调度器自己配好再放节拍进来，避免空指针 */
	SysTick->CTRL &= ~(1UL << 1);
	g_freertos_started = 1;

	vTaskStartScheduler();      /* 启动调度器，正常情况不返回 */

	while (1)                   /* 万一内存不够启动失败，停在这里 */
	{
	}
}

/* FreeRTOS 栈溢出钩子（configCHECK_FOR_STACK_OVERFLOW = 2 时必须有） */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	(void)xTask;
	(void)pcTaskName;

	taskDISABLE_INTERRUPTS();
	while (1)
	{
	}
}
