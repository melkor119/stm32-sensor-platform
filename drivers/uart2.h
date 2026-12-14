#pragma once

#include "register.h"
#include "board.h"
#include "../common/nvic.h"

void uart2_init(uint32_t pclk1, uint32_t baud);

void uart2_putc(char c);

void uart2_write(const char *s, size_t size);

void uart2_getc(char *c);

void uart2_puts(const char *s);

bool uart2_getc_nonblocking(char *c);

void uart2_idle_irq_init(void);