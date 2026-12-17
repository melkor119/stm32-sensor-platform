#include "uart_rx.h"
#include "app_tasks.h"

#define RX_DMA_SIZE 64

static uint8_t rx_dma[RX_DMA_SIZE];
static size_t rx_old;

ringbuf_t rx_rb;
volatile uint32_t rx_dropped;

void uart2_rx_dma_init(void)
{
    RCC->AHB1ENR |= BIT(21); // DMA1 clock
    dma_stream *s = &(DMA1->S[5]); // USART2 RX (Stream 5)
    s->CR &= ~BIT(0); // set EN bit to 0 (we're only allowed to program the config when this bit is 0)
    while(s->CR & BIT(0)) {}
    DMA1->HIFCR = 0x3DU << 6; // Clear all Stream 5 flags
    s->PAR = (uint32_t)&USART2->DR; // Peripheral address register = USART2 data register
    s->M0AR = (uint32_t)rx_dma; // where we want to transmit data to
    s->NDTR = RX_DMA_SIZE; // number of items to transfer

    /* set channel to 4, set memory increment mode to 1
    enable transfer complete and half transter interrupt
    circular (reload NTDR), DIR (peripheral to memory)*/
    s->CR = (4U << 25) | BIT(10) | BIT(8) | BIT(4) | BIT(3);

    s->CR |= BIT(0); // enable stream
    USART2->CR3 |= BIT(6); // DMA enable receiver
    nvic_set_priority(16, 6);
    nvic_enable(16);
}

void uart_rx_check(void)
{
      size_t pos = RX_DMA_SIZE - DMA1->S[5].NDTR;
    if (pos == RX_DMA_SIZE)
        pos = 0;

    if (pos != rx_old)
    {
        if (pos > rx_old)
            process(rx_dma + rx_old, pos - rx_old);
        else // dma wrapped (modulo 64)
        {
            process(rx_dma + rx_old, RX_DMA_SIZE - rx_old); // first process the tail
            process(rx_dma, pos);                           // then head
        }
        rx_old = pos;
    }
}


void DMA1_Stream5_IRQHandler(void)
{
    uint32_t flags = DMA1->HISR;
    DMA1->HIFCR = flags & (BIT(10) | BIT(11)); // clear half-transfer and transfer complete interrupt flag
    uart_rx_check();
    shell_wake_from_isr(); // new bytes are waiting
}

void USART2_IRQHandler(void)
{
    /*
    This bit is set by hardware when an Idle Line is detected. An interrupt is generated if the 
IDLEIE=1 in the USART_CR1 register. It is cleared by a software sequence (an read to the 
USART_SR register followed by a read to the USART_DR register). 
    */
    if(USART2->SR & BIT(4))
    {
        USART2->SR;
        USART2->DR;
        uart_rx_check();
        shell_wake_from_isr(); // new bytes are waiting
    }
}