#include "key.h"

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // K1 = PA0，开启 GPIOA 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU; // 上拉输入（按键按下接地）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    // K2 = PC13，开启 GPIOC 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = KEY2_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU; // 上拉输入
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/* 
 * 按键扫描状态机，建议每 10ms 调用一次
 * 返回：KEY_NONE / KEY1_PRESS / KEY2_PRESS (仅在按下的瞬间返回一次)
 */
uint8_t Key_Scan(void)
{
    static uint8_t key1_state = 0; // 0:松开 1:按下确认中
    static uint8_t key2_state = 0;

    uint8_t k1_level = GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN); // 1:松开，0:按下
    uint8_t k2_level = GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN);

    // ---- 处理 K1 ----
    if (key1_state == 0) 
    {
        if (k1_level == 0) // 发现 K1 被按下
        {
            key1_state = 1; // 进入确认状态
        }
    } 
    else // key1_state == 1，确认 K1 是否真按下
    {
        if (k1_level == 0) // 10ms后还是按下，确认有效
        {
            key1_state = 0; // 重置状态
            return KEY1_PRESS; // 返回按下瞬间
        } 
        else 
        {
            key1_state = 0; // 抖动，视为无效
        }
    }

    // ---- 处理 K2 ----
    if (key2_state == 0) 
    {
        if (k2_level == 0) 
        {
            key2_state = 1;
        }
    } 
    else 
    {
        if (k2_level == 0) 
        {
            key2_state = 0;
            return KEY2_PRESS;
        } 
        else 
        {
            key2_state = 0;
        }
    }

    return KEY_NONE;
}