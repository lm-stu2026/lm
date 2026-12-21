#ifndef __TOUCH_H
#define __TOUCH_H

#include "stm32f10x.h"

/* ==================================================================
 * 触摸屏（XPT2046 电阻屏控制器，四线 SPI）—— 野火 指南者 JP8 液晶接口
 *
 *   DCLK   = PE0     （时钟，输出）
 *   DIN    = PE2     （主->从，输出）
 *   DOUT   = PE3     （从->主，输入）
 *   CS#    = PD13    （片选，低有效，输出）
 *   PENIRQ = PE4     （有按下时变低，输入）
 * ================================================================== */

/* ---- 校准参数（原始值范围 0~4095）----
 * 屏和屏之间有点差异，如果发现点的位置整体偏移/反向，只改下面几个数：
 * 按一下屏，串口会打印 "raw=xxxx,yyyy"，照着实测值改 TP_X_MIN/MAX、TP_Y_MIN/MAX */
#define TP_RAW_MIN      100         /* 原始值小于它认为没按到 */
#define TP_RAW_MAX     4000         /* 原始值大于它认为没按到 */
#define TP_X_MIN        300
#define TP_X_MAX       3850
#define TP_Y_MIN        300
#define TP_Y_MAX       3850

#define TP_XY_SWAP        0         /* 1 = X/Y 互换 */
#define TP_X_INV          0         /* 1 = X 轴反向 */
#define TP_Y_INV          0         /* 1 = Y 轴反向 */
#define TP_USE_PENIRQ     1         /* 1 = 用 PENIRQ 判按下；0 = 只靠数值判断 */

void     TP_Init(void);
uint8_t  TP_Sample(uint16_t *rx, uint16_t *ry);     /* 读原始坐标，1 = 有按下 */
uint8_t  TP_Scan(uint16_t *x, uint16_t *y);         /* 读并换算成屏幕坐标，1 = 有按下 */

extern uint16_t TP_RawX;                            /* 最近一次的原始值，校准用 */
extern uint16_t TP_RawY;

#endif
