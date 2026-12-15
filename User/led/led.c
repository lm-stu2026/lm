#include "led.h"
#include "delay.h"

#define T_STEP   1000       /* 每种颜色保持 1000ms，用 SysTick 时基计时，可自定义 */

static uint8_t  rgb_running = 0;    /* 1 = 循环运行中 */
static uint8_t  rgb_state   = 0;    /* 0 = 红，1 = 绿，2 = 蓝，3 = 白 */
static uint32_t rgb_last    = 0;    /* 上一次换色时的 ms 计数 */

void LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = LED_G_PIN | LED_B_PIN | LED_R_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LED_PORT, &GPIO_InitStructure);

	LED_All_Off();
}

static void LED_Write(uint16_t pin, uint8_t on)
{
	uint8_t level;

	if (on)
	{
		level = (LED_ON_LEVEL == Bit_SET) ? 1 : 0;
	}
	else
	{
		level = (LED_ON_LEVEL == Bit_SET) ? 0 : 1;
	}

	if (level)
	{
		GPIO_SetBits(LED_PORT, pin);
	}
	else
	{
		GPIO_ResetBits(LED_PORT, pin);
	}
}

void LED_G_On(void)  { LED_Write(LED_G_PIN, 1); }
void LED_G_Off(void) { LED_Write(LED_G_PIN, 0); }
void LED_B_On(void)  { LED_Write(LED_B_PIN, 1); }
void LED_B_Off(void) { LED_Write(LED_B_PIN, 0); }
void LED_R_On(void)  { LED_Write(LED_R_PIN, 1); }
void LED_R_Off(void) { LED_Write(LED_R_PIN, 0); }

void LED_All_Off(void)
{
	LED_G_Off();
	LED_B_Off();
	LED_R_Off();
}

void LED_White_On(void)
{
	LED_G_On();
	LED_B_On();
	LED_R_On();
}

static void LED_Show(uint8_t st)
{
	switch (st)
	{
		case 0:  LED_All_Off(); LED_R_On();  break;
		case 1:  LED_All_Off(); LED_G_On();  break;
		case 2:  LED_All_Off(); LED_B_On();  break;
		default: LED_White_On();             break;
	}
}

void LED_RGB_Start(void)
{
	rgb_state   = 0;
	rgb_last    = Delay_GetTick();
	rgb_running = 1;
	LED_Show(0);
}

void LED_RGB_Stop(void)
{
	rgb_running = 0;
	rgb_state   = 0;
	LED_All_Off();
}

void LED_Red_Only(void)
{
	rgb_running = 0;
	rgb_state   = 0;
	LED_All_Off();
	LED_R_On();
}

void LED_RGB_Task(void)
{
	if (!rgb_running)
	{
		return;
	}

	if ((Delay_GetTick() - rgb_last) >= T_STEP)
	{
		rgb_last += T_STEP;
		rgb_state = (uint8_t)((rgb_state + 1) & 0x03);
		LED_Show(rgb_state);
	}
}
