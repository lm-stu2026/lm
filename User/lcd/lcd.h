#ifndef __LCD_H
#define __LCD_H

#include "stm32f10x.h"

/* ==================================================================
 * 3.2 寸液晶（ILI9341，240x320）—— 野火 指南者板载 JP8 液晶接口
 *
 * 接线完全按原理图第 5 页「液晶接口 / JP8 WF3.2LCD」，16 位 FSMC 方式：
 *   DB0 ~DB15 : FSMC_D0 ~FSMC_D15
 *               PD14 PD15 PD0 PD1 PE7 PE8 PE9 PE10 PE11 PE12 PE13 PE14 PE15 PD8 PD9 PD10
 *   LCD_CS    : FSMC_NE1   = PD7
 *   RS        : FSMC_A16   = PD11   （把 A16 当命令/数据选择脚用）
 *   RD        : FSMC_NOE   = PD4
 *   WE        : FSMC_NWE   = PD5
 *   LCD_RST   : PE1
 *   LCD_BL    : PD12
 * ================================================================== */

#define LCD_W           240
#define LCD_H           320

/* 屏扫描方向（MADCTL）。默认 0x08，如果显示的字是镜像/倒的，只改这一行：
 *   0x08 正常        0x48 左右镜像
 *   0xC8 上下颠倒    0xE8 左右上下都反
 *   0x28 / 0x68 为横屏（320x240），此时 LCD_W/LCD_H 也要对调 */
#define LCD_MADCTL      0x08

/* 常用颜色（RGB565） */
#define LCD_BLACK       0x0000
#define LCD_WHITE       0xFFFF
#define LCD_RED         0xF800
#define LCD_GREEN       0x07E0
#define LCD_BLUE        0x001F
#define LCD_YELLOW      0xFFE0
#define LCD_GRAY        0xC618
#define LCD_DARK        0x18E3

void     LCD_Init(void);                    /* 上电初始化（含 FSMC、复位、开背光） */
uint16_t LCD_ReadID(void);                  /* 读屏 ID，ILI9341 应为 0x9341 */
void     LCD_BackLight(uint8_t on);         /* 背光开关 */

void     LCD_Clear(uint16_t color);
void     LCD_Fill(uint16_t xs, uint16_t ys, uint16_t w, uint16_t h, uint16_t color);
void     LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void     LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void     LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/* size 只能是 16 或 32；字符串可以直接写中文（源文件用 GBK 编码保存） */
void     LCD_ShowChar(uint16_t x, uint16_t y, uint16_t code, uint16_t fc, uint16_t bc, uint8_t size);
void     LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t size);
void     LCD_ShowStringCenter(uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t size);
uint16_t LCD_TextWidth(const char *str, uint8_t size);   /* 算字符串占多宽，方便居中 */

#endif
