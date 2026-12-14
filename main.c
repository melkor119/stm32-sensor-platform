#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#define HIGH true
#define LOW false
#define M(num) ((num) * 1000000UL)

#include "register.h"
#include "common/nvic.h"
#include "drivers/systick.h"
#include "drivers/gpio.h"
#include "drivers/spi.h"
#include "drivers/lis3dsh.h"
#include "drivers/uart2.h"
#include "drivers/uart_rx.h"
#include "drivers/pwm.h"
#include "app/shell.h"
#include "app/mode.h"
#include "board.h"

static volatile bool s_button_event;
static volatile uint32_t s_last_press;
static volatile bool s_accel_ready;
static volatile uint32_t s_accel_count;

tilt_mode g_mode = MODE_COMPASS;
bool g_stream = false;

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
    s_accel_ready = true;
    s_accel_count++;
}

void button_init(void)
{
    gpio_set_mode(BUTTON, GPIO_MODE_INPUT);
    /* RCC->APB2ENR |= BIT(14);    // SYSCFG clock enable
    SYSCFG->EXTICR[0] &= ~0xFU; // lower 4 bits are set to 0, so PA[0]
    EXTI->RTSR |= BIT(0);       // alarm on rising edge of line 0
    EXTI->IMR |= BIT(0);        // do not mask line 0
    nvic_enable(6);  */
    // EXTI0_IRQHandler
}

static inline bool check_output(uint16_t pin)
{
    return (bool)(GPIO(PINBANK(pin))->ODR & BIT(PINNO(pin)));
}

void button_poll()
{
    static bool stable = false;
    static uint8_t count = 0;
    const bool raw = GPIO(PINBANK(BUTTON))->IDR & BIT(0);
    if (raw == stable)
        count = 0;
    else
    {
        count++;
        if (count == 3)
        {
            stable = raw;
            count = 0;
            if (stable)
                s_button_event = true;
        }
    }
}

void accel_irq_init()
{
    gpio_set_mode(ACCEL_INT1, GPIO_MODE_INPUT);
    RCC->APB2ENR |= BIT(14);                              // SYSCFG clock enable
    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~0xFU) | 4U; // EXTI1 -> port E
    EXTI->IMR |= BIT(0);                                  // unmask line 0
    EXTI->RTSR |= BIT(0);                                 // rising trigger selection register line 0
    accel_write_reg(0x23, 0xC8);                          // DRDY signal enable, active high, latched, INT1_EN
    nvic_enable(6);
    accel_raw test;
    accel_read_raw(&test);
}

static inline int iabs(int x)
{
    if (x < 0)
        return -x;
    else
        return x;
}

void show_tilt(const accel_mg *mg, tilt_mode mode)
{
    static bool tilted = false; // remembered between calls
    int ax = iabs(mg->x), ay = iabs(mg->y);
    int m = ax > ay ? ax : ay;

    if (!tilted && m > 170)
        tilted = true;
    else if (tilted && m < 130)
        tilted = false;

    bool red = false, green = false, orange = false, blue = false;

    if (tilted)
    {
        switch (mode)
        {
        case MODE_COMPASS:
            if (ax > ay)
            {
                red = mg->x > 0;
                green = mg->x < 0;
            }
            else
            {
                orange = mg->y > 0;
                blue = mg->y < 0;
            }
            break;
        case MODE_LEVEL:
            if (ax > 130)
            {
                red = mg->x > 0;
                green = mg->x < 0;
            }
            if (ay > 130)
            {
                orange = mg->y > 0;
                blue = mg->y < 0;
            }
            break;
        case MODE_MANUAL:
            break;
        }
    }

    led_set(led_index(LED_RED), red ? 100 : 0);
    led_set(led_index(LED_GREEN), green ? 100 : 0);
    led_set(led_index(LED_ORANGE), orange ? 100 : 0);
    led_set(led_index(LED_BLUE), blue ? 100 : 0);
}

int main(void)
{
    clock_init();
    systick_init(168000);
    uart2_init(M(42), 115200);
    spi1_init();
    delay_ms(10);
    button_init();
    accel_config();
    accel_irq_init();
    leds_pwm_init();
    uart2_rx_dma_init();
    uart2_idle_irq_init();

    // const uint16_t leds[] = {LED_BLUE, LED_GREEN, LED_ORANGE, LED_RED};
    // const char* led_names[]  = {"BLUE", "GREEN", "ORANGE", "RED"};

    setvbuf(stdout, NULL, _IONBF, 0);
    const uint32_t *uid = (const uint32_t *)0x1FFF7A10; // fixed memory addresses for factory prints
    uint16_t flash_kb = *(const uint16_t *)0x1FFF7A22;
    printf("\n=== STM32F407 sensor platform ===\n");
    printf("SYSCLK 168 MHz, UID %08lX-%08lX-%08lX, flash %u KB\n",
           uid[2], uid[1], uid[0], flash_kb);
    printf("Accelerometer: %s\n", accel_id() == 0x3F ? "LIS3DSH" : "LIS302DL");
    uint32_t next_call = 0, next_stream = 0;
    accel_mg mg;
    for (;;)
    {
        uint32_t now = millis();
        uint8_t b;
        while (rb_get(&rx_rb, &b))
            shell_feed((char)b);
        if (s_accel_ready)
        {
            s_accel_ready = false;
            accel_read(&mg);
            if (g_mode != MODE_MANUAL)
                show_tilt(&mg, g_mode);
        }
        if ((int32_t)(now - next_call) >= 0)
        {
            next_call += 10;
            button_poll();
        }
        if (g_stream && (int32_t)(now - next_stream) >= 0)
        {
            next_stream = now + 1000; // 1 Hz
            printf("X:%5ld Y:%5ld Z:%5ld\n", mg.x, mg.y, mg.z);
        }
        if (s_button_event)
        {
            s_button_event = false;
            if (g_mode == MODE_COMPASS)
                g_mode = MODE_LEVEL;
            else if (g_mode == MODE_LEVEL)
                g_mode = MODE_COMPASS;
        }
    }
}
