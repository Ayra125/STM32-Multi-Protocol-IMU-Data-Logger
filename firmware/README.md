# Firmware

Bare-metal STM32F446 firmware for reading an MPU-6050 and driving an SSD1306 over I²C, logging samples
to a W25Q128 over SPI, and reporting telemetry and exact HAL failure statuses over USART2.

## Structure

- `Core/` — application entry point, peripheral initialization, and system configuration
- `Drivers/` — STM32 HAL and CMSIS
- `Peripherals/` — device drivers for the MPU-6050, SSD1306, and W25Q128
- `tests/` — host-side mocked behavioral tests for the W25Q128 driver
- `firmware.ioc` — reproducible STM32CubeMX pin, clock, and peripheral configuration

## Build

Install an Arm GNU toolchain, then provide its executable prefix:

```bash
make TOOLCHAIN=/path/to/arm-none-eabi-
```

Build products are written under `build/`, which is ignored by Git.

## Host-side tests

The mocked tests use the host C compiler and do not require STM32 hardware:

```bash
make test
```

The suite runs 16 W25Q128 behavioral cases covering success, busy retries, timeout/error propagation,
chip-select release, read/write/erase, and the complete `EF 40 18` JEDEC ID. These tests validate C
control flow only; physical SPI timing, wiring, and electrical behavior still require hardware.

## Current validation status

The firmware cross-compiles successfully and the mocked W25Q128 tests pass. Physical execution has
not been validated: live IMU readings, OLED output, UART output, flash write/readback, logic-analyzer
captures, and electrical measurements remain pending until hardware is available.
