#ifndef __USER_USART_H
#define __USER_USART_H
#include "main.h"
#include <stdio.h>
#include <stdint.h>

/* USART1 DMA 接收缓冲区大小 */
#define USART1_RX_BUF_SIZE    256U

extern uint8_t usart1_rx_buffer[USART1_RX_BUF_SIZE];
extern volatile uint16_t usart1_rx_len;
extern volatile uint8_t usart1_rx_flag;

/* 配置 USART1：PA2(TX)/PA3(RX)，115200 8N1，开启 DMA + 空闲中断接收 */
void usart1_config(void);
/* RS485 发送一帧数据，自动控制 PC2 方向引脚（高电平发送，低电平接收） */
void usart1_send_data(const uint8_t *data, uint16_t len);

#endif
