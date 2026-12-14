#pragma once

#include "gpio.h"

#define LED_GREEN PIN('D', 12)
#define LED_ORANGE PIN('D', 13)
#define LED_RED PIN('D', 14)
#define LED_BLUE PIN('D', 15)
#define BUTTON PIN('A', 0)
#define ACCEL_CS PIN('E',3)
#define ACCEL_INT1 PIN('E', 0)
#define UART2_TX PIN('A', 2)
#define UART2_RX PIN('A', 3)

static inline int led_index(uint16_t pin)
{
    if(PINBANK(pin) != ('D'-'A')) // is BANK == 'D'?
        return -1;
    int n = PINNO(pin) - 12; 
    return (n >= 0 && n <= 3) ? n : -1; // is N in between 0 and 3?
}