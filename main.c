#include <stdint.h>

typedef struct 
{
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR,
     IDR, ODR, BSRR, LCKR, AFR[2];
} GPIO;



#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define PIN(bank, num) (((bank) - 'A') << 8 | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)


enum {GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG};

static inline void gpio_set_mode(uint16_t pin, uint8_t mode)
{
    GPIO *gpio = GPIO(PINBANK(pin));
    uint8_t n = PINNO(pin);
    gpio->MODER &= ~(3U << (n * 2));
    gpio->MODER |= (mode & 3) << (n * 2);
}


// Startup code
__attribute__((naked, noreturn)) void _reset(void) {
  for (;;) (void) 0;  // Infinite loop
}

extern void _estack(void);  // Defined in link.ld

// 16 standard and 82 STM32-specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 82])(void) = {
  _estack, _reset
};