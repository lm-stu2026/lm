#include "lcd_demo.h"
#include "lcd.h"
#include "touch.h"
#include "delay.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"

/* ---------------- 显示内容 ---------------- */
#define DEMO_NAME       "刘默，"
#define DEMO_ID         "249051191071"
#define DEMO_HINT       "触摸屏幕试试"
#define DEMO_BTN        "清屏"

/* ---------------- 版面坐标 ---------------- */
#define BAR_H           44          /* 顶部色条 */
#define NAME_Y           6
#define ID_Y            56
#define LINE_Y         100
#define HINT_Y         112
#define COORD_Y        136
#define COORD_W         88          /* "X:240 Y:320" 的宽度 */

#define CV_X             1          /* 手写区 */
#define CV_Y           161
#define CV_W           238
#define CV_H           120

#define BTN_X           70          /* 清屏按钮 */
#define BTN_Y          288
#define BTN_W          100
#define BTN_H           28

/* ---------------- 配色 ---------------- */
#define COL_BG          LCD_BLACK
#define COL_BAR         0x001F
#define COL_NAME        LCD_WHITE
#define COL_ID          LCD_YELLOW
#define COL_HINT        LCD_GRAY
#define COL_COORD       LCD_GREEN
#define COL_PEN         LCD_RED
#define COL_FRAME       0x0320

/* 把 0~999 的数字写成 3 位，不足补 0 */
static void UIntToStr3(uint16_t v, char *s)
{
    s[0] = (char)('0' + (v / 100) % 10);
    s[1] = (char)('0' + (v / 10) % 10);
    s[2] = (char)('0' + (v % 10));
}

/* 刷新坐标显示："X:123 Y:045" */
static void Demo_DrawCoord(uint16_t x, uint16_t y)
{
    char s[12];

    s[0] = 'X';
    s[1] = ':';
    UIntToStr3(x, &s[2]);
    s[5] = ' ';
    s[6] = 'Y';
    s[7] = ':';
    UIntToStr3(y, &s[8]);
    s[11] = '\0';

    LCD_ShowString((uint16_t)((LCD_W - COORD_W) / 2), COORD_Y, s, COL_COORD, COL_BG, 16);
}

/* 画整个界面 */
static void Demo_DrawLayout(void)
{
    uint16_t w;

    LCD_Clear(COL_BG);

    /* 顶部色条 + 姓名 */
    LCD_Fill(0, 0, LCD_W, BAR_H, COL_BAR);
    w = LCD_TextWidth(DEMO_NAME, 32);
    LCD_ShowString((uint16_t)((LCD_W - w) / 2), NAME_Y, DEMO_NAME, COL_NAME, COL_BAR, 32);

    /* 学号 */
    w = LCD_TextWidth(DEMO_ID, 32);
    LCD_ShowString((uint16_t)((LCD_W - w) / 2), ID_Y, DEMO_ID, COL_ID, COL_BG, 32);

    /* 分隔线 */
    LCD_Fill(20, LINE_Y, (uint16_t)(LCD_W - 40), 2, COL_HINT);

    /* 提示语 */
    w = LCD_TextWidth(DEMO_HINT, 16);
    LCD_ShowString((uint16_t)((LCD_W - w) / 2), HINT_Y, DEMO_HINT, COL_HINT, COL_BG, 16);

    /* 手写区边框 */
    LCD_DrawRect(CV_X, CV_Y, CV_W, CV_H, COL_FRAME);

    /* 清屏按钮 */
    LCD_Fill(BTN_X, BTN_Y, BTN_W, BTN_H, COL_BAR);
    w = LCD_TextWidth(DEMO_BTN, 16);
    LCD_ShowString((uint16_t)(BTN_X + (BTN_W - w) / 2), (uint16_t)(BTN_Y + 6), DEMO_BTN,
                   COL_NAME, COL_BAR, 16);

    Demo_DrawCoord(0, 0);
}

/* 清掉手写区 */
static void Demo_ClearCanvas(void)
{
    LCD_Fill((uint16_t)(CV_X + 1), (uint16_t)(CV_Y + 1),
             (uint16_t)(CV_W - 2), (uint16_t)(CV_H - 2), COL_BG);
}

/* 串口发数字（不引 printf，省空间） */
static void Demo_SendUInt(uint16_t v)
{
    char    buf[6];
    uint8_t n = 0;

    if (v == 0)
    {
        USART_SendByte('0');
        return;
    }

    while (v > 0)
    {
        buf[n++] = (char)('0' + (v % 10));
        v = (uint16_t)(v / 10);
    }

    while (n > 0)
    {
        USART_SendByte((uint8_t)buf[--n]);
    }
}

static void Demo_SendHex16(uint16_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    uint8_t i;

    USART_SendString("0x");
    for (i = 0; i < 4; i++)
    {
        USART_SendByte((uint8_t)hex[(v >> (12 - 4 * i)) & 0x0F]);
    }
}

/* 按下时调用：画点 + 刷新坐标 + 串口打印原始值（校准用） */
static void Demo_OnTouch(uint16_t x, uint16_t y)
{
    if ((x >= BTN_X) && (x < BTN_X + BTN_W) && (y >= BTN_Y) && (y < BTN_Y + BTN_H))
    {
        Demo_ClearCanvas();
        return;
    }

    if ((x >= CV_X + 3) && (x < CV_X + CV_W - 3) && (y >= CV_Y + 3) && (y < CV_Y + CV_H - 3))
    {
        LCD_Fill((uint16_t)(x - 2), (uint16_t)(y - 2), 5, 5, COL_PEN);
    }

    Demo_DrawCoord(x, y);

    USART_SendString("TP: X=");
    Demo_SendUInt(x);
    USART_SendString(" Y=");
    Demo_SendUInt(y);
    USART_SendString("  raw=");
    Demo_SendUInt(TP_RawX);
    USART_SendByte(',');
    Demo_SendUInt(TP_RawY);
    USART_SendString("\r\n");
}

/* ---------------- FreeRTOS 任务：轮询触摸 ---------------- */
void LCD_Demo_Task(void *pvParameters)
{
    uint16_t x, y;
    uint16_t old_x = 0xFFFF;
    uint16_t old_y = 0xFFFF;

    (void)pvParameters;

    while (1)
    {
        if (TP_Scan(&x, &y))
        {
            if ((x != old_x) || (y != old_y))   /* 位置变了才重画，免得太频繁 */
            {
                Demo_OnTouch(x, y);
            }

            old_x = x;
            old_y = y;
        }
        else
        {
            old_x = 0xFFFF;                     /* 松手，下次按下重新算 */
            old_y = 0xFFFF;
        }

        vTaskDelay(10);
    }
}

/* ---------------- 初始化 ---------------- */
void LCD_Demo_Init(void)
{
    LCD_Init();                                 /* 屏先初始化，屏幕点亮 */
    TP_Init();                                  /* 触摸引脚 */

    Demo_DrawLayout();                          /* 画出姓名、学号等界面 */

    /* 串口报一下屏 ID，方便确认控制器型号（ILI9341 应为 0x9341） */
    USART_SendString("\r\n----- LCD 3.2\" ILI9341 + XPT2046 touch -----\r\n");
    USART_SendString("LCD ID: ");
    Demo_SendHex16(LCD_ReadID());
    USART_SendString("  (ILI9341 = 0x9341)\r\n");

    /* 触摸扫描放进 FreeRTOS 任务，10ms 一次 */
    xTaskCreate(LCD_Demo_Task, "LCDTP", 192, NULL, 1, NULL);
}
