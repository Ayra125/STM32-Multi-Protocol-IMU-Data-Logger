# Nucleo-F446RE Bring-Up: What Went Wrong and How It Was Fixed

First live bring-up of the current firmware on a NUCLEO-F446RE (MB1136 rev C) with an MPU-6050
breakout, an SSD1306 OLED module, and a W25Q128 flash chip (September 28, 2026). Each entry gives the
symptom, the cause, how it was diagnosed, and the fix.

**Debug setup used throughout:** the Nucleo's on-board ST-Link provides SWD and a virtual COM port
(`/dev/cu.usbmodem*` on macOS, USART2 at 115200 8N1). Peripheral state was read over SWD with
`STM32_Programmer_CLI -c port=SWD mode=HOTPLUG -r32 <addr> <n>`.

---

## 1. `make flash` failed

| | |
|---|---|
| **Symptom** | The board could not be flashed with `make flash`. |
| **Cause** | The `flash` target called `openocd`, which was not installed. The ST-Link and board were fine. |
| **Diagnosis** | `STM32_Programmer_CLI` (in STM32CubeCLT) connected to the target: STM32F446, 3.26 V, connect-under-reset OK. Only the tool was missing. |
| **Fix** | `make flash` now uses OpenOCD if present and otherwise falls back to STM32CubeProgrammer (`CUBE_PROG` variable). Verified with a full program, verify, reset cycle. |

## 2. Firmware would not compile with Homebrew's toolchain

| | |
|---|---|
| **Symptom** | `fatal error: stdint.h: No such file or directory` on the first real rebuild. |
| **Cause** | Homebrew's `arm-none-eabi-gcc` ships without a C library (newlib). An earlier `make` had appeared to work only because the existing objects were up to date. |
| **Fix** | Use the GNU Arm toolchain bundled with STM32CubeCLT: `export PATH=/opt/ST/STM32CubeCLT_1.22.0/GNU-tools-for-STM32/bin:$PATH` (or `make TOOLCHAIN=.../arm-none-eabi-`). |

## 3. Garbage on the serial port

| | |
|---|---|
| **Symptom** | Random bytes instead of text from the virtual COM port. |
| **Cause** | Host-side, not firmware. macOS resets the serial settings when the port is reopened, so the baud rate was wrong. |
| **Diagnosis** | Firmware check first: HSI 16 MHz gives a USART2 divider of 8.68 for 115200 baud, about 0.6% error, which is fine. |
| **Fix** | Open the port first, then set `stty -f <port> 115200 cs8 -cstopb -parenb raw -echo` while it is open. |

## 4. I2C stuck: `HAL_BUSY` on every read, all inits failing

| | |
|---|---|
| **Symptom** | `MPU6050 Init`, `SSD1306 Init` and `W25Q128 Init` all `HAL_ERROR`; loop reads `HAL_BUSY`. |
| **Cause** | Wiring did not match the firmware. The firmware used I2C1 on **PB6/PB7**, but the Nucleo silkscreen labels `SCL/D15` and `SDA/D14`, which are **PB8/PB9** (and `D10` is PB6). |
| **Diagnosis** | SWD register reads: I2C1 `SR1` showed arbitration-lost, `SR2` showed BUSY, while both lines idled high (so not a short). The photo of the board showed the silkscreen labels. |
| **Fix** | Moved I2C1 to PB8/PB9 (`stm32f4xx_hal_msp.c`) and flash chip-select to PB6 (`w25q128.h`, single definition used by `main.c`). Updated `firmware.ioc` to match. |
| **Note** | This diverges from the Revision 1 PCB, which routes I2C to PB6/PB7 and CS to PA4. See the README pin map. |

## 5. OLED never responded

| | |
|---|---|
| **Symptom** | `SSD1306 Init: HAL_ERROR` and `OLED Clear: HAL_ERROR` even with the bus healthy and the MPU-6050 working. |
| **Cause** | The OLED module answers at I2C address **0x3D**; the firmware used **0x3C**. Error code was `0x4` (acknowledge failure, nobody answered). |
| **Diagnosis** | A throwaway firmware build scanned addresses 1 to 127 and printed the ones that ACK: `0x3D` (OLED), later `0x3D` and `0x68` (MPU-6050) together. |
| **Fix** | `SSD1306_ADDR` set to `0x3D`. Some modules have a jumper or pad for 0x3C/0x3D. |

## 6. SPI flash returned no data

| | |
|---|---|
| **Symptom** | `W25Q128 Init: HAL_ERROR`. |
| **Cause** | Wiring. The chip was not answering: no valid ID came back on MISO. |
| **Diagnosis** | A throwaway build sent the JEDEC command (`0x9F`) and printed raw bytes. `00 00 00` with no pull-up, then `FF FF FF` with the internal pull-up on PA6 (MISO). That means MISO was floating, not shorted, so the chip was not driving it. |
| **Fix** | Corrected the flash wiring: CS to D10 (PB6), SCK D13, MISO D12, MOSI D11, 3.3 V and GND (`/WP` and `/HOLD` high on a bare chip). A verification build then ran erase, write and readback repeatedly with a changing pattern and every pass matched. |

## 7. I2C BUSY returning after debugger resets

| | |
|---|---|
| **Symptom** | `HAL_BUSY` and OLED errors right after a reset, sometimes persisting; one snapshot showed SDA (PB9) low with SCL high and `SR2` BUSY. |
| **Cause** | A slave was left holding SDA low mid-byte after the MCU was reset mid-transfer (a known STM32F4 I2C behavior). The peripheral latches BUSY until the bus is released. |
| **Outcome** | It cleared once the wiring settled, and three consecutive resets ran clean with no errors. |
| **Not done** | A startup bus-recovery routine (clock SCL up to 9 times, send STOP, reset the I2C peripheral) has **not** been added. If a cold start ever sticks on `HAL_BUSY`, that is the fix. |

---

## Result

IMU readings, OLED output and flash erase/write/readback all worked on the Nucleo across repeated
resets. **Not yet tested:** a USB power-cycle cold start and a long-run logging soak.

## Diagnostic techniques worth reusing

- **Read peripheral registers over SWD** instead of guessing: I2C `SR1`/`SR2` and GPIO `IDR` separate a
  stuck bus from a wiring fault.
- **Check the handle's `ErrorCode`** (`hi2c1` in RAM): `0x4` = NACK, `0x2` = arbitration lost.
- **Scan the I2C bus** to find real addresses instead of trusting datasheet defaults.
- **Read the raw JEDEC ID** and toggle MISO's pull-up to tell "floating", "stuck low" and "wrong chip"
  apart.
- **Run throwaway diagnostics from a scratch copy** of the firmware so the project tree stays clean.
