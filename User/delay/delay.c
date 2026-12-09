#include "delay.h"

static uint32_t fac_us = 0;     /* 1us 需要的 SysTick 计数，72MHz 时为 72 */

/* 初始化：只算计数，不打开 SysTick 中断，避免和其他中断打架 */
void Delay_Init(void)
{
	fac_us = SystemCoreClock / 1000000;
}

/* 微秒延时：轮询 COUNTFLAG，单次最大约 1s */
void Delay_us(uint32_t us)
{
	uint32_t temp = 0;

	SysTick->LOAD = us * fac_us;
	SysTick->VAL  = 0x00;
	SysTick->CTRL = (1 << 2) | (1 << 0);     /* HCLK 作时钟源 + 使能 */

	do
	{
		temp = SysTick->CTRL;
	} while ((temp & 0x01) && !(temp & (1 << 16)));

	SysTick->CTRL &= ~(1 << 0);              /* 关闭定时器 */
	SysTick->VAL  = 0x00;
}

/* 毫秒延时，可自定义任意毫秒数 */
void Delay_ms(uint32_t x)
{
	while (x--)
	{
		Delay_us(1000);
	}
}
