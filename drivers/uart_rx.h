#pragma once

#include "ringbuf.h"
#include "register.h"
#include "nvic.h"

extern ringbuf_t rx_rb;
extern volatile uint32_t rx_dropped;

static inline void process(const uint8_t *p, size_t n)
{
    while (n--)
    {
        if (!rb_put(&rx_rb, *p++))
            rx_dropped++;
    }
}

void uart2_rx_dma_init(void);

void uart_rx_check(void);

