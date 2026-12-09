#include "delay.h"

/* 1us 需要的 SysTick 计数值，72MHz 主频时为 72 */
static uint32_t fac_us = 0;

/**
  * @brief  延时模块初始化
  * @note   在 main 开头调用一次即可，必须在 Delay_us / Delay_ms 之前调用
  */
void Delay_Init(void)
{
	fac_us = SystemCoreClock / 1000000;
}

/**
  * @brief  微秒级延时（轮询 COUNTFLAG，不占用中断，不影响其他中断）
  * @param  x：延时长度，单位 us，最大约 1000000us（1s）
  */
void Delay_us(uint32_t x)
{
	uint32_t temp = 0;

	SysTick->LOAD = x * fac_us;                 /* 装载计数值 */
	SysTick->VAL  = 0x00;                       /* 清空当前计数 */
	SysTick->CTRL = (1 << 2) | (1 << 0);        /* 时钟源 HCLK，使能计数 */

	do
	{
		temp = SysTick->CTRL;
	} while ((temp & 0x01) && !(temp & (1 << 16)));   /* 等待计数到 0，COUNTFLAG 置 1 */

	SysTick->CTRL &= ~(1 << 0);                 /* 关闭定时器 */
	SysTick->VAL  = 0x00;
}

/**
  * @brief  毫秒级延时
  * @param  x：延时长度，单位 ms，可自定义，例如 Delay_ms(100)
  */
void Delay_ms(uint32_t x)
{
	while (x--)
	{
		Delay_us(1000);
	}
}