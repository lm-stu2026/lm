#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "led.h"

/**
  * @brief  SOS 蜂鸣器 + RGB 灯（红->绿->蓝->白）同时运行
  * @note   两个状态机都是非阻塞的，主循环每 1ms 推进一次
  */
int main(void)
{
	Delay_Init();        /* 延时模块 */
	BEEP_Init();         /* 蜂鸣器 PA8 */
	LED_Init();          /* RGB 灯 PB0/PB1/PB5 */

	while (1)
	{
		Delay_ms(1);        /* 1ms 节拍 */
		Buzzer_SOS_Task();  /* SOS 蜂鸣器状态机 */
		LED_RGB_Task();     /* RGB 灯状态机 */
	}
}