#include "pwm.h"

void leds_pwm_init(void)
{
    for (uint8_t i = 12; i <= 15; i++)
        gpio_set_af((PIN('D', i)), 2); // AF2 = TIM4_CH1..TIM4_CH4
    RCC->APB1ENR |= BIT(2); // enable TIM4 clock
    TIM4->PSC = 83; // CK_CNT is equal to f_CK_PSC/(PSC + 1), so 84Mhz/84 = 1Mhz counter clock
    TIM4->ARR = 1000 - 1; // 1 Khz
    // set PWM mode 1 for CH1 and CH2, and set preload enable register
    TIM4->CCMR1 = (6U << 4) | BIT(3) | (6U << 12) | BIT(11);
    TIM4->CCMR2 = (6U << 4) | BIT(3) | (6U << 12) | BIT(11); // CH3 and CH4
    TIM4->CCER = BIT(0) | BIT(4) | BIT(8) | BIT(12); // enable CH1-..-CH4 outputs
    TIM4->CR1 = BIT(7); // auto-reload preload enable
    TIM4->EGR = BIT(0); // update generation
    TIM4->CR1 |= BIT(0); // counter enable
}

void led_set(int led, uint8_t percent)
{
    if(percent > 100)
        percent = 100;
    TIM4->CCR1[led] = percent * 10U; // set duty cycle
}