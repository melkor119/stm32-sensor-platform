#pragma once

#include <stdint.h>
#include <stddef.h>
#include <assert.h>

#define BIT(x) (1UL << (x))
#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define PIN(bank, num) (((bank) - 'A') << 8 | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)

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
static_assert(offsetof(struct rcc, PLLI2SCFGR) == 0x84, "PLLI2SCFGR offset");

struct flash
{
    volatile uint32_t ACR, KEYR, OPTKEYR, SR, CR, OPTCR;
};
static_assert(offsetof(struct flash, OPTCR) == 0x14, "OPTCR offset");

struct systick
{
    volatile uint32_t CTRL, LOAD, VAL, CALIB;
};
static_assert(offsetof(struct systick, CALIB) == 0x0C, "CALIB offset");

#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define RCC ((struct rcc*)(0x40023800))
#define FLASH ((struct flash*)(0x40023C00))
#define SYSTICK ((struct systick*)(0xE000E010))
