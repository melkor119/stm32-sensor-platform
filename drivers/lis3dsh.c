#include "lis3dsh.h"

#define CTRL_REG4 (0x20)
#define CTRL_REG5 (0x24)
#define CRTL_REG6 (0x25)

uint8_t accel_read_reg(uint8_t reg)
{
    gpio_write(ACCEL_CS, false); // CS low (active low)

    spi1_transfer(reg | BIT(7)); // register we want to read and Read mode
    uint8_t value = spi1_transfer(0x00); // send nothing, while we get the read value
    // full duplex

    while(SPI1->SR & BIT(7))
        (void)0;

    gpio_write(ACCEL_CS, true); // disconnect

    return value;
}

void accel_write_reg(uint8_t reg, uint8_t data)
{
    gpio_write(ACCEL_CS, false);

    spi1_transfer(reg & ~BIT(7)); // register we want to write into and W bit
    spi1_transfer(data); // send data

    while(SPI1->SR & BIT(7))
        (void)0;

    gpio_write(ACCEL_CS, true);
}

void accel_config(void)
{
    accel_write_reg(CTRL_REG4, 0x67);
    if(0x67 != accel_read_reg(CTRL_REG4))
        return;
    accel_write_reg(CTRL_REG5, 0x00);
    if(0x00 != accel_read_reg(CTRL_REG5))
        return;
    accel_write_reg(CRTL_REG6, 0x10);
    if(0x10 != accel_read_reg(CRTL_REG6))
        return;
}

void accel_read_raw(accel_raw *r)
{
    uint8_t b[6];
    gpio_write(ACCEL_CS, false);
    spi1_transfer(0x28 | BIT(7)); // let accelero know you want to read REG 0x28
    for (uint8_t i = 0; i < 6; i++)
    {
        b[i] = spi1_transfer(0x00); // now read
    }
    gpio_write(ACCEL_CS, true);
    r->x = (int16_t)(b[1] << 8 | b[0]);
    r->y = (int16_t)(b[3] << 8 | b[2]);
    r->z = (int16_t)(b[5] << 8 | b[4]);
}

void accel_read(accel_mg* m)
{
    accel_raw raw;
    accel_read_raw(&raw);
    m->x = (int32_t)raw.x * 6 / 100;
    m->y = (int32_t)raw.y * 6 / 100;
    m->z = (int32_t)raw.z * 6 / 100;
}

int accel_id(void)
{
    return (int)accel_read_reg(0x0F);
}
