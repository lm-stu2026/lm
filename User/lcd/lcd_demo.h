#ifndef __LCD_DEMO_H
#define __LCD_DEMO_H

#include "stm32f10x.h"

/* 液晶显示 + 触摸 + 计步演示：
 *   屏幕显示姓名、学号、步数；下方手写区手指按下会画点并显示坐标，
 *   点"清屏"按钮把手写区擦掉；MPU-6050 每 20ms 采一次加速度，走动时自动累加步数。
 *   main.c 里只加一行 LCD_Demo_Init() 即可（触摸扫描、计步都已放进 FreeRTOS 任务）。 */
void LCD_Demo_Init(void);

/* FreeRTOS 任务入口（由 LCD_Demo_Init 内部创建，一般不用直接调用） */
void LCD_Demo_Task(void *pvParameters);

#endif
