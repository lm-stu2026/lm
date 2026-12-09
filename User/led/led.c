#include "led.h"

#define T_STEP   500        /* 每种颜色保持时间（ms），可自定义 */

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

/* ---------------- RGB 状态机：红 -> 绿 -> 蓝 -> 白 ---------------- */
typedef enum
{
	RGB_RED = 0,
	RGB_GREEN,
	RGB_BLUE,
	RGB_WHITE
} RGBState_t;

static RGBState_t rgb_state = RGB_RED;
static uint32_t   rgb_timer = 0;

void LED_RGB_Task(void)
{
	rgb_timer += 1;                     /* 主循环 1ms 调用一次，这里按 1ms 计 */

	switch (rgb_state)
	{
		case RGB_RED:
			LED_All_Off();
			LED_R_On();
			if (rgb_timer >= T_STEP) { rgb_timer = 0; rgb_state = RGB_GREEN; }
			break;

		case RGB_GREEN:
			LED_All_Off();
			LED_G_On();
			if (rgb_timer >= T_STEP) { rgb_timer = 0; rgb_state = RGB_BLUE; }
			break;

		case RGB_BLUE:
			LED_All_Off();
			LED_B_On();
			if (rgb_timer >= T_STEP) { rgb_timer = 0; rgb_state = RGB_WHITE; }
			break;

		case RGB_WHITE:
			LED_White_On();
			if (rgb_timer >= T_STEP) { rgb_timer = 0; rgb_state = RGB_RED; }
			break;

		default:
			rgb_state = RGB_RED;
			break;
	}
}
/* 复位：状态机回到红灯起点，三色全部熄灭 */
void LED_RGB_Reset(void)
{
	rgb_state = RGB_RED;
	rgb_timer = 0;
	LED_All_Off();
}
