#include "main.h"
#include "user_gpio.h"
#include "user_usart.h"
uint16_t len;
int main(void)
{
    
    systick_config();
    gpio_init();
    usart1_config();

    /* 上电发送一条测试信息，验证 485 发送方向 */
    printf("RS485 test ready\r\n");

    while(1) {
        if(usart1_rx_flag) {
            /* 收到一帧数据后原样回发，验证 485 双向通信 */
            
            len = usart1_rx_len;
            usart1_rx_flag = 0U;
            if(len < USART1_RX_BUF_SIZE) {
                usart1_rx_buffer[len] = '\0';
            }
            printf("REC[%d]:%s\r\n", len,usart1_rx_buffer);
            gpio_bit_toggle(GPIOC, GPIO_PIN_13);
        }
    }
}
