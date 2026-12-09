#include "spi.h"

#include "board.h"


void spi1_init(void)
{
    gpio_set_af(PIN('A', 5), 5); // SPI1 SCK alternate function
    gpio_set_af(PIN('A', 6), 5); // MISO (master in slave out)
    gpio_set_af(PIN('A', 7), 5); // MOSI (master out slave in)
    gpio_set_mode(ACCEL_CS, GPIO_MODE_OUTPUT); // Chip select IDLE high
    gpio_write(ACCEL_CS, true);

    RCC->APB2ENR |= BIT(12); //

    SPI1->CR1 = BIT(0) | BIT(1) | BIT(2) // CPHA = 1, CPOL = 1, master
                | (3U << 3) // baud rate
                | BIT(8) | BIT(9); // SSM (software slave management) + SSI (internal slave select)

    SPI1->CR1 |= BIT(6); // enable SPI

}

uint8_t spi1_transfer(uint8_t out)
{
    while(!(SPI1->SR & BIT(1))) // wait while Tx buffer is full
        (void)0;
    SPI1->DR = out; // 8 bit DFF
    while(!(SPI1->SR & BIT(0))) // wait for Rx buffer to fill
        (void)0;
    return (uint8_t)SPI1->DR;
}