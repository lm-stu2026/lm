#include "delay.h"

/* SysTick 每 1ms 进一次中断，这里累加，就是整个程序的时间基准 */
static volatile uint32_t g_ms_tick = 0;
static uint32_t fac_us = 1;

/* SysTick 中断服务函数在 stm32f10x_it.c 里调用这个函数 */
void TimingDelay_Decrement(void)
{
	g_ms_tick++;
}

void Delay_Init(void)
{
	fac_us = SystemCoreClock / 4000000;         /* 约 1us 的循环次数 */

	/* SysTick 重新装载值 = 72MHz / 1000 = 72000，也就是 1ms 一次中断 */
	SysTick_Config(SystemCoreClock / 1000);
}

uint32_t Delay_GetTick(void)
{
	return g_ms_tick;
}

/* 毫秒延时：只等计数变化，不占用 CPU 空转死等，时间由 SysTick 中断保证精准 */
void Delay_ms(uint32_t x)
{
	uint32_t start = g_ms_tick;

	while ((g_ms_tick - start) < x)
	{
	}
}

/* 微秒延时：很短的时间用循环凑，误差在几 us 量级，够用就行 */
void Delay_us(uint32_t us)
{
	uint32_t i;

	while (us--)
	{
		for (i = 0; i < fac_us; i++)
		{
			__NOP();
		}
	}
}
