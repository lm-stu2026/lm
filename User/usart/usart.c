#include "usart.h"

/* 接收用环形缓冲：中断里写，主循环里读 */
static volatile uint8_t  rx_buf[USART_RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

void USART_Config(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef  NVIC_InitStructure;

	RCC_APB2PeriphClockCmd(USART_GPIO_CLK | USART_CLK, ENABLE);

	/* PA9：复用推挽输出，做 TX */
	GPIO_InitStructure.GPIO_Pin   = USART_TX_PIN;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(USART_GPIO, &GPIO_InitStructure);

	/* PA10：浮空输入，做 RX */
	GPIO_InitStructure.GPIO_Pin  = USART_RX_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(USART_GPIO, &GPIO_InitStructure);

	/* 115200-8-N-1 */
	USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;
	USART_InitStructure.USART_Parity              = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART_PORT, &USART_InitStructure);

	/* 打开接收中断 */
	USART_ITConfig(USART_PORT, USART_IT_RXNE, ENABLE);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStructure.NVIC_IRQChannel                   = USART_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;   /* 比按键中断低 */
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART_PORT, ENABLE);
}

/* 发一个字节：等发送完成标志再发，避免丢数据 */
void USART_SendByte(uint8_t ch)
{
	USART_SendData(USART_PORT, ch);
	while (USART_GetFlagStatus(USART_PORT, USART_FLAG_TXE) == RESET)
	{
	}
}

void USART_SendString(char *str)
{
	while (*str != '\0')
	{
		USART_SendByte((uint8_t)(*str));
		str++;
	}
}

uint8_t USART_ReceiveByte(uint8_t *ch)
{
	if (rx_head == rx_tail)
	{
		return 0;                       /* 没数据 */
	}

	*ch = rx_buf[rx_tail];
	rx_tail = (rx_tail + 1) % USART_RX_BUF_SIZE;
	return 1;
}

uint16_t USART_Available(void)
{
	return (uint16_t)((rx_head + USART_RX_BUF_SIZE - rx_tail) % USART_RX_BUF_SIZE);
}

/* 串口1 中断：收到一个字节就塞进环形缓冲（读 DR 自动清 RXNE） */
void USART1_IRQHandler(void)
{
	uint8_t data;

	if (USART_GetITStatus(USART_PORT, USART_IT_RXNE) != RESET)
	{
		data = (uint8_t)USART_ReceiveData(USART_PORT);

		if (((rx_head + 1) % USART_RX_BUF_SIZE) != rx_tail)   /* 缓冲没满才写 */
		{
			rx_buf[rx_head] = data;
			rx_head = (rx_head + 1) % USART_RX_BUF_SIZE;
		}
	}
}
