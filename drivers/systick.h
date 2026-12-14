#pragma once

#include "../register.h"

static volatile uint32_t s_ticks;

void SysTick_Handler(void);

void systick_init(uint32_t ticks_per_ms);

uint32_t millis(void);

void delay_ms(uint32_t ms);
