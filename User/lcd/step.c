#include "step.h"
#include "mpu6050.h"
#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"
#if STEP_DEBUG
#include "usart.h"
#endif

static int32_t  g_lp      = 1000;   /* 重力估计，静止时约 1000mg */
static uint8_t  g_armed   = 1;      /* 1 = 已回落到低位，可以触发下一步 */
static uint32_t g_last_ms = 0;
static uint16_t g_steps   = 0;

/* 整数开方（逐位逼近，够用且不用浮点） */
static uint32_t Step_Sqrt(uint32_t v)
{
    uint32_t root = 0;
    uint32_t bit  = 1UL << 30;

    while (bit > v)
    {
        bit >>= 2;
    }

    while (bit != 0)
    {
        if (v >= (root + bit))
        {
            v -= (root + bit);
            root = (root >> 1) + bit;
        }
        else
        {
            root >>= 1;
        }
        bit >>= 2;
    }

    return root;
}

void Step_Init(void)
{
    g_lp      = 1000;
    g_armed   = 1;
    g_last_ms = 0;
    g_steps   = 0;
}

void Step_Reset(void)
{
    g_steps   = 0;
    g_armed   = 1;
    g_last_ms = 0;
}

uint16_t Step_GetCount(void)
{
    return g_steps;
}

void Step_Update(int32_t ax, int32_t ay, int32_t az, uint32_t now_ms)
{
    int32_t mag, dyn;

    mag = (int32_t)Step_Sqrt((uint32_t)(ax * ax + ay * ay + az * az));

    g_lp += (mag - g_lp) >> STEP_LP_SHIFT;      /* 慢跟随，得到重力 + 走路平均值 */
    dyn = mag - g_lp;

    if (g_armed)
    {
        if ((dyn > STEP_TH_ON) && ((uint32_t)(now_ms - g_last_ms) >= STEP_MIN_GAP))
        {
            if (g_steps < 9999)
            {
                g_steps++;
            }
            g_last_ms = now_ms;
            g_armed   = 0;                      /* 等回落再允许下一步 */

#if STEP_DEBUG
            USART_SendString("STEP: ");
            USART_SendByte((uint8_t)('0' + (g_steps / 100) % 10));
            USART_SendByte((uint8_t)('0' + (g_steps / 10) % 10));
            USART_SendByte((uint8_t)('0' + g_steps % 10));
            USART_SendString("\r\n");
#endif
        }
    }
    else
    {
        if (dyn < STEP_TH_OFF)
        {
            g_armed = 1;
        }
    }
}

void Step_Task(void *pvParameters)
{
    int32_t ax, ay, az;

    (void)pvParameters;

    while (1)
    {
        if (MPU6050_ReadAccel(&ax, &ay, &az))
        {
            Step_Update(ax, ay, az, (uint32_t)xTaskGetTickCount());
        }

        vTaskDelay(STEP_SAMPLE_MS);
    }
}
