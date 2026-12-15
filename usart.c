#include "usart.h"

/* 接收缓冲：中断里写，主循环读 */
volatile uint8_t  g_usart_rx_buf[USART_RX_BUF_SIZE];
volatile uint16_t g_usart_rx_len  = 0;
volatile uint8_t  g_usart_rx_done = 0;

/**
  * @brief  USART1 初始化：115200-8-N-1，PA9=TX(复用推挽)，PA10=RX(浮空输入)
  *         使能接收中断，收到的字节存入 g_usart_rx_buf，收到回车/换行置 done
  * @param  baudrate 波特率，例如 115200
  */
void USART1_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 时钟：USART1 在 APB2，GPIOA 也在 APB2 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    /* 2. PA9 = USART1_TX，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 3. PA10 = USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 4. USART 参数：波特率、8 数据位、1 停止位、无校验、无流控、收发都使能 */
    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* 5. 使能接收中断（RXNE：收到一个字节就中断） */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 6. 使能 USART1 */
    USART_Cmd(USART1, ENABLE);
}

/**
  * @brief  发送一个字节（查询方式，等待发送寄存器空）
  */
void USART1_SendByte(uint8_t byte)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    USART_SendData(USART1, byte);
}

/**
  * @brief  发送字符串（以 '\0' 结尾）
  */
void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str);
        str++;
    }
}

/**
  * @brief  USART1 接收中断服务函数
  * @note   若 stm32f10x_it.c 里有同名空函数，必须注释掉，否则重复定义报错
  */
void USART1_IRQHandler(void)
{
    uint8_t data;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        data = (uint8_t)USART_ReceiveData(USART1);   /* 读 DR 同时也清除了中断标志 */

        if (g_usart_rx_done == 0)                   /* 上一帧还没被主循环取走就不覆盖 */
        {
            /* 收到回车或换行：认为一帧结束 */
            if (data == '\r' || data == '\n')
            {
                if (g_usart_rx_len > 0)             /* 有内容才算一帧 */
                {
                    g_usart_rx_buf[g_usart_rx_len] = '\0';   /* 补字符串结束符 */
                    g_usart_rx_done = 1;
                }
            }
            else
            {
                /* 普通字符：存入缓冲区，留 1 字节给 '\0' */
                if (g_usart_rx_len < USART_RX_BUF_SIZE - 1)
                {
                    g_usart_rx_buf[g_usart_rx_len] = data;
                    g_usart_rx_len++;
                }
                else
                {
                    g_usart_rx_len = 0;             /* 缓冲区满，丢弃重来 */
                }
            }
        }
    }
}
