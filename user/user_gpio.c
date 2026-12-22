#include "user_gpio.h"

void gpio_init(void)
{
   led_config();
   pc2_output_config();
}
/*/* 配置 PC13 为推挽输出，用于驱动 LED */
void led_config(void)
{
    /* 使能 GPIOC 时钟 */
    rcu_periph_clock_enable(RCU_GPIOC);

    /* PC13 配置为推挽输出 */
    gpio_mode_set(GPIOC, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_13);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13);

    /* 初始状态熄灭 LED（常见板卡 PC13 LED 为低电平点亮） */
    gpio_bit_set(GPIOC, GPIO_PIN_13);
}

/* 配置 17 脚（PC2）为推挽输出 */
void pc2_output_config(void)
{
    /* 使能 GPIOC 时钟 */
    rcu_periph_clock_enable(RCU_GPIOC);

    /* PC2 配置为推挽输出，默认输出低电平 */
    gpio_mode_set(GPIOC, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_2);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    gpio_bit_reset(GPIOC, GPIO_PIN_2);
}


