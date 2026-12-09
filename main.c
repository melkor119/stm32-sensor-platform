#include <stdint.h>
#include <stdbool.h>

#define HIGH true
#define LOW false

#include "register.h"
#include "drivers/systick.h"
#include "drivers/gpio.h"
#include "drivers/spi.h"
#include "drivers/lis3dsh.h"
#include "board.h"

static volatile bool s_button_event;
static volatile uint32_t s_last_press;

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4 \n" // bit 2 of EXC_RETURN: 0 = MSP, 1 = PSP
        "ite eq \n"
        "mrseq r0, msp \n"
        "mrsne r0, psp \n"
        "b hardfault_c \n");
}

void hardfault_c(uint32_t *frame)
{
    volatile uint32_t pc = frame[6];    // instruction that faulted
    volatile uint32_t lr = frame[5];    // who called it
    volatile uint32_t cfsr = SCB->CFSR; // why (PM0214: "Configurable fault status register")
    volatile uint32_t hfsr = SCB->HFSR;
    volatile uint32_t bfar = SCB->BFAR; // bad address, if CFSR bit 15 set
    (void)pc;
    (void)lr;
    (void)cfsr;
    (void)hfsr;
    (void)bfar;
    __asm volatile("bkpt #0"); // debugger stops here: print the variables
    for (;;)
        (void)0;
}

static inline void spin(volatile uint32_t count)
{
    while (count--)
        (void)0;
}

static inline void nvic_enable(uint8_t irq)
{
    NVIC->ISER[irq >> 5] = 1U << (irq & 31);
}

void TIM2_IRQHandler(void)
{
    TIM2->SR = ~1U; // clear UIF flag
    static bool on = false;
    on = !on;
    uint16_t blueLed = PIN('D', 15);
    gpio_write(blueLed, on);
}

void clock_init(void)
{
    RCC->CR |= BIT(16);          // HSEON
    while (!(RCC->CR & BIT(17))) // wait until HSERDY is set
        (void)0;

    // the CPU waits 5 extra ticks but we're also setting prefetch, IC and DC bits
    FLASH->ACR = 5U | BIT(8) | BIT(9) | BIT(10);

    RCC->CFGR = (RCC->CFGR & ~(CFGR_HPRE_MASK | CFGR_PPRE1_MASK | CFGR_PPRE2_MASK)) | (0U << 4) // system clock not divided (AHB prescaler)
                | (5U << 10)                                                                    // AHB clock divided by 4 (APB low speed prescaler)
                | (4U << 13);                                                                   // AHB clock divided by 2 (APB high speed prescaler)

    uint32_t pll = RCC->PLLCFGR;
    pll &= ~(0x3FU | (0x1FFU << 6) | (3U << 16) | BIT(22) | (0xFU << 24));
    pll |= 4U | (168U << 6) | (0U << 16) | BIT(22) | (7U << 24);
    RCC->PLLCFGR = pll;
    RCC->CR |= BIT(24);          // PLLON
    while (!(RCC->CR & BIT(25))) // wait until PLLRDY is set
        (void)0;

    RCC->CFGR = (RCC->CFGR & ~3U) | 2U; // select system clock switch as PLL
    while ((RCC->CFGR >> 2 & 3U) != 2U) // wait on hardware (SWS bit range is set and clear by hardware)
        (void)0;
}

void tim2_init(void)
{
    RCC->APB1ENR |= BIT(0); // TIM2 clock enable
    TIM2->PSC = 8399;       // TIM2 clock divided by the PSC value + 1, so 84 Mhz / 8400 = 10 Khz
    TIM2->ARR = 4999;       // Auto Reload Register, every 5k ticks 0 is reloaded, so half a second to reload
    TIM2->EGR = 1U;         // update generation
    TIM2->SR = ~1U;         // clear UIF (update interrupt flag)
    TIM2->DIER |= 1U;       // update interrupt enabled
    nvic_enable(28);
    TIM2->CR1 |= 1U; // counter enable
}

void EXTI0_IRQHandler(void)
{
    EXTI->PR = BIT(0); // clear pending register line 0
    uint32_t now = millis();
    if (now - s_last_press > 50)
    {
        s_last_press = now;
        s_button_event = true;
    }
}

void button_init(void)
{
    gpio_set_mode(BUTTON, GPIO_MODE_INPUT);
    RCC->APB2ENR |= BIT(14);    // SYSCFG clock enable
    SYSCFG->EXTICR[0] &= ~0xFU; // lower 4 bits are set to 0, so PA[0]
    EXTI->RTSR |= BIT(0);       // alarm on rising edge of line 0
    EXTI->IMR |= BIT(0);        // do not mask line 0
    nvic_enable(6);             // EXTI0_IRQHandler
}

int main(void)
{
    clock_init();
    systick_init(168000);
    RCC->AHB1ENR |= BIT(4) | BIT(0);
    spi1_init();
    delay_ms(10);
    accel_config();
    const uint16_t leds[] = {LED_GREEN, LED_BLUE, LED_RED};
    for (int i = 0; i < 3; i++)
        gpio_set_mode(leds[i], GPIO_MODE_OUTPUT);
    uint8_t read = accel_read_reg(0x0F);
    if (read == 0x3F)
        gpio_write(LED_GREEN, HIGH);
    else if (read == 0x3B)
        gpio_write(LED_BLUE, HIGH);
    else
        gpio_write(LED_RED, HIGH);

    accel_mg mg;
    for (;;)
    {
        accel_read(&mg);
    }
}
