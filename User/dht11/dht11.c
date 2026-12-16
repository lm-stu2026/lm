#include "dht11.h"

/* 读取失败时的返回值 */
#define DHT11_OK            0
#define DHT11_ERR_TIMEOUT   1
#define DHT11_ERR_CHECKSUM  2
#define DHT11_ERR_PARAM     3

#define DHT11_TIMEOUT       0xFFFFFFFFU

/* ---------- 微秒计时：DWT 内核周期计数器 ------------------------------
 * DHT11 的单总线对时序要求很严（26us 与 70us 的脉宽要分开），
 * 用 DWT 的 CYCCNT 数 72MHz 的周期，比 for 循环空转准得多，
 * 也不用动 SysTick（1ms 中断照样给按键、彩灯计时）。
 * 工程里的 CMSIS 头文件是旧版，没定义 DWT 结构体，这里直接用绝对地址。
 * ------------------------------------------------------------------ */
#define DHT11_DEMCR              (*(volatile uint32_t *)0xE000EDFCUL)  /* 调试异常与监视控制 */
#define DHT11_DWT_CTRL           (*(volatile uint32_t *)0xE0001000UL)  /* DWT 控制 */
#define DHT11_DWT_CYCCNT         (*(volatile uint32_t *)0xE0001004UL)  /* DWT 周期计数 */
#define DHT11_DEMCR_TRCENA       (1UL << 24)                           /* 使能跟踪单元 */
#define DHT11_DWT_CTRL_CYCCNTENA (1UL << 0)                            /* 使能周期计数 */

static void DHT11_DWT_Init(void)
{
	DHT11_DEMCR      |= DHT11_DEMCR_TRCENA;
	DHT11_DWT_CYCCNT  = 0;
	DHT11_DWT_CTRL   |= DHT11_DWT_CTRL_CYCCNTENA;
}

static uint32_t DHT11_UsToCycles(uint32_t us)
{
	return us * (SystemCoreClock / 1000000U);
}

static void DHT11_DelayUs(uint32_t us)
{
	uint32_t start  = DHT11_DWT_CYCCNT;
	uint32_t cycles = DHT11_UsToCycles(us);

	while ((DHT11_DWT_CYCCNT - start) < cycles)
	{
	}
}

/* 等引脚电平变成 level，最多等 timeout_us；
 * 返回这段等待的微秒数，超时返回 DHT11_TIMEOUT */
static uint32_t DHT11_WaitLevel(BitAction level, uint32_t timeout_us)
{
	uint32_t start = DHT11_DWT_CYCCNT;
	uint32_t limit = DHT11_UsToCycles(timeout_us);

	while (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN) != level)
	{
		if ((DHT11_DWT_CYCCNT - start) > limit)
		{
			return DHT11_TIMEOUT;
		}
	}

	return (DHT11_DWT_CYCCNT - start) / (SystemCoreClock / 1000000U);
}

/* 主机拉低总线时用推挽输出 */
static void DHT11_PinOutput(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	GPIO_InitStructure.GPIO_Pin   = DHT11_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

/* 释放总线时切成上拉输入，靠上拉电阻把线抬回高电平 */
static void DHT11_PinInput(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	GPIO_InitStructure.GPIO_Pin  = DHT11_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

void DHT11_Init(void)
{
	RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

	DHT11_DWT_Init();

	/* 空闲时总线保持高电平 */
	DHT11_PinOutput();
	GPIO_SetBits(DHT11_PORT, DHT11_PIN);
}

uint8_t DHT11_Read(DHT11_Data_t *data)
{
	uint8_t  buf[5] = {0, 0, 0, 0, 0};
	uint8_t  i, j;
	uint32_t high_us;

	if (data == 0)
	{
		return DHT11_ERR_PARAM;
	}

	/* 1. 起始信号：拉低至少 18ms，然后释放总线，等 20~40us */
	DHT11_PinOutput();
	GPIO_ResetBits(DHT11_PORT, DHT11_PIN);
	DHT11_DelayUs(19000);

	GPIO_SetBits(DHT11_PORT, DHT11_PIN);
	DHT11_PinInput();
	DHT11_DelayUs(30);

	/* 2. 应答：DHT11 先把线拉低 80us，再拉高 80us */
	if (DHT11_WaitLevel(Bit_RESET, 100) == DHT11_TIMEOUT)   /* 等它拉低 */
	{
		return DHT11_ERR_TIMEOUT;
	}
	if (DHT11_WaitLevel(Bit_SET, 100) == DHT11_TIMEOUT)     /* 等它拉高 */
	{
		return DHT11_ERR_TIMEOUT;
	}
	if (DHT11_WaitLevel(Bit_RESET, 100) == DHT11_TIMEOUT)   /* 等它再次拉低，准备收数据位 */
	{
		return DHT11_ERR_TIMEOUT;
	}

	/* 3. 40 位数据：每位都是先低 50us，再看高电平有多长
	 *    26~28us 表示 0，70us 左右表示 1，取 50us 做分界 */
	for (i = 0; i < 5; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (DHT11_WaitLevel(Bit_SET, 100) == DHT11_TIMEOUT)
			{
				return DHT11_ERR_TIMEOUT;
			}

			high_us = DHT11_WaitLevel(Bit_RESET, 100);
			if (high_us == DHT11_TIMEOUT)
			{
				return DHT11_ERR_TIMEOUT;
			}

			buf[i] <<= 1;
			if (high_us > 50)
			{
				buf[i] |= 0x01;
			}
		}
	}

	/* 4. 校验：前 4 字节之和的低 8 位等于第 5 字节 */
	if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
	{
		return DHT11_ERR_CHECKSUM;
	}

	data->humi_int = buf[0];
	data->humi_dec = buf[1];
	data->temp_int = buf[2];
	data->temp_dec = buf[3];

	return DHT11_OK;
}
