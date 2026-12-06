DEBUG ?= 1
ifeq ($(DEBUG),1)
  OPT = -g3 -Og
else
  OPT = -g3 -Os
endif

CFLAGS  ?= -W -Wall -Wextra -Werror -Wundef -Wshadow -Wdouble-promotion \
           -Wformat-truncation -fno-common -Wconversion \
           $(OPT) -ffunction-sections -fdata-sections -I. -Icommon -Idrivers \
           -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 $(EXTRA_CFLAGS)
LDFLAGS ?= -Tlink.ld -nostartfiles -nostdlib --specs nano.specs -lc -lgcc \
           -Wl,--gc-sections -Wl,-Map=$@.map

SOURCES = main.c common/startup.c $(wildcard drivers/*.c)
HEADERS = $(wildcard *.h common/*.h drivers/*.h)

build: firmware.elf

firmware.elf: $(SOURCES) $(HEADERS) link.ld
	arm-none-eabi-gcc $(SOURCES) $(CFLAGS) $(LDFLAGS) -o $@
	arm-none-eabi-size $@

firmware.bin: firmware.elf
	arm-none-eabi-objcopy -O binary $< $@

flash: firmware.bin
	st-flash --reset write $< 0x8000000

clean:
	rm -f firmware.elf firmware.bin firmware.elf.map

.PHONY: build flash clean