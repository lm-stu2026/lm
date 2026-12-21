#include "lcd.h"
#include "font.h"
#include "delay.h"

/* ------------------------------------------------------------------
 * FSMC 地址：Bank1 / NE1 -> 0x60000000
 * 16 位总线时，FSMC_A16 由 CPU 地址的 bit17 决定，所以：
 *   命令地址 = 0x60000000（A16 = 0）
 *   数据地址 = 0x60020000（A16 = 1）
 * ------------------------------------------------------------------ */
#define LCD_BASE        0x60000000UL
#define LCD_RS_OFFSET   0x00020000UL

#define LCD_CMD         (*(volatile uint16_t *)(LCD_BASE))
#define LCD_DAT         (*(volatile uint16_t *)(LCD_BASE + LCD_RS_OFFSET))

#define LCD_RST_L()     GPIO_ResetBits(GPIOE, GPIO_Pin_1)
#define LCD_RST_H()     GPIO_SetBits(GPIOE, GPIO_Pin_1)

/* ------------------------------------------------------------------
 * 底层读写
 * ------------------------------------------------------------------ */
static void LCD_WrCmd(uint16_t cmd)
{
    LCD_CMD = cmd;
}

static void LCD_WrData(uint16_t dat)
{
    LCD_DAT = dat;
}

static uint16_t LCD_RdData(void)
{
    return LCD_DAT;
}

/* ------------------------------------------------------------------
 * GPIO 与 FSMC 初始化
 * ------------------------------------------------------------------ */
static void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    /* 数据线 + NE1/NOE/NWE/A16：全部复用推挽 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0  | GPIO_Pin_1  | GPIO_Pin_4  | GPIO_Pin_5  |
                                    GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 |
                                    GPIO_Pin_11 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 |
                                    GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 |
                                    GPIO_Pin_15;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    /* 复位脚 PE1、背光 PD12：普通推挽输出 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_1;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_12;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    LCD_RST_H();
    GPIO_ResetBits(GPIOD, GPIO_Pin_12);         /* 背光先关，初始化完再点亮 */
}

static void LCD_FSMC_Init(void)
{
    /* BCR1：MBKEN=1、MTYP=00（SRAM 类型）、MWID=01（16 位）、WREN=1，其余为 0 */
    FSMC_Bank1->BTCR[0] = (1UL << 0) | (1UL << 4) | (1UL << 12);

    /* BTR1：ADDSET=2、DATAST=12。72MHz 下每个像素约 180ns，
     * ILI9341 的读写时序都能满足，整屏刷新约 15ms */
    FSMC_Bank1->BTCR[1] = (2UL << 0) | (12UL << 8);
}

/* ------------------------------------------------------------------
 * 开窗口 / 画点 / 填充
 * ------------------------------------------------------------------ */
static void LCD_SetWindow(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye)
{
    LCD_WrCmd(0x2A);                            /* 列地址 */
    LCD_WrData((uint16_t)(xs >> 8));
    LCD_WrData((uint16_t)(xs & 0xFF));
    LCD_WrData((uint16_t)(xe >> 8));
    LCD_WrData((uint16_t)(xe & 0xFF));

    LCD_WrCmd(0x2B);                            /* 行地址 */
    LCD_WrData((uint16_t)(ys >> 8));
    LCD_WrData((uint16_t)(ys & 0xFF));
    LCD_WrData((uint16_t)(ye >> 8));
    LCD_WrData((uint16_t)(ye & 0xFF));

    LCD_WrCmd(0x2C);                            /* 开始写显存 */
}

void LCD_Fill(uint16_t xs, uint16_t ys, uint16_t w, uint16_t h, uint16_t color)
{
    uint16_t xe, ye;
    uint32_t n;

    if ((w == 0) || (h == 0))
    {
        return;
    }
    if ((xs >= LCD_W) || (ys >= LCD_H))
    {
        return;
    }

    xe = (uint16_t)(xs + w - 1);
    ye = (uint16_t)(ys + h - 1);
    if (xe > LCD_W - 1)
    {
        xe = LCD_W - 1;
    }
    if (ye > LCD_H - 1)
    {
        ye = LCD_H - 1;
    }

    LCD_SetWindow(xs, ys, xe, ye);

    n = (uint32_t)(xe - xs + 1) * (uint32_t)(ye - ys + 1);
    while (n--)
    {
        LCD_WrData(color);
    }
}

