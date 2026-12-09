#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

/* ---------- SOS 节奏参数（可自定义） ---------- */
#define T_DOT     100    /* 点：响 100ms */
#define T_DASH    300    /* 划：响 300ms */
#define T_GAP     100    /* 点/划之间的停顿 */
#define T_LETTER  300    /* 字母之间停顿 */
#define T_WORD    1000   /* 两个 SOS 之间停顿 */

/* ---------- 状态机状态 ---------- */
typedef enum {
    ST_S1_ON,  ST_S1_OFF,     /* S 第1点 */
    ST_S2_ON,  ST_S2_OFF,     /* S 第2点 */
    ST_S3_ON,  ST_S3_OFF,     /* S 第3点 */
    ST_L1_GAP,                /* S 与 O 之间 */
    ST_O1_ON,  ST_O1_OFF,     /* O 第1划 */
    ST_O2_ON,  ST_O2_OFF,     /* O 第2划 */
    ST_O3_ON,  ST_O3_OFF,     /* O 第3划 */
    ST_L2_GAP,                /* O 与 S 之间 */
    ST_S4_ON,  ST_S4_OFF,     /* S 第1点 */
    ST_S5_ON,  ST_S5_OFF,     /* S 第2点 */
    ST_S6_ON,  ST_S6_OFF,     /* S 第3点 */
    ST_WORD_GAP               /* 一整个 SOS 结束 */
} BuzzerState_t;

static BuzzerState_t state = ST_S1_ON;
static uint32_t timer_ms = 0;   /* 当前状态已运行时间 */

/* 设置状态 + 重置计时 */
static void SetState(BuzzerState_t s)
{
    state = s;
    timer_ms = 0;
}

/* 状态机主函数，在主循环中不断调用 */
void Buzzer_SOS_Task(void)
{
    /* 计时累加：每次调用约 1ms（由主循环 Delay_a(1) 保证） */
    timer_ms += 1;

    switch (state)
    {
        /* ---------------- S 段：3 短 ---------------- */
        case ST_S1_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S1_OFF); break;
        case ST_S1_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_S2_ON);  break;
        case ST_S2_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S2_OFF); break;
        case ST_S2_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_S3_ON);  break;
        case ST_S3_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S3_OFF); break;
        case ST_S3_OFF: Beep_Off(); if (timer_ms >= T_LETTER) SetState(ST_O1_ON); break;

        /* ---------------- O 段：3 长 ---------------- */
        case ST_O1_ON:  Beep_On();  if (timer_ms >= T_DASH)  SetState(ST_O1_OFF); break;
        case ST_O1_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_O2_ON);  break;
        case ST_O2_ON:  Beep_On();  if (timer_ms >= T_DASH)  SetState(ST_O2_OFF); break;
        case ST_O2_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_O3_ON);  break;
        case ST_O3_ON:  Beep_On();  if (timer_ms >= T_DASH)  SetState(ST_O3_OFF); break;
        case ST_O3_OFF: Beep_Off(); if (timer_ms >= T_LETTER) SetState(ST_S4_ON); break;

        /* ---------------- S 段：3 短 ---------------- */
        case ST_S4_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S4_OFF); break;
        case ST_S4_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_S5_ON);  break;
        case ST_S5_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S5_OFF); break;
        case ST_S5_OFF: Beep_Off(); if (timer_ms >= T_GAP)   SetState(ST_S6_ON);  break;
        case ST_S6_ON:  Beep_On();  if (timer_ms >= T_DOT)   SetState(ST_S6_OFF); break;
        case ST_S6_OFF: Beep_Off(); if (timer_ms >= T_WORD)  SetState(ST_WORD_GAP); break;

        /* ---------------- 一整轮结束 ---------------- */
        case ST_WORD_GAP:
            Beep_Off();
            if (timer_ms >= T_WORD) SetState(ST_S1_ON);   /* 循环下一轮 SOS */
            break;

        default:
            SetState(ST_S1_ON);
            break;
    }
}

/* ---------------- 主函数 ---------------- */
int main(void)
{
    Delay_Init();      /* 滴答计时 */
    Beep_Init();       /* 蜂鸣器 */

    while (1)
    {
        Delay_a(1);           /* 节拍：1ms */
        Buzzer_SOS_Task();    /* 状态机推进 */
    }
}