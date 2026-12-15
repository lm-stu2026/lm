#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/* ---- 野火指南者：串口1 接 CH340，PA9 = TX，PA10 = RX ---- */
#define USART_PORT        USART1
#define USART_GPIO        GPIOA
#define USART_GPIO_CLK    RCC_APB2Periph_GPIOA
#define USART_CLK         RCC_APB2Periph_USART1
#define USART_TX_PIN      GPIO_Pin_9
#define USART_RX_PIN      GPIO_Pin_10
#define USART_IRQn        USART1_IRQn

#define USART_BAUDRATE    115200        /* 波特率 115200，8 位数据，1 位停止，无校验 */
#define USART_RX_BUF_SIZE 64            /* 接收环形缓冲大小 */

void     USART_Config(void);            /* 初始化串口1，开接收中断 */
void     USART_SendByte(uint8_t ch);    /* 发一个字节 */
void     USART_SendString(char *str);   /* 发一个字符串 */
uint8_t  USART_ReceiveByte(uint8_t *ch);/* 非阻塞取一个字节，取到返回 1 */
uint16_t USART_Available(void);         /* 还有几个字节没取走 */

#endif