void LCD_Clear(uint16_t color)
{
    LCD_Fill(0, 0, LCD_W, LCD_H, color);
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x >= LCD_W) || (y >= LCD_H))
    {
        return;
    }

    LCD_SetWindow(x, y, x, y);
    LCD_WrData(color);
}

void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int32_t dx, dy, sx, sy, err, e2;

    dx = (x2 > x1) ? (int32_t)(x2 - x1) : (int32_t)(x1 - x2);
    dy = (y2 > y1) ? (int32_t)(y2 - y1) : (int32_t)(y1 - y2);
    dy = -dy;
    sx = (x1 < x2) ? 1 : -1;
    sy = (y1 < y2) ? 1 : -1;
    err = dx + dy;

    while (1)
    {
        LCD_DrawPoint(x1, y1, color);

        if ((x1 == x2) && (y1 == y2))
        {
            break;
        }

        e2 = err << 1;
        if (e2 >= dy)
        {
            err += dy;
            x1 = (uint16_t)((int32_t)x1 + sx);
        }
        if (e2 <= dx)
        {
            err += dx;
            y1 = (uint16_t)((int32_t)y1 + sy);
        }
    }
}

void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((w < 2) || (h < 2))
    {
        return;
    }

    LCD_Fill(x, y, w, 1, color);
    LCD_Fill(x, (uint16_t)(y + h - 1), w, 1, color);
    LCD_Fill(x, y, 1, h, color);
    LCD_Fill((uint16_t)(x + w - 1), y, 1, h, color);
}

/* ------------------------------------------------------------------
 * 字符 / 字符串
 * ------------------------------------------------------------------ */
void LCD_ShowChar(uint16_t x, uint16_t y, uint16_t code, uint16_t fc, uint16_t bc, uint8_t size)
{
    FontInfo_t f;
    uint16_t   i, b, j;
    uint8_t    d;

    if (Font_Get(code, size, &f) == 0)
    {
        LCD_DrawRect(x, y, size, size, fc);     /* 字库里没有，画个框占位 */
        return;
    }

    if (((uint32_t)x + f.w > LCD_W) || ((uint32_t)y + f.h > LCD_H))
    {
        return;                                 /* 越界就不画，免得窗口算错 */
    }

    LCD_SetWindow(x, y, (uint16_t)(x + f.w - 1), (uint16_t)(y + f.h - 1));

    for (i = 0; i < f.h; i++)
    {
        for (b = 0; b < f.bytes; b++)
        {
            d = f.data[i * f.bytes + b];
            for (j = 0; j < 8; j++)
            {
                LCD_WrData((d & (uint8_t)(0x80 >> j)) ? fc : bc);
            }
        }
    }
}

void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t size)
{
    uint16_t code;
    uint8_t  half = (uint8_t)((size == 32) ? 16 : 8);

    while (*str != '\0')
    {
        if ((uint8_t)(*str) >= 0x81)            /* GBK 汉字：两字节一起取 */
        {
            if (*(str + 1) == '\0')
            {
                break;
            }
            code = (uint16_t)(((uint16_t)(uint8_t)(*str) << 8) | (uint8_t)(*(str + 1)));
            LCD_ShowChar(x, y, code, fc, bc, size);
            x = (uint16_t)(x + size);
            str += 2;
        }
        else
        {
            code = (uint16_t)(uint8_t)(*str);
            LCD_ShowChar(x, y, code, fc, bc, size);
            x = (uint16_t)(x + half);
            str++;
        }
    }
}

uint16_t LCD_TextWidth(const char *str, uint8_t size)
{
    uint16_t w = 0;
    uint8_t  half = (uint8_t)((size == 32) ? 16 : 8);

    while (*str != '\0')
    {
        if ((uint8_t)(*str) >= 0x81)
        {
            if (*(str + 1) == '\0')
            {
                break;
            }
            w = (uint16_t)(w + size);
            str += 2;
        }
        else
        {
            w = (uint16_t)(w + half);
            str++;
        }
    }
    return w;
}

void LCD_ShowStringCenter(uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t size)
{
    uint16_t w = LCD_TextWidth(str, size);
    uint16_t x = (uint16_t)((LCD_W - w) / 2);

    LCD_ShowString(x, y, str, fc, bc, size);
}

/* ------------------------------------------------------------------
 * 屏初始化
 * ------------------------------------------------------------------ */
static void LCD_Panel_Init(void)
{
    LCD_RST_L();                                /* 硬件复位 */
    Delay_ms(20);
    LCD_RST_H();
    Delay_ms(120);

    LCD_WrCmd(0xCF);                            /* Power control B */
    LCD_WrData(0x00); LCD_WrData(0xC1); LCD_WrData(0x30);

    LCD_WrCmd(0xED);                            /* Power on sequence control */
    LCD_WrData(0x64); LCD_WrData(0x03); LCD_WrData(0x12); LCD_WrData(0x81);

    LCD_WrCmd(0xE8);                            /* Driver timing control A */
    LCD_WrData(0x85); LCD_WrData(0x00); LCD_WrData(0x78);

    LCD_WrCmd(0xCB);                            /* Power control A */
    LCD_WrData(0x39); LCD_WrData(0x2C); LCD_WrData(0x00); LCD_WrData(0x34); LCD_WrData(0x02);

    LCD_WrCmd(0xF7);                            /* Pump ratio control */
    LCD_WrData(0x20);

    LCD_WrCmd(0xEA);                            /* Driver timing control B */
    LCD_WrData(0x00); LCD_WrData(0x00);

    LCD_WrCmd(0xC0);                            /* Power control 1 */
    LCD_WrData(0x23);

    LCD_WrCmd(0xC1);                            /* Power control 2 */
    LCD_WrData(0x10);

    LCD_WrCmd(0xC5);                            /* VCOM control 1 */
    LCD_WrData(0x3E); LCD_WrData(0x28);

    LCD_WrCmd(0xC7);                            /* VCOM control 2 */
    LCD_WrData(0x86);

    LCD_WrCmd(0x36);                            /* 扫描方向 */
    LCD_WrData(LCD_MADCTL);

    LCD_WrCmd(0x3A);                            /* 像素格式：16 位 */
    LCD_WrData(0x55);

    LCD_WrCmd(0xB1);                            /* 帧率 */
    LCD_WrData(0x00); LCD_WrData(0x18);

    LCD_WrCmd(0xB6);                            /* 显示功能控制 */
    LCD_WrData(0x08); LCD_WrData(0x82); LCD_WrData(0x27);

    LCD_WrCmd(0xF2);                            /* 3Gamma 关 */
    LCD_WrData(0x00);

    LCD_WrCmd(0x26);                            /* Gamma 曲线 1 */
    LCD_WrData(0x01);

    LCD_WrCmd(0xE0);                            /* 正极性 Gamma 校正 */
    LCD_WrData(0x0F); LCD_WrData(0x31); LCD_WrData(0x2B); LCD_WrData(0x0C);
    LCD_WrData(0x0E); LCD_WrData(0x08); LCD_WrData(0x4E); LCD_WrData(0xF1);
    LCD_WrData(0x37); LCD_WrData(0x07); LCD_WrData(0x10); LCD_WrData(0x03);
    LCD_WrData(0x0E); LCD_WrData(0x09); LCD_WrData(0x00);

    LCD_WrCmd(0xE1);                            /* 负极性 Gamma 校正 */
    LCD_WrData(0x00); LCD_WrData(0x0E); LCD_WrData(0x14); LCD_WrData(0x03);
    LCD_WrData(0x11); LCD_WrData(0x07); LCD_WrData(0x31); LCD_WrData(0xC1);
    LCD_WrData(0x48); LCD_WrData(0x08); LCD_WrData(0x0F); LCD_WrData(0x0C);
    LCD_WrData(0x31); LCD_WrData(0x36); LCD_WrData(0x0F);

    LCD_WrCmd(0x11);                            /* 退出睡眠 */
    Delay_ms(120);

    LCD_WrCmd(0x29);                            /* 开显示 */
    Delay_ms(50);
}

void LCD_Init(void)
{
    LCD_GPIO_Init();
    LCD_FSMC_Init();
    LCD_Panel_Init();
    LCD_Clear(LCD_WHITE);
    LCD_BackLight(1);
}

uint16_t LCD_ReadID(void)
{
    uint16_t id;

    LCD_WrCmd(0xD3);                            /* Read ID4 */
    (void)LCD_RdData();                         /* 第一次读是空的 */
    (void)LCD_RdData();                         /* 0x00 */
    id  = (uint16_t)((uint16_t)LCD_RdData() << 8);   /* 0x93 */
    id |= (uint16_t)(LCD_RdData() & 0x00FF);         /* 0x41 */

    return id;
}

void LCD_BackLight(uint8_t on)
{
    if (on)
    {
        GPIO_SetBits(GPIOD, GPIO_Pin_12);
    }
    else
    {
        GPIO_ResetBits(GPIOD, GPIO_Pin_12);
    }
}
