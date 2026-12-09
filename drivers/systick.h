#pragma once

#include "../register.h"

static volatile uint32_t s_ticks;

void SysTick_Handler(void) { s_ticks++; }

void systick_init(uint32_t ticks_per_ms)
{
    SYSTICK->LOAD = ticks_per_ms - 1;
    SYSTICK->VAL = 0;
    SYSTICK->CTRL = BIT(0) | BIT(1) | BIT(2); // ENABLE, TICKINT CLKSOURCE set to 1
}

uint32_t millis(void) { return s_ticks;}

void delay_ms(uint32_t ms)
{
    uint32_t start = s_ticks;
    while(s_ticks - start < ms)
        (void)0;
}