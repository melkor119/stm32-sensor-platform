#include "uart2.h"
#include "ringbuf.h"
#include "app_tasks.h"





void uart2_init(uint32_t pclk1, uint32_t baud)
{
    gpio_set_af(UART2_TX, 7);
    gpio_set_af(UART2_RX, 7); // USART
    RCC->APB1ENR |= BIT(17);  // USART2 clock
    USART2->BRR = (pclk1 + baud / 2) / baud;
    USART2->CR1 = BIT(13) | BIT(3) | BIT(2); // UART, Transmitter and Receiver enable
}

void uart2_putc(char c)
{
    while (!(USART2->SR & BIT(7)))
    {
    } // wait while data is not transferred to the shift register
    USART2->DR = (uint8_t)c;
}

void uart2_write(const char *s, size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        uart2_putc(s[i]);
    }
}

void uart2_getc(char *c)
{
    while (!(USART2->SR & BIT(5)))
    {
    } // while data is not received, wait
    *c = (char)USART2->DR;
}

void uart2_puts(const char *s)
{
    while (*s)
        uart2_putc(*s++);
}

bool uart2_getc_nonblocking(char *c)
{
    if (!(USART2->SR & BIT(5))) // RXNE 0, data is not received
        return false;
    else
    {
        *c = (char)USART2->DR;
        return true;
    }
}

void uart2_idle_irq_init(void)
{
    USART2->CR1 |= BIT(4); // IDLE interrupt enable
    nvic_set_priority(38, 6);
    nvic_enable(38); // USART2 IRQ
}


int _write(int fd, char* buf, int len) // syscall stub
{
    (void)fd;
    // before the scheduler starts there is only main so no lock is needed
    bool rtos = xTaskGetSchedulerState() == taskSCHEDULER_RUNNING;
    if (rtos)
        xSemaphoreTake(g_uart_mutex, portMAX_DELAY);
    for (int i = 0; i < len; i++)
    {
        if(buf[i] == '\n')
            uart2_putc('\r');
        uart2_putc(buf[i]);
    }
    if (rtos)
        xSemaphoreGive(g_uart_mutex);
    return len;
}



