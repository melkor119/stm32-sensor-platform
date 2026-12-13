#pragma once

#include "register.h"
#include "spi.h"    
#include "board.h"

typedef struct
{
    int16_t x, y, z;
} accel_raw;

typedef struct
{
    int32_t x, y, z;
} accel_mg;

uint8_t accel_read_reg(uint8_t reg);

void accel_write_reg(uint8_t reg, uint8_t data);

void accel_config(void);

void accel_read_raw(accel_raw *r);

void accel_read(accel_mg *mg);

int accel_id(void);