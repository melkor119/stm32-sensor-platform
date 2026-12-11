#include "gpio.h"
#include "../register.h"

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

void gpio_set_af(uint16_t pin, uint8_t func)
{
    gpio_set_mode(pin, GPIO_MODE_AF);
    
    GPIO* gpio = GPIO(PINBANK(pin));
    uint8_t pinno = PINNO(pin);
    uint8_t index = pinno >> 3; // AFRL for pin [0,7] and AFRH for pin [8,15];
    uint8_t shift = ((pinno & 7) << 2); // each pin gets 4 bits for configuration

    gpio->AFR[index] &= ~(0xFUL << shift); // clear 4 bit field
    gpio->AFR[index] |= ((uint32_t)(func & 0xF) << shift); // set the field to the AF 

}