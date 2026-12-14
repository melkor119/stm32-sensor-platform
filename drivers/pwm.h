#pragma once

#include "register.h"
#include "board.h"
#include "gpio.h"   

void leds_pwm_init(void);

void led_set(int led, uint8_t percent);