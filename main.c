#include <stdint.h>
#include <stdbool.h>   

#define BIT(x) (1UL << (x))
#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define PIN(bank, num) (((bank) - 'A') << 8 | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)
#define RCC ((struct rcc*) 0x40023800)


typedef struct 
{
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR,
     IDR, ODR, BSRR, LCKR, AFR[2];
} GPIO;

struct rcc
{
    volatile uint32_t CR, PLLCFGR, CFGR, CIR, AHB1RSTR, AHB2RSTR, AHB3RSTR,
      RESERVED0, APB1RSTR, APB2RSTR, RESERVED1[2], AHB1ENR, AHB2ENR, AHB3ENR,
      RESERVED2, APB1ENR, APB2ENR, RESERVED3[2], AHB1LPENR, AHB2LPENR,
      AHB3LPENR, RESERVED4, APB1LPENR, APB2LPENR, RESERVED5[2], BDCR, CSR,
      RESERVED6[2], SSCGR, PLLI2SCFGR;
};

enum {GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG};

static inline void gpio_set_mode(uint16_t pin, uint8_t mode)
{
    GPIO *gpio = GPIO(PINBANK(pin));
    uint8_t n = (uint8_t) PINNO(pin);
    gpio->MODER &= ~(3U << (n * 2));
    gpio->MODER |= (mode & 3) << (n * 2);
}

static inline void gpio_write(uint16_t pin, bool val)
{
    GPIO *gpio = GPIO(PINBANK(pin));
    gpio->BSRR = (1U << PINNO(pin)) << (val ? 0 : 16);
}

static inline void spin(volatile uint32_t count) {
  while (count--) (void) 0;
}

int main(void)
{
    uint16_t orangeLed = PIN('D', 13);
    RCC->AHB1ENR |= BIT(PINBANK(orangeLed));
    gpio_set_mode(orangeLed, GPIO_MODE_OUTPUT);
     for (;;) {
    gpio_write(orangeLed, true);
    spin(999999);
    gpio_write(orangeLed, false);
    spin(999999);
  }
    return 0;
}
// Startup code
 __attribute__((naked, noreturn)) void _reset(void) {
  // memset .bss to zero, and copy .data section to RAM region
  extern long _sbss, _ebss, _sdata, _edata, _sidata;
  for (long *dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
  for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;) *dst++ = *src++;

  main();             // Call main()
  for (;;) (void) 0;  // Infinite loop in the case if main() returns
}


extern void _estack(void);  // Defined in link.ld

// 16 standard and 82 STM32-specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 82])(void) = {
  _estack, _reset
};