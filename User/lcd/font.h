#ifndef __FONT_H
#define __FONT_H

#include "stm32f10x.h"

/* 汉字个数，必须和 font.c 里的数组长度一致 */
#define FONT_CJK_NUM    27

/* 8x16  半角 ASCII，0x20~0x7E，每字 16 字节 */
extern const unsigned char Font8x16[95][16];
/* 16x32 半角 ASCII，0x20~0x7E，每字 64 字节 */
extern const unsigned char Font16x32[95][64];

/* 16x16 汉字：GBK 内码表 + 点阵（每字 32 字节） */
extern const unsigned short Font16CjkCode[FONT_CJK_NUM];
extern const unsigned char  Font16CjkData[FONT_CJK_NUM][32];

/* 32x32 汉字：GBK 内码表 + 点阵（每字 128 字节） */
extern const unsigned short Font32CjkCode[FONT_CJK_NUM];
extern const unsigned char  Font32CjkData[FONT_CJK_NUM][128];

/* 一次取到的字形信息 */
typedef struct
{
    const unsigned char *data;      /* 点阵数据，逐行存放，高位在左 */
    uint8_t  w;                     /* 字宽（像素） */
    uint8_t  h;                     /* 字高（像素） */
    uint8_t  bytes;                 /* 每行字节数 */
} FontInfo_t;

/* code：ASCII（0x20~0x7E）或 GBK 双字节内码；size：16 或 32
 * 返回 1 表示字库里有这个字 */
uint8_t Font_Get(uint16_t code, uint8_t size, FontInfo_t *info);

#endif
