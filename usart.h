#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/*
 * 串口硬件（野火指南者原理图）：
 *   CH340G <-> J16 跳帽 <-> PA9(USART1_TX) / PA10(USART1_RX)
 *   即板子的 USB-MINI 口，电脑端显示为 USB-SERIAL CH340 (COMx)
 */

#define USART1_BAUDRATE      115200      /* 波特率 */
#define USART_RX_BUF_SIZE    64          /* 接收缓冲区大小（字节） */

/* 接收缓冲与状态：中断里写，主循环读，均加 volatile */
extern volatile uint8_t  g_usart_rx_buf[USART_RX_BUF_SIZE];
extern volatile uint16_t g_usart_rx_len;    /* 已收到的字节数 */
extern volatile uint8_t  g_usart_rx_done;   /* 收到一帧（回车/换行）标志 */

void USART1_Init(uint32_t baudrate);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);

#endif
