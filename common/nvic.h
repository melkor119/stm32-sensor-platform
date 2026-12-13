#pragma once

#include <stdint.h>

static inline void nvic_enable(uint8_t irq)
{
    NVIC->ISER[irq >> 5] = 1U << (irq & 31);
}