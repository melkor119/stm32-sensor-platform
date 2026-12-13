ENTRY(_reset);
MEMORY {
  flash(rx)  : ORIGIN = 0x08000000, LENGTH = 1024k   /* STM32F407VG: 1 MB flash */
  sram(rwx)  : ORIGIN = 0x20000000, LENGTH = 128k    /* SRAM1 112k + SRAM2 16k, contiguous */
  ccmram(rw) : ORIGIN = 0x10000000, LENGTH = 64k     /* CCM RAM: separate, CPU-only (no DMA) */
}
_estack     = ORIGIN(sram) + LENGTH(sram);    /* stack starts at end of SRAM: 0x20020000 */

SECTIONS {
  .vectors  : { KEEP(*(.vectors)) }   > flash  /* must be first: CPU reads it at 0x08000000 */
  .text     : { *(.text*) }           > flash
  .rodata   : { *(.rodata*) }         > flash

  .data : {
    _sdata = .;   /* .data section start */
    *(.first_data)
    *(.data SORT(.data.*))
    _edata = .;   /* .data section end */
  } > sram AT > flash
  _sidata = LOADADDR(.data);

  .bss : {
    _sbss = .;              /* .bss section start */
    *(.bss SORT(.bss.*) COMMON)
    _ebss = .;              /* .bss section end */
  } > sram

  . = ALIGN(8);
  PROVIDE(_end = .);     /* for cmsis_gcc.h; heap starts here */
  PROVIDE(end = .);
}
