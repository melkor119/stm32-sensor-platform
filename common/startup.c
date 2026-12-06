#include <stdint.h>

int main(void);

void Default_Handler(void) { __asm volatile ("bkpt #0"); for (;;) (void)0; } // weak function

#define WEAK __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void) WEAK; void MemManage_Handler(void) WEAK;
void BusFault_Handler(void) WEAK; void UsageFault_Handler(void) WEAK;
void SVC_Handler(void) WEAK; void DebugMon_Handler(void) WEAK;
void PendSV_Handler(void) WEAK; void SysTick_Handler(void) WEAK;
void EXTI0_IRQHandler(void) WEAK; void EXTI1_IRQHandler(void) WEAK;
void DMA1_Stream5_IRQHandler(void) WEAK; void DMA1_Stream6_IRQHandler(void) WEAK;
void TIM2_IRQHandler(void) WEAK; void TIM4_IRQHandler(void) WEAK;
void USART2_IRQHandler(void) WEAK;
void HardFault_Handler(void); 

// Startup code
 __attribute__((naked, noreturn)) void _reset(void) {
  // memset .bss to zero, and copy .data section to RAM region
  extern long _sbss, _ebss, _sdata, _edata, _sidata;
  for (long *dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
  for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;) *dst++ = *src++;

  *(volatile uint32_t *)0xE000ED88 |= (0xFU << 20); // turn on FPU
    __asm volatile ("dsb\n\tisb");

  main();             // Call main()
  for (;;) (void) 0;  // Infinite loop in the case if main() returns
}


extern void _estack(void);  // Defined in link.ld

#define IRQ(n) (16 + (n))
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init" // later entries override the range

// 16 standard and 82 STM32-specific handlers
__attribute__((section(".vectors"))) void (*const tab[16 + 82])(void) = {
  _estack, _reset, [15] = SysTick_Handler, [44] = TIM2_IRQHandler,
  [0] = _estack,
 [1] = _reset,
 [2 ... 97] = Default_Handler, // GCC range designator
 [2] = NMI_Handler, [3] = HardFault_Handler,
 [4] = MemManage_Handler, [5] = BusFault_Handler, [6] = UsageFault_Handler,
 [11] = SVC_Handler, [12] = DebugMon_Handler,
 [14] = PendSV_Handler, [15] = SysTick_Handler,
 [IRQ(6)] = EXTI0_IRQHandler, [IRQ(7)] = EXTI1_IRQHandler,
 [IRQ(16)] = DMA1_Stream5_IRQHandler, [IRQ(17)] = DMA1_Stream6_IRQHandler,
 [IRQ(28)] = TIM2_IRQHandler, [IRQ(30)] = TIM4_IRQHandler,
 [IRQ(38)] = USART2_IRQHandler,
};
#pragma GCC diagnostic pop

