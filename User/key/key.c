#include "key.h"

#define KEY_DEBOUNCE_CNT    20      /* 连续 20 次采样（约 20ms）一致才认，消抖 */

static uint8_t key1_cnt  = 0;       /* 消抖计数 */
static uint8_t key1_hold = 0;       /* 1 = 这次按下已经报过了，等松手 */
static uint8_t key2_cnt  = 0;
static uint8_t key2_hold = 0;

void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

	GPIO_InitStructure.GPIO_Pin  = KEY1_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;     /* 上拉输入 */
	GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin  = KEY2_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/* 通用按键扫描：1ms 调用一次，松手后才允许下一次触发 */
static uint8_t Key_Scan(GPIO_TypeDef *port, uint16_t pin, uint8_t *cnt, uint8_t *hold)
{
	if (GPIO_ReadInputDataBit(port, pin) == KEY_PRESSED_LEVEL)
	{
		if (*cnt < KEY_DEBOUNCE_CNT)
		{
			(*cnt)++;
		}

		if (*cnt >= KEY_DEBOUNCE_CNT)
		{
			if (*hold == 0)
			{
				*hold = 1;          /* 只报一次，长按不重复触发 */
				return 1;
			}
		}
	}
	else
	{
		if (*cnt > 0)
		{
			(*cnt)--;
		}

		if (*cnt == 0)
		{
			*hold = 0;              /* 已松手，允许下次触发 */
		}
	}

	return 0;
}

uint8_t KEY1_Pressed(void)
{
	return Key_Scan(KEY1_PORT, KEY1_PIN, &key1_cnt, &key1_hold);
}

uint8_t KEY2_Pressed(void)
{
	return Key_Scan(KEY2_PORT, KEY2_PIN, &key2_cnt, &key2_hold);
}
