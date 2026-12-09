#pragma once

#include "gpio.h"
#include "../register.h"

void spi1_init(void);

uint8_t spi1_transfer(uint8_t out);