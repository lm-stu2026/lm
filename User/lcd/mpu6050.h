#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f10x.h"

/* ==================================================================
 * MPU-6050 六轴模块（I2C 接口）
 *
 * 接在 野火 指南者 的 JP5「I2C1/2-USART2/3」排针上：
 *   SCL  -> JP5 第 1 脚 = PB6
 *   SDA  -> JP5 第 2 脚 = PB7
 *   3V3  -> JP3(SPI2) 或 JP4(SPI1) 排针的第 12 脚
 *   GND  -> 同一个排针的第 10 脚
 *   AD0  -> 接地（不给就用模块默认地址 0x68）
 *   INT  -> 不接
 *
 * 注意：PB6/PB7 上还挂着板载的 AT24C02（地址 0x50），
 *       MPU6050 是 0x68，两者不冲突；板上已有 4.7k 上拉，不用外加。
 * ================================================================== */

#define MPU_ADDR_W      0xD0        /* 7 位地址 0x68 左移一位（写） */
#define MPU_ADDR_R      0xD1        /* 读 */

uint8_t MPU6050_Init(void);                                     /* 1 = 找到并配置成功 */
uint8_t MPU6050_WhoAmI(uint8_t *id);                            /* 读 WHO_AM_I，正常为 0x68 */
uint8_t MPU6050_ReadAccel(int32_t *ax, int32_t *ay, int32_t *az);   /* 三轴加速度，单位 mg */
uint8_t MPU6050_ReadTemp(int16_t *temp_x10);                    /* 芯片温度，单位 0.1℃ */

#endif
