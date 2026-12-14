#pragma once

#include <stdint.h>
#include <stddef.h>
#include <assert.h>

#define BIT(x) (1UL << (x))
#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define CFGR_HPRE_MASK (0xFU << 4)   // bits [7:4]
#define CFGR_PPRE1_MASK (0x7U << 10) // bits [12:10]
#define CFGR_PPRE2_MASK (0x7U << 13) // bits [15:13]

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

struct scb
{
    volatile uint32_t CPUID, ICSR, VTOR, AIRCR, SCR, CCR, SHPR1, SHPR2, SHPR3, SHCSR, CFSR, HFSR,
        RESERVED0, MMFAR, BFAR, AFSR;
};
static_assert(offsetof(struct scb, AFSR) == 0x3C, "AFSR offset");

struct syscfg
{
    volatile uint32_t MEMRMP, PMC, EXTICR[4], RESERVED[2], CMPCR;
};
static_assert(offsetof(struct syscfg, CMPCR) == 0x20, "CMPCR offset");

struct exti
{
    volatile uint32_t IMR, EMR, RTSR, FTSR, SWIER, PR;
};
static_assert(offsetof(struct exti, PR) == 0x14, "PR offset");

struct spi
{
    volatile uint32_t CR1, CR2, SR, DR, CRCPR, RXCRCR, TXCRCR, I2SCFGR, I2SPR;
};
static_assert(offsetof(struct spi, I2SPR) == 0x20, "I2SPR offset");

struct usart
{
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
};
static_assert(offsetof(struct usart, GTPR) == 0x18, "GTPR offset");

typedef struct
{
    volatile uint32_t CR, NDTR, PAR, M0AR, M1AR, FCR;
}dma_stream;

struct dma
{
    volatile uint32_t LISR, HISR, LIFCR, HIFCR;
    dma_stream S[8];
};

#define GPIO(bank) ((GPIO *)(0x40020000 + 0x400 * (bank)))
#define RCC ((struct rcc *)(0x40023800))
#define FLASH ((struct flash *)(0x40023C00))
#define SYSTICK ((struct systick *)(0xE000E010))
#define TIM2 ((struct tim *)0x40000000)
#define TIM4 ((struct tim*)0x40000800)
#define NVIC ((struct nvic *)0xE000E100)
#define SCB ((struct scb *)0xE000ED00)
#define SYSCFG ((struct syscfg *)0x40013800)
#define EXTI ((struct exti *)0x40013C00)
#define SPI1 ((struct spi *)0x40013000)
#define USART2 ((struct usart *)0x40004400)
#define DMA1 ((struct dma*)0x40026000)