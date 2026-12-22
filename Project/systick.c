/*!
    \file    systick.c
    \brief   the systick configuration file

    \version 2026-08-14, V3.4.0, firmware for GD32F4xx
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32f4xx.h"
#include "systick.h"

/* systick 中断频率：1000Hz，即 1ms 一个 tick */
#define TICK_FREQ_HZ      1000U
#define TICK_MAX_DELAY    0xFFFFFFFFU

/* 毫秒计数，在 SysTick 中断中递增 */
static volatile uint32_t tick_ms = 0U;

/*!
    \brief    configure systick
    \param[in]  none
    \param[out] none
    \retval     none
*/
void systick_config(void)
{
    /* setup systick timer for 1000Hz interrupts */
    if(SysTick_Config(SystemCoreClock / TICK_FREQ_HZ)) {
        /* capture error */
        while(1) {
        }
    }
    /* configure the systick handler priority */
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

/*!
    \brief    get current millisecond tick
    \param[in]  none
    \param[out] none
    \retval     current tick in milliseconds
*/
uint32_t get_tick(void)
{
    return tick_ms;
}

/*!
    \brief    increase tick counter (called from SysTick_Handler)
    \param[in]  none
    \param[out] none
    \retval     none
*/
void tick_increment(void)
{
    tick_ms++;
}

/*!
    \brief    delay a time in milliseconds (HAL style)
    \param[in]  count: count in milliseconds
    \param[out] none
    \retval     none
*/
void delay_ms(uint32_t count)
{
    uint32_t tickstart = get_tick();
    uint32_t wait = count;

    /* 与 HAL_Delay 一致：额外等待 1 个 tick，保证最小延时精度 */
    if(wait < TICK_MAX_DELAY) {
        wait += 1U;
    }

    /* 利用无符号减法自动处理 tick 溢出回绕 */
    while((get_tick() - tickstart) < wait) {
    }
}
