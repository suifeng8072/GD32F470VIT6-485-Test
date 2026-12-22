#include "user_usart.h"

/* USART1 DMA 接收缓冲区 */
uint8_t usart1_rx_buffer[USART1_RX_BUF_SIZE];
/* 空闲中断检测到的一帧数据长度 */
volatile uint16_t usart1_rx_len = 0U;
/* 接收完成标志，由用户主循环处理并清零 */
volatile uint8_t usart1_rx_flag = 0U;

/* 配置 DMA0 通道5 用于 USART1_RX 接收 */
static void usart1_dma_rx_config(void)
{
    dma_single_data_parameter_struct dma_init_struct;

    /* 使能 DMA0 时钟 */
    rcu_periph_clock_enable(RCU_DMA0);

    dma_single_data_para_struct_init(&dma_init_struct);
    dma_deinit(DMA0, DMA_CH5);
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.memory0_addr = (uint32_t)usart1_rx_buffer;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.periph_addr = (uint32_t)&USART_DATA(USART1);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.number = USART1_RX_BUF_SIZE;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_single_data_mode_init(DMA0, DMA_CH5, &dma_init_struct);

    dma_circulation_disable(DMA0, DMA_CH5);
    dma_channel_subperipheral_select(DMA0, DMA_CH5, DMA_SUBPERI4);
    dma_channel_enable(DMA0, DMA_CH5);
}

/* 配置 USART1：PA2(TX)/PA3(RX)，波特率 115200，8N1，开启 DMA 空闲接收中断 */
void usart1_config(void)
{
    /* 使能 GPIOA 和 USART1 时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART1);

    /* PA2(TX)、PA3(RX) 复用为 USART1 (AF7) */
    gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_2);
    gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_3);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_3);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    /* USART1 参数配置：115200, 8 位数据, 1 位停止位, 无校验 */
    usart_deinit(USART1);
    usart_baudrate_set(USART1, 115200U);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);

    /* 配置 USART1_RX 的 DMA 通道 */
    usart1_dma_rx_config();

    /* 使能 USART1 空闲中断并配置 NVIC */
    usart_interrupt_enable(USART1, USART_INT_IDLE);
    nvic_irq_enable(USART1_IRQn, 1U, 0U);

    /* 补偿 485 A/B 线接反导致的信号反相（交换 A/B 线后可删除这两行） */
    usart_invert_config(USART1, USART_TXPIN_ENABLE);
    usart_invert_config(USART1, USART_RXPIN_ENABLE);

    usart_enable(USART1);
}

/* RS485 发送一帧数据，自动控制 PC2 方向引脚（高电平发送，低电平接收） */
void usart1_send_data(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    /* 发送期间关闭接收和空闲中断，避免 485 自收或方向切换产生误触发 */
    usart_interrupt_disable(USART1, USART_INT_IDLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_DISABLE);
    usart_receive_config(USART1, USART_RECEIVE_DISABLE);
    dma_channel_disable(DMA0, DMA_CH5);

    /* 切换 485 芯片为发送方向 */
    gpio_bit_set(GPIOC, GPIO_PIN_2);

    for(i = 0U; i < len; i++) {
        while(RESET == usart_flag_get(USART1, USART_FLAG_TBE)) {
        }
        usart_data_transmit(USART1, data[i]);
    }

    /* 等待最后一个字节完全发送出去后再切回接收方向 */
    while(RESET == usart_flag_get(USART1, USART_FLAG_TC)) {
    }

    /* 清除发送期间可能残留的接收与空闲标志 */
    (void)usart_data_receive(USART1);
    usart_flag_clear(USART1, USART_FLAG_IDLE);

    /* 重置 DMA 并重新开启接收 */
    dma_flag_clear(DMA0, DMA_CH5, DMA_FLAG_FTF);
    dma_memory_address_config(DMA0, DMA_CH5, DMA_MEMORY_0, (uint32_t)usart1_rx_buffer);
    dma_transfer_number_config(DMA0, DMA_CH5, USART1_RX_BUF_SIZE);
    dma_channel_enable(DMA0, DMA_CH5);

    /* 切换 485 芯片为接收方向 */
    gpio_bit_reset(GPIOC, GPIO_PIN_2);

    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);
}

/* ---------------- printf 重定向（不使用 MicroLIB） ---------------- */
#if !defined(__MICROLIB)
#include <stdio.h>

#if defined(__CC_ARM)
#pragma import(__use_no_semihosting)
#elif defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
__asm(".global __use_no_semihosting\n\t");
#endif

#if !(defined(__STRICT_ANSI__) && !__FILE_INCOMPLETE)
struct __FILE {
    int handle;
};
#endif

FILE __stdout;

void _sys_exit(int x)
{
    (void)x;
    while(1) {
    }
}

void _ttywrch(int ch)
{
    (void)ch;
}

int ferror(FILE *f)
{
    (void)f;
    return EOF;
}

/* printf 底层输出：通过 USART1(RS485) 发送，自动控制方向引脚 */
int fputc(int ch, FILE *f)
{
    uint8_t data = (uint8_t)ch;

    (void)f;
    usart1_send_data(&data, 1U);
    return ch;
}
#endif
