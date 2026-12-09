#include "beep.h"

/* ---------------- SOS 节奏参数（单位 ms，可自定义） ---------------- */
#define T_DOT     100     /* 点：响 100ms */
#define T_DASH    300     /* 划：响 300ms */
#define T_GAP     100     /* 点/划之间停顿 */
#define T_LETTER  300     /* 字母之间停顿 */
#define T_WORD    1000    /* 两组 SOS 之间停顿 */

/* ---------------- 状态机状态 ---------------- */
typedef enum
{
	ST_S1_ON,  ST_S1_OFF,
	ST_S2_ON,  ST_S2_OFF,
	ST_S3_ON,  ST_S3_OFF,
	ST_L1_GAP,
	ST_O1_ON,  ST_O1_OFF,
	ST_O2_ON,  ST_O2_OFF,
	ST_O3_ON,  ST_O3_OFF,
	ST_L2_GAP,
	ST_S4_ON,  ST_S4_OFF,
	ST_S5_ON,  ST_S5_OFF,
	ST_S6_ON,  ST_S6_OFF,
	ST_WORD_GAP
} BuzzerState_t;

static BuzzerState_t state    = ST_S1_ON;
static uint32_t      timer_ms = 0;      /* 当前状态已运行时间 */

static void SetState(BuzzerState_t s)
{
	state    = s;
	timer_ms = 0;
}

void BEEP_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

	GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

	BEEP_Off();
}

void BEEP_On(void)
{
	if (BEEP_ON_LEVEL == Bit_SET)
	{
		GPIO_SetBits(BEEP_PORT, BEEP_PIN);
	}
	else
	{
		GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
	}
}

void BEEP_Off(void)
{
	if (BEEP_ON_LEVEL == Bit_SET)
	{
		GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
	}
	else
	{
		GPIO_SetBits(BEEP_PORT, BEEP_PIN);
	}
}

void BEEP_Set(uint8_t on)
{
	if (on)
	{
		BEEP_On();
	}
	else
	{
		BEEP_Off();
	}
}

/* ---------------- SOS 状态机：... --- ... ---------------- */
void Buzzer_SOS_Task(void)
{
	timer_ms += 1;                      /* 每次调用前进 1ms */

	switch (state)
	{
		/* S 段：3 短 */
		case ST_S1_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S1_OFF);  break;
		case ST_S1_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_S2_ON);   break;
		case ST_S2_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S2_OFF);  break;
		case ST_S2_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_S3_ON);   break;
		case ST_S3_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S3_OFF);  break;
		case ST_S3_OFF: BEEP_Off(); if (timer_ms >= T_LETTER) SetState(ST_O1_ON);   break;

		/* O 段：3 长 */
		case ST_O1_ON:  BEEP_On();  if (timer_ms >= T_DASH)   SetState(ST_O1_OFF);  break;
		case ST_O1_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_O2_ON);   break;
		case ST_O2_ON:  BEEP_On();  if (timer_ms >= T_DASH)   SetState(ST_O2_OFF);  break;
		case ST_O2_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_O3_ON);   break;
		case ST_O3_ON:  BEEP_On();  if (timer_ms >= T_DASH)   SetState(ST_O3_OFF);  break;
		case ST_O3_OFF: BEEP_Off(); if (timer_ms >= T_LETTER) SetState(ST_S4_ON);   break;

		/* S 段：3 短 */
		case ST_S4_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S4_OFF);  break;
		case ST_S4_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_S5_ON);   break;
		case ST_S5_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S5_OFF);  break;
		case ST_S5_OFF: BEEP_Off(); if (timer_ms >= T_GAP)    SetState(ST_S6_ON);   break;
		case ST_S6_ON:  BEEP_On();  if (timer_ms >= T_DOT)    SetState(ST_S6_OFF);  break;
		case ST_S6_OFF: BEEP_Off(); if (timer_ms >= T_LETTER) SetState(ST_WORD_GAP);break;

		/* 一轮结束 */
		case ST_WORD_GAP:
			BEEP_Off();
			if (timer_ms >= T_WORD) SetState(ST_S1_ON);
			break;

		default:
			SetState(ST_S1_ON);
			break;
	}
}
/* 复位：状态机回到第一个点，蜂鸣器先关掉 */
void Buzzer_SOS_Reset(void)
{
	state    = ST_S1_ON;
	timer_ms = 0;
	BEEP_Off();
}
