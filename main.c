#include <stdint.h>
#include <stdbool.h>  

#include "register.h"

#define BIT(x) (1UL << (x))
#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define PIN(bank, num) (((bank) - 'A') << 8 | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)

#define CFGR_HPRE_MASK (0xFU << 4) // bits [7:4]
#define CFGR_PPRE1_MASK (0x7U << 10) // bits [12:10]
#define CFGR_PPRE2_MASK (0x7U << 13) // bits [15:13]

#define PLLCFGR_RESET_VALUE (0x24003010)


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

void clock_init(void)
{
    RCC->CR |= BIT(16); // HSEON
    while(!(RCC->CR & BIT(17))) // wait until HSERDY is set
        (void)0;

    // the CPU waits 5 extra ticks but we're also setting prefetch, IC and DC bits
    FLASH->ACR = 5U | BIT(8) | BIT(9) | BIT(10);

    RCC->CFGR = (RCC->CFGR & ~(CFGR_HPRE_MASK | CFGR_PPRE1_MASK | CFGR_PPRE2_MASK)) 
    | (0U << 4) // system clock not divided (AHB prescaler)
    | (5U << 10) // AHB clock divided by 4 (APB low speed prescaler)
    | (4U << 13); // AHB clock divided by 2 (APB high speed prescaler)

    uint32_t pll = RCC->PLLCFGR;
    pll &= ~(0x3FU | (0x1FFU << 6) | (3U << 16) | BIT(22) | (0xFU << 24));
    pll |= 4U | (168U << 6) | (0U << 16) | BIT(22) | (7U << 24);
    RCC->PLLCFGR = pll;
    RCC->CR |= BIT(24); // PLLON
    while(!(RCC->CR & BIT(25))) // wait until PLLRDY is set
        (void)0;

    RCC->CFGR = (RCC->CFGR & ~3U) | 2U; // select system clock switch as PLL
    while((RCC->CFGR >> 2 & 3U) != 2U) // wait on hardware (SWS bit range is set and clear by hardware)
        (void)0;
}

int main(void)
{
    clock_init();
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

  *(volatile uint32_t *)0xE000ED88 |= (0xFU << 20); // turn on FPU
    __asm volatile ("dsb\n\tisb");

  main();             // Call main()
  for (;;) (void) 0;  // Infinite loop in the case if main() returns
}


extern void _estack(void);  // Defined in link.ld

// 16 standard and 82 STM32-specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 82])(void) = {
  _estack, _reset
};