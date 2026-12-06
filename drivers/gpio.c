#include "gpio.h"
#include "register.h"

void gpio_set_mode(uint16_t pin, uint8_t mode)
{
    RCC->AHB1ENR |= BIT(PINBANK(pin)); // turn on clock  
    GPIO *gpio = GPIO(PINBANK(pin));
    uint8_t n = (uint8_t) PINNO(pin);
    gpio->MODER &= ~(3U << (n * 2));
    gpio->MODER |= (mode & 3) << (n * 2);
}

void gpio_write(uint16_t pin, bool val)
{
    GPIO *gpio = GPIO(PINBANK(pin));
    gpio->BSRR = (1U << PINNO(pin)) << (val ? 0 : 16);
}