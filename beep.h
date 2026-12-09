#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

#define BEEP_PORT   GPIOB
#define BEEP_PIN    GPIO_Pin_5      /* PB5 = BEEP */

void Beep_Init(void);
void Beep_On(void);                 /* 响 */
void Beep_Off(void);                /* 不响 */

#endif