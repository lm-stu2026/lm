#ifndef __STEP_H
#define __STEP_H

#include "stm32f10x.h"

/* ==================================================================
 * 计步：用 MPU-6050 的三轴加速度做峰值检测
 *   1) 先算合加速度 |a|（mg）
 *   2) 用慢速低通跟踪出"重力 + 运动平均"，两者相减得到动态分量 dyn
 *   3) dyn 冲过上门限记一步，落回下门限后才允许记下一步（迟滞）
 *   4) 两步之间至少隔 STEP_MIN_GAP 毫秒，防止抖动多记
 * ================================================================== */

#define STEP_SAMPLE_MS     20       /* 采样周期 50Hz，和 MPU6050 的 50Hz 输出对齐 */
#define STEP_LP_SHIFT       5       /* 重力低通：每拍跟 1/32，时间常数约 0.6s */
#define STEP_TH_ON        180       /* 动态加速度 > 0.18g 记一步 */
#define STEP_TH_OFF        60       /* 回落到 0.06g 以下，才允许下一次触发 */
#define STEP_MIN_GAP      260       /* 两步最短间隔 ms */
#define STEP_DEBUG          0       /* 1 = 每记一步在串口打印一次 */

void     Step_Init(void);
void     Step_Reset(void);
uint16_t Step_GetCount(void);

/* 喂一次加速度（单位 mg），now_ms 传毫秒时基 */
void     Step_Update(int32_t ax, int32_t ay, int32_t az, uint32_t now_ms);

/* FreeRTOS 任务：50Hz 读 MPU6050 并计步 */
void     Step_Task(void *pvParameters);

#endif
