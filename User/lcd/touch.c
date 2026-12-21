#include "touch.h"
#include "lcd.h"
#include "delay.h"

/* 引脚：DCLK=PE0  DIN=PE2  DOUT=PE3  CS#=PD13  PENIRQ=PE4 */
#define TP_CLK_H()      GPIO_SetBits(GPIOE, GPIO_Pin_0)
#define TP_CLK_L()      GPIO_ResetBits(GPIOE, GPIO_Pin_0)
#define TP_DIN_H()      GPIO_SetBits(GPIOE, GPIO_Pin_2)
#define TP_DIN_L()      GPIO_ResetBits(GPIOE, GPIO_Pin_2)
#define TP_DIN(v)       do { if (v) { TP_DIN_H(); } else { TP_DIN_L(); } } while (0)
#define TP_CS_H()       GPIO_SetBits(GPIOD, GPIO_Pin_13)
#define TP_CS_L()       GPIO_ResetBits(GPIOD, GPIO_Pin_13)
#define TP_DOUT()       GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_3)
#define TP_PENIRQ()     GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4)

uint16_t TP_RawX = 0;
uint16_t TP_RawY = 0;

void TP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE | RCC_APB2Periph_GPIOD, ENABLE);

    /* CLK / DIN / CS 输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0 | GPIO_Pin_2;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* DOUT / PENIRQ 输入（上拉） */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    TP_CS_H();
    TP_CLK_L();
    TP_DIN_L();
}

/* 读一次 ADC：cmd = 0xD0 读 X，0x90 读 Y */
static uint16_t TP_ReadAd(uint8_t cmd)
{
    uint16_t val = 0;
    uint8_t  i;

    TP_CS_L();

    for (i = 0; i < 8; i++)                     /* 命令 8 位，MSB 在前 */
    {
        TP_CLK_L();
        TP_DIN((cmd & 0x80) ? 1 : 0);
        cmd = (uint8_t)(cmd << 1);
        Delay_us(1);
        TP_CLK_H();
        Delay_us(1);
    }

    TP_CLK_L();                                 /* 空 1 个时钟，等转换 */
    Delay_us(1);
    TP_CLK_H();
    Delay_us(1);

    for (i = 0; i < 12; i++)                    /* 12 位结果，MSB 在前 */
    {
        val = (uint16_t)(val << 1);
        TP_CLK_L();
        Delay_us(1);
        if (TP_DOUT() != 0)
        {
            val |= 0x0001;
        }
        TP_CLK_H();
        Delay_us(1);
    }

    TP_CS_H();
    return val;
}

uint8_t TP_Sample(uint16_t *rx, uint16_t *ry)
{
    uint16_t x, y;

    if ((rx == 0) || (ry == 0))
    {
        return 0;
    }

#if TP_USE_PENIRQ
    if (TP_PENIRQ() != 0)                       /* PENIRQ 低电平 = 有按下 */
    {
        return 0;
    }
#endif

    (void)TP_ReadAd(0xD0);                      /* XPT2046 第一次转换不准，丢掉 */
    x = TP_ReadAd(0xD0);
    (void)TP_ReadAd(0x90);
    y = TP_ReadAd(0x90);

    if ((x < TP_RAW_MIN) || (x > TP_RAW_MAX))
    {
        return 0;
    }
    if ((y < TP_RAW_MIN) || (y > TP_RAW_MAX))
    {
        return 0;
    }

    TP_RawX = x;
    TP_RawY = y;
    *rx = x;
    *ry = y;
    return 1;
}

/* 把原始值线性映射到 0~out_max，并做限幅 */
static int32_t TP_Map(int32_t raw, int32_t raw_min, int32_t raw_max, int32_t out_max)
{
    int32_t v;

    if (raw_max <= raw_min)
    {
        return 0;
    }

    v = (raw - raw_min) * out_max / (raw_max - raw_min);

    if (v < 0)
    {
        v = 0;
    }
    if (v > out_max)
    {
        v = out_max;
    }
    return v;
}

uint8_t TP_Scan(uint16_t *x, uint16_t *y)
{
    uint16_t rx, ry;
    int32_t  sx, sy;

    if ((x == 0) || (y == 0))
    {
        return 0;
    }

    if (TP_Sample(&rx, &ry) == 0)
    {
        return 0;
    }

#if TP_XY_SWAP
    {
        uint16_t t = rx;
        rx = ry;
        ry = t;
    }
#endif

    sx = TP_Map((int32_t)rx, TP_X_MIN, TP_X_MAX, LCD_W - 1);
    sy = TP_Map((int32_t)ry, TP_Y_MIN, TP_Y_MAX, LCD_H - 1);

#if TP_X_INV
    sx = (LCD_W - 1) - sx;
#endif
#if TP_Y_INV
    sy = (LCD_H - 1) - sy;
#endif

    *x = (uint16_t)sx;
    *y = (uint16_t)sy;
    return 1;
}
