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

struct tim
{
    volatile uint32_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER,
     CNT, PSC, ARR, RESERVED0, CCR1[4], RESERVED1, DCR, DMAR, OR;
};
static_assert(offsetof(struct tim, OR) == 0x50, "OR offset");

struct nvic
{
    volatile uint32_t ISER[8], RESERVED0[24], ICER[8], RESERVED1[24], ISPR[8],
    RESERVED2[24], ICPR[8], RESERVED3[24], IABR[8], RESERVED4[56];
    volatile uint8_t IPR[240];
    volatile uint32_t RESERVED5[644], STIR;
};
static_assert(offsetof(struct nvic, STIR) == 0xE00, "STIR offset");

#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define RCC ((struct rcc*)(0x40023800))
#define FLASH ((struct flash*)(0x40023C00))
#define SYSTICK ((struct systick*)(0xE000E010))
#define TIM2 ((struct tim*)0x40000000)
#define NVIC ((struct nvic*)0xE000E100)
