#pragma once

#include <stdint.h>

static inline void nvic_enable(uint8_t irq)
{
    NVIC->ISER[irq >> 5] = 1U << (irq & 31);
}

// 0 is most urgent and 15 is least
// use 5 to 15 for any interrupt that calls FreeRTOS
static inline void nvic_set_priority(uint8_t irq, uint8_t prio)
{
    NVIC->IPR[irq] = (uint8_t)(prio << 4);
}
