#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/* ---- 接线（DHT11 三针模块）----------------------------------------
 *   VCC  -> 3.3V 或 5V
 *   DATA -> PB13（就是下面这两行宏，接别的引脚只改这两行）
 *   GND  -> GND
 * 裸传感器（4 个脚的）要在 DATA 与 VCC 之间加 4.7k~10k 上拉电阻，
 * 杜邦线较长时上拉电阻取小一点，读数更稳。
 * ------------------------------------------------------------------ */
#define DHT11_PORT        GPIOB
#define DHT11_PIN         GPIO_Pin_13
#define DHT11_GPIO_CLK    RCC_APB2Periph_GPIOB

/* DHT11 一帧数据：湿度、温度各 1 字节整数 + 1 字节小数，
 * DHT11 的小数位一般恒为 0，保留字段方便 DHT22 兼容 */
typedef struct
{
	uint8_t humi_int;      /* 湿度整数部分，单位 %RH */
	uint8_t humi_dec;      /* 湿度小数部分 */
	uint8_t temp_int;      /* 温度整数部分，单位 ℃，最高位为 1 表示零下 */
	uint8_t temp_dec;      /* 温度小数部分 */
} DHT11_Data_t;

void    DHT11_Init(void);              /* 配好 GPIO，并把总线置为空闲高电平 */
uint8_t DHT11_Read(DHT11_Data_t *data);/* 读一帧，返回 0 成功 / 1 无应答 / 2 校验错 / 3 空指针 */

#endif
