TARGET       = firmware
DEBUG        ?= 1
PRINTF_FLOAT ?= 0

ifeq ($(DEBUG),1)
  OPT = -g3 -Og
else
  OPT = -g3 -Os
endif

MCU = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
RTOS = third_party/FreeRTOS-Kernel

CFLAGS += -I$(RTOS)/include -I$(RTOS)/portable/GCC/ARM_CM4F -Iapp
CFLAGS += -Wall -Wextra -Werror -Wno-error=unused-variable -Wundef -Wshadow -Wdouble-promotion \
          -Wformat-truncation -fno-common \
          $(OPT) -ffunction-sections -fdata-sections \
          -I. -Icommon -Idrivers $(MCU) $(EXTRA_CFLAGS)

LDFLAGS ?= -Tlink.ld -nostartfiles --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections -Wl,-Map=$(TARGET).map -Wl,--print-memory-usage

ifeq ($(PRINTF_FLOAT),1)
  LDFLAGS += -u _printf_float
endif

SOURCES = main.c common/startup.c $(wildcard drivers/*.c app/*.c) $(RTOS)/tasks.c $(RTOS)/queue.c $(RTOS)/list.c $(RTOS)/timers.c \
 $(RTOS)/portable/GCC/ARM_CM4F/port.c $(RTOS)/portable/MemMang/heap_4.c
HEADERS = $(wildcard *.h common/*.h drivers/*.h app/*.h)

build: $(TARGET).elf

$(TARGET).elf: $(SOURCES) $(HEADERS) link.ld Makefile
	arm-none-eabi-gcc $(SOURCES) $(CFLAGS) $(LDFLAGS) -o $@
	arm-none-eabi-size $@

$(TARGET).bin: $(TARGET).elf
	arm-none-eabi-objcopy -O binary $< $@

flash: $(TARGET).bin
	st-flash --reset write $< 0x8000000

clean:
	rm -f $(TARGET).elf $(TARGET).bin $(TARGET).map

.PHONY: build flash clean