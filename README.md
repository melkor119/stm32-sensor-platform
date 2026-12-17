# STM32F407 Sensor Platform

Bare-metal firmware for the STM32F4 Discovery board: it reads the on-board accelerometer, shows tilt on the LEDs, and talks to a PC through a command shell over UART. Four FreeRTOS tasks run on top of drivers written at register level, **without HAL or CubeMX**.

<!-- Add your demo here, then delete this comment line and the closing one
![Demo](docs/demo.gif)
-->

## Features

- **Register-level drivers:** GPIO, PLL clock setup (168 MHz), SysTick, EXTI, SPI, USART with DMA, and timer PWM
- **LIS3DSH accelerometer:** read over SPI, 100 samples per second, triggered by the sensor's data-ready interrupt
- **UART reception without per-byte interrupts:** circular DMA, idle-line detection and a lock-free ring buffer
- **Command shell:** live sensor data, LED brightness, display modes and task statistics
- **FreeRTOS:** four tasks connected by queues and interrupt-to-task notifications, with a mutex protecting printed lines
- **Own startup code:** vector table, linker script, FPU setup and a HardFault handler that captures the faulting instruction

## How it works

```mermaid
flowchart LR
    ACC[LIS3DSH accelerometer] -- "data-ready interrupt" --> SENSOR[sensor task<br/>priority 3]
    ACC <-- SPI --> SENSOR
    SENSOR -- "queue, 16 readings" --> FILTER[filter task<br/>priority 2]
    BTN[User button] --> FILTER
    FILTER -- PWM --> LEDS[4 LEDs]
    FILTER -- "newest sample" --> SHELL[shell task<br/>priority 1]
    PC[PC terminal] <-- "UART, DMA on receive" --> SHELL
    HEART[heartbeat task<br/>priority 1] -- "blink flag" --> FILTER
```

1. The accelerometer raises an interrupt when a new reading is ready. The interrupt only wakes the **sensor task**.
2. The **sensor task** reads X, Y and Z over SPI and puts them in a queue.
3. The **filter task** smooths each axis with a low-pass filter, publishes the newest sample and updates the LEDs.
4. The **shell task** handles typed commands and prints the newest sample when streaming is on.
5. The **heartbeat task** blinks the blue LED once per second while the board is flat.

### Design decisions

- **The sensor task has the highest priority** because it has a deadline: the next reading arrives 10 ms later.
- **Only one task uses SPI**, so the bus needs no mutex. The `accel` command reads the newest sample from a queue instead of the chip.
- **The newest-sample queue has length 1 and is overwritten**, so the writer never waits and readers always get the latest one.
- **The button is polled, not interrupt-driven.** The button (PA0) and the accelerometer (PE0) both need EXTI line 0. The accelerometer gets it because its timing matters more, and the button is debounced in software.
- **A 50 ms timeout in the sensor task** recovers from a missed data-ready edge, which would otherwise stop the readings for good.
- **LED thresholds use hysteresis** (on above 170 mg, off below 130 mg), so the LEDs don't flicker at the limit.

## Hardware

| Part | Connection |
|---|---|
| Board | STM32F4 Discovery (STM32F407VG, Cortex-M4F) |
| Accelerometer | LIS3DSH on SPI1: PA5, PA6, PA7, chip select PE3, data-ready PE0 |
| LEDs | PD12 to PD15 on TIM4 PWM |
| Button | PA0 |
| USB to TTL adapter (3.3 V) | adapter RX to PA2, adapter TX to PA3, GND to GND |

Older Discovery boards carry a LIS302DL instead. The firmware reports it at startup but doesn't support reading it.

## Build and flash

You need the Arm GNU Toolchain (`arm-none-eabi-gcc`), `make`, and `st-flash` from the stlink tools.

```bash
git clone --recurse-submodules <repository-url>
cd <repository-folder>
make build
make flash
```

If you cloned without `--recurse-submodules`, run `git submodule update --init` to fetch FreeRTOS.

`make DEBUG=0` builds with size optimization instead of debug optimization. Run `make clean` first when you switch.

## Using the shell

Open the adapter's COM port in PuTTY or Tera Term at **115200 baud, 8N1, no flow control**, then type `help`.

| Command | What it does |
|---|---|
| `help` | lists the commands |
| `accel` | prints the newest X, Y and Z in mg |
| `stream on` / `stream off` | prints raw and filtered X, Y and Z twice per second |
| `mode compass` | lights the LED on the side that is tilted |
| `mode level` | shows both axes at once |
| `mode manual` | gives LED control to the `led` command |
| `led <0-3> <0-100\|on\|off>` | sets brightness: 0 green, 1 orange, 2 red, 3 blue |
| `info` | chip ID, flash size, uptime and dropped bytes |
| `tasks` | priority and free stack of each task, heap use, filter cost |

Set `mode manual` before using `led`, otherwise the tilt display overwrites it. The blue button switches between compass and level mode.

<!-- Fill in from your own board, then delete this comment line and the closing one
## Measurements

| What | Result |
|---|---|
| Filter cost per sample | ... CPU cycles |
| Data-ready timeouts after 10 minutes | ... |
| Bytes dropped when pasting 2 KB | ... |
| Free stack: sensor / filter / shell / heartbeat | ... / ... / ... / ... words |

![Raw and filtered readings while shaking the board](docs/filter.png)
-->

## Project layout

```
main.c         clock setup, startup order, button and tilt display
app/           tasks, command shell, FreeRTOS configuration and error hooks
drivers/       GPIO, SPI, UART, DMA receive, PWM, accelerometer, ring buffer
common/        startup code, vector table, interrupt helpers
register.h     register definitions for every peripheral used
board.h        pin names
link.ld        memory layout
third_party/   FreeRTOS kernel (git submodule)
```

## Credits

- [FreeRTOS kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel)
- [bare-metal-programming-guide](https://github.com/cpq/bare-metal-programming-guide) for the register-level style
- [stm32-usart-uart-dma-rx-tx](https://github.com/MaJerle/stm32-usart-uart-dma-rx-tx) for the DMA and idle-line pattern
