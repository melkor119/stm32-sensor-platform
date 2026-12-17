#include "systick.h"    

#include "FreeRTOS.h"
#include "task.h"

void xPortSysTickHandler(void); // FreeRTOS tick, defined in port.c

void SysTick_Handler(void)
{
    s_ticks++;
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
        xPortSysTickHandler();
}

void systick_init(uint32_t ticks_per_ms)
{
    SYSTICK->LOAD = ticks_per_ms - 1;
    SYSTICK->VAL = 0;
    SYSTICK->CTRL = BIT(0) | BIT(1) | BIT(2); // ENABLE, TICKINT CLKSOURCE set to 1
}

uint32_t millis(void) { return s_ticks;}

void delay_ms(uint32_t ms)
{
    uint32_t start = s_ticks;
    while(s_ticks - start < ms)
        (void)0;
}