# STM32 Multi-Protocol IMU Data Logger

**Repository:** [github.com/Ayra125/STM32-Multi-Protocol-IMU-Data-Logger](https://github.com/Ayra125/STM32-Multi-Protocol-IMU-Data-Logger)

A custom two-layer STM32F446 PCB and firmware architecture for a multi-protocol IMU data logger —
designed to sample an IMU over I²C, log to SPI flash, drive an OLED, and stream telemetry through a
USB-UART bridge. The board was designed from first principles in Altium and taken through schematic,
layout, DRC, and a full manufacturing (Gerber/BOM/CPL) review.

> **Project status — PCB design reviewed; firmware verified on a Nucleo-F446RE.** The custom two-layer PCB
> passed ERC/DRC review, and Gerber, drill, BOM, and placement outputs were generated and reviewed for
> JLCPCB. The integrated firmware builds cleanly and implements MPU-6050 acquisition, SSD1306 output,
> W25Q128 flash logging, and USART2 telemetry. The flash driver checks the complete three-byte JEDEC
> ID, propagates HAL error statuses, safely releases chip-select on failures, and passes permanent
> mocked fault-path tests. The CubeMX `.ioc` is committed for reproducibility. On a Nucleo-F446RE with
> breakout modules the MPU-6050, SSD1306 OLED, and W25Q128 flash have been verified live (see the
> pin-map note below). The custom PCB is a reviewed manufacturing release; it has not been fabricated
> or electrically tested.

<p align="center">
  <img src="docs/images/bench-setup-2.jpg" alt="NUCLEO-F446RE on a breadboard with the W25Q128 flash breakout, an IMU breakout, and the SSD1306 OLED lit" width="420">
</p>

*The Nucleo-F446RE bring-up setup: W25Q128 SPI flash breakout on the breadboard, the IMU breakout and the SSD1306
OLED connected over I²C. This is the Nucleo setup, not the custom PCB. More photos, a short video, and a UART
log are in [Evidence](#evidence).*

## Results at a glance

| Result | Evidence | Status |
|---|---|---|
| Firmware cross-build | `make` with the STM32CubeCLT GNU Arm toolchain | Zero warnings |
| Flash driver tests | `make test`, host-side mocked SPI | 16 cases pass |
| Flash identification | Full three-byte JEDEC ID check (`EF 40 18`) | Implemented; flash init succeeds on the Nucleo |
| MPU-6050 readings, SSD1306 output | Nucleo-F446RE with breakout modules | Verified live across repeated resets |
| W25Q128 erase, write, readback | Nucleo-F446RE with a bare chip | Repeated passes with a changing pattern all matched |
| Custom PCB | Altium ERC/DRC, Gerber/drill/BOM/CPL review | Reviewed release only, not fabricated or tested |
| Long-run logging soak, USB power-cycle cold start | none | Not yet performed |

The [Known limits](#known-limits) section lists what these results do not cover.

The point of the project is to demonstrate the electrical-level work a breakout module hides —
component selection, bus loading, pull-up sizing, decoupling, power, PCB layout, and design-rule
verification — not just firmware running on a dev board.

## Highlights

- Designed a custom two-layer STM32F446 board in Altium and prepared a reviewed Gerber, drill, BOM,
  and component-placement manufacturing release.
- Implemented datasheet-derived MPU-6050, SSD1306, and W25Q128 device drivers in C using STM32 HAL,
  then integrated sensor acquisition, display output, flash logging, and UART telemetry.
- Brought the firmware up on a Nucleo-F446RE with MPU-6050, SSD1306, and W25Q128 breakouts, using
  SWD register reads, an I²C address scan, and raw JEDEC reads with MISO pull-up toggling to isolate
  pin-map, address, wiring, and bus-lockup faults
  ([bring-up write-up](docs/nucleo-bringup-troubleshooting.md)).
- Hardened the flash driver with complete JEDEC identification, exact HAL error propagation, safe
  chip-select recovery, and 16 passing host-side behavioral and fault-injection tests.
- Committed the CubeMX configuration and reproducible firmware/test build commands.

## Board preview

![Altium 3D render of the Revision 1 board, top side](hardware/exports/pcb-top.png)

*Altium 3D render — top side, Revision 1.*

## System architecture

```mermaid
graph LR
    USBC["USB-C<br/>(TYPE-C-31-M-12)"]
    LDO["AMS1117-3.3<br/>LDO"]
    CH340C["CH340C<br/>USB-UART bridge"]
    MCU["STM32F446RET6<br/>(LQFP-64)"]
    MPU["MPU-6050<br/>IMU"]
    OLED["SSD1306<br/>OLED (external)"]
    FLASH["W25Q128<br/>SPI flash"]

    USBC -->|"5 V"| LDO
    LDO -->|"3.3 V"| MCU
    USBC <-->|"USB D+/D-"| CH340C
    CH340C <-->|"USART2 (PA2/PA3)"| MCU
    MCU <-->|"I2C1 (PCB: PB6/PB7, Nucleo build: PB8/PB9)"| MPU
    MCU <-->|"I2C1 (shared bus)"| OLED
    MCU <-->|"SPI1 (SCK/MISO/MOSI PA5-PA7; CS PA4 on PCB, PB6 on Nucleo build)"| FLASH
```

- **I2C1** — the MCU reads the MPU-6050 IMU and drives the SSD1306 OLED: two devices sharing one bus
  (device addressing, shared pull-ups, and shared-bus loading).
- **SPI1** — the MCU logs data to the W25Q128 flash: a different bus with a different electrical
  model (push-pull vs. I²C's open-drain).
- **USART2** — debug/telemetry to a host terminal, carried over USB-C via the CH340C bridge. USB is
  transport only (like an FTDI cable); USART2 stays the demonstrated protocol.

## What I personally designed

**Original design work (mine):**
- Full schematic (STM32 support/reset/boot, power tree, USB-C + CH340C, three-peripheral bus design).
- PCB layout, routing, ground pour, and design-rule setup for JLCPCB 2-layer manufacturing.
- All three peripheral drivers (`mpu6050`, `ssd1306`, `w25q128`) and the application data-logging loop in C.
- The engineering calculations below (pull-up sizing, bus capacitance, decoupling, LDO dissipation).

**CAD models — hand-built:** the USB-C receptacle symbol + footprint were drawn by hand, because no
usable vendor model existed for that part.

**CAD models — imported and then validated/adapted:** the CH340C and some capacitor models were
pulled in via EasyEDA/LCSC and then checked and adjusted for this design (pin mapping, land pattern,
parameters) rather than authored from scratch.

**Generated / vendor-provided (not my work):** STM32 HAL and CMSIS, and the CubeMX-generated
peripheral init / MSP boilerplate under `firmware/Core/` and `firmware/Drivers/`.

## Hardware specifications

| Function | Part | Bus / Role |
|---|---|---|
| MCU | STM32F446RET6 (LQFP-64) | — |
| IMU | MPU-6050 (QFN-24) | **I2C1** |
| OLED display | SSD1306 (external module, not on PCBA) | **I2C1** (shared bus) |
| Flash | W25Q128 (SOIC-8) | **SPI1** |
| USB-UART bridge | CH340C (SOP-16) | **USART2** telemetry to host |
| Connector | Single USB-C (TYPE-C-31-M-12) | Power-in + UART transport |
| Regulator | AMS1117-3.3 (SOT-223) | 5 V → 3.3 V |

- **Board:** 2-layer FR-4, 1.6 mm, 1 oz copper, ENIG finish, ≈ 46.1 mm × 55.37 mm.
- **Manufacturing target:** JLCPCB SMT assembly (parts chosen JLCPCB-Basic where possible). The
  reviewed Revision 1 release lives in
  [`hardware/manufacturing/rev1/`](hardware/manufacturing/rev1).
- The firmware targets the STM32F446RET6 used on the custom board.

## Firmware architecture & data flow

Bare-metal STM32 HAL, no RTOS. Each peripheral is an independent driver module:

| Module | File | Bus |
|---|---|---|
| MPU-6050 IMU | `firmware/Peripherals/i2c/mpu6050.{c,h}` | I2C1 |
| SSD1306 OLED | `firmware/Peripherals/i2c/ssd1306.{c,h}` | I2C1 |
| W25Q128 flash | `firmware/Peripherals/spi/w25q128.{c,h}` | SPI1 |

`main()` configures the clock and peripherals, initializes each device, and reports failures over
UART with the exact HAL status (`HAL_ERROR`, `HAL_BUSY`, or `HAL_TIMEOUT`) before entering its loop.

**End-to-end data path:** each loop pass reads the MPU-6050 accelerometer and gyroscope over I²C →
renders both on the SSD1306 OLED → streams the same values as text over UART → appends a 12-byte record
(six `int16_t` axes) to the W25Q128 flash, with 16-byte alignment (so no page-boundary straddle) and
automatic sector-erase wraparound → paced by a `HAL_Delay(100)` (nominally 10 Hz; the real loop
rate was not measured). Every peripheral call checks its HAL status and reports failures over UART.

The firmware cross-compiles cleanly for the STM32F446. Host-side mocked tests exercise the W25Q128
driver's success and failure behavior without hardware. The current revision was brought up on a
Nucleo-F446RE with MPU-6050, SSD1306, and W25Q128 breakouts, and live IMU readings, OLED output, and
flash erase/write/readback worked across repeated resets. Electrical timing has not been measured,
and the custom PCB has not been brought up.

## Engineering calculations & trade-offs

A few of the decisions reasoned from datasheets/first principles rather than copied from a reference
design (full derivations in the design notes):

- **I²C pull-ups (R1/R2):** from UM10204, `Rp(max) = tr / (0.8473 · Cb)` and
  `Rp(min) = (VDD − VOL) / IOL` give a valid window of **≈ 967 Ω – 17.6 kΩ**. Chose **2.2 kΩ** — well
  inside the window and available as a JLCPCB **Basic** 0402 part (`C25879`).
- **Bus capacitance:** device pin capacitance (~10 pF each) + trace capacitance (~0.11 pF, negligible)
  ≈ 20 pF, only ~5 % of the 400 pF Fast-mode budget — ample rise-time margin on the shared bus.
- **Decoupling:** values taken directly from each datasheet (STM32 per-pin 100 nF + 4.7 µF bulk +
  VCAP; MPU-6050 REGOUT/VDD/VLOGIC/CPOUT; flash 100 nF).
- **Power:** AMS1117-3.3 LDO with a 4.7 µF ceramic input cap (C17) and a 22 µF tantalum output cap
  (C18, matching the datasheet's output-stability recommendation); worst-case ≈ 0.5 W on SOT-223 —
  fine with modest copper pour, no heatsink.
- **USB transport:** chose a discrete **CH340C** USB-UART bridge over native STM32 USB, so USART2
  stays the demonstrated protocol (no USB device stack) and the HSE crystal becomes optional. A
  single **USB-C** connector handles both power and UART; the earlier dual-port VBUS ORing scheme was
  dropped as unnecessary.

## Build & reproduce

**Firmware:**
```bash
cd firmware
make       # cross-compile; outputs under build/ (gitignored)
make test  # compile and run host-side W25Q128 mocks
```

`make flash` programs the board over the on-board ST-Link. It uses OpenOCD if installed and otherwise
falls back to STM32CubeProgrammer (`CUBE_PROG`, defaulting to the STM32CubeCLT install path).

`make` expects `arm-none-eabi-gcc` on `PATH`. Alternatively, pass an installed toolchain prefix, for
example `make TOOLCHAIN=/opt/ST/STM32CubeCLT_1.22.0/GNU-tools-for-STM32/bin/arm-none-eabi-`.

The committed `firmware/firmware.ioc` records the STM32F446 pin, clock, and peripheral configuration.
SPI1 uses PA5/PA6/PA7 for SCK/MISO/MOSI; flash chip-select is a GPIO output (software NSS) that
starts high (deselected).

**Pin map — the firmware follows the Nucleo silkscreen, not the PCB:**

| Signal | Nucleo build (current firmware) | Custom PCB (Revision 1 schematic) |
|---|---|---|
| I2C1 SCL | PB8 (`SCL/D15`) | PB6 |
| I2C1 SDA | PB9 (`SDA/D14`) | PB7 |
| Flash CS | PB6 (`D10`) | PA4 |
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 (`D13` / `D12` / `D11`) | same |
| USART2 TX / RX | PA2 / PA3 | same |

The firmware currently targets the Nucleo, so it does **not** match the Revision 1 PCB routing. Bringing
up the PCB requires either remapping I2C1/CS in `firmware/Core/Src/stm32f4xx_hal_msp.c` and
`firmware/Peripherals/spi/w25q128.h` (and `firmware.ioc`), or a PCB respin. The OLED module on the
Nucleo bench answers at I2C address `0x3D` (`SSD1306_ADDR`); other modules may use `0x3C`.

Problems hit during bring-up and their fixes are written up in
[`docs/nucleo-bringup-troubleshooting.md`](docs/nucleo-bringup-troubleshooting.md).

**Hardware:** open `hardware/altium/IMU sensor node hardware.PrjPcb` in Altium Designer. Manufacturing
outputs are regenerated from the project's OutJob (`IMU sensor node hardware.OutJob`); the reviewed
Revision 1 set is committed under `hardware/manufacturing/rev1/`.

## Verification status

| Area | Status |
|---|---|
| PCB ERC/DRC and manufacturing review | **Passed** |
| Firmware cross-build | **Passed**, zero warnings |
| CubeMX configuration | **Committed and reproducible** |
| Software-NSS flash chip-select | **Fixed** |
| Full three-byte JEDEC verification | **Implemented** (`EF 40 18`) |
| Mocked SPI behavioral/failure tests | **Passed** — 16 cases |
| Readable UART HAL error reporting | **Implemented** |
| Nucleo main-loop/UART/error-path execution | **Confirmed** (earlier revision first, then the current one) |
| Current-revision IMU/OLED/flash operation (Nucleo + breakouts) | **Verified live** — IMU readings, OLED display, flash erase/write/readback |
| Full logging loop soak test and cold-start (USB power-cycle) check | **Not yet performed** |
| Custom PCB fabrication and bring-up | **Not yet performed** |

The current firmware uses the internal **16 MHz HSI** clock, which is sufficient for the configured
100 kHz I²C, 8 Mbit/s SPI, and 115200-baud UART interfaces.

Remaining physical verification includes power-rail and short-circuit checks on the custom board, its
SWD and CH340C USB-UART paths, logic-analyzer captures, measured I²C rise time, power measurements,
the logging soak, and the cold-start check. The MPU-6050 is obsolete and is a candidate for replacement in a future revision.
The current schematic PDF is a draft/reference export, and a bottom-side board render is still pending.

## Evidence

The bench photos, the short video, and the UART log excerpt below are real captures of the Nucleo setup. The
logic-analyzer row is a placeholder for material I still need to capture, and will be linked here once the file
exists in the repository.

| Evidence | What it shows | Status |
|---|---|---|
| Bench photos | Nucleo-F446RE wired to the IMU, SSD1306, and W25Q128 breakouts | Added below |
| Short video | The running setup with the OLED lit while the sensor board is handled (30 s, no audio) | Added below (recorded 2026-10-08) |
| UART log excerpt | Real USART2 output from the Nucleo, including the init messages | Added below (captured 2026-10-08) |
| Logic-analyzer capture | I²C and SPI transactions on the bench setup | Placeholder, not added |

### Bench photos

<p>
  <img src="docs/images/bench-setup-1.jpg" alt="Bench setup, photo 1" width="320">
  <img src="docs/images/bench-setup-2.jpg" alt="Bench setup, photo 2" width="320">
</p>

NUCLEO-F446RE (MB1136) powered over USB, with the W25Q128 SPI flash breakout on the breadboard and the SSD1306
OLED and IMU breakout connected over I²C. The OLED text is not legible at this size; the values are in the UART
log below. This is the Nucleo breadboard setup, not the custom PCB.

### Short video

[![Short video of the running setup](docs/images/demo-thumbnail.jpg)](docs/media/demo-2026-10-08.mp4)

[Watch the 30-second clip](docs/media/demo-2026-10-08.mp4) (2.3 MB, no audio). It shows the same setup running
with the OLED lit while the sensor board is handled. It does not by itself show the sensor values changing; the
UART log below has the readings.

### UART log excerpt (2026-10-08)

Captured from the Nucleo's virtual COM port (USART2, 115200 8N1) right after a reset. This is the Nucleo
breadboard setup (MPU-6050, SSD1306, W25Q128), not the custom PCB. The build is commit `3c982d7`.

```text
Flash self-test OK: erased to 0xFF, wrote 64 bytes, readback matched
All peripherals initialized
MPU6050 Read Accel: Ax:15624 Ay:-276, Az:3736
MPU6050 Read Gyro: Gx:-281 Gy:245, Gz:-425
MPU6050 Read Accel: Ax:15388 Ay:16, Az:3064
MPU6050 Read Gyro: Gx:-652 Gy:-213, Gz:-150
MPU6050 Read Accel: Ax:15528 Ay:-144, Az:3684
MPU6050 Read Gyro: Gx:-350 Gy:168, Gz:-387
```

- Full capture (46 sensor lines over a capture window of about 6 seconds after the reset): [`docs/logs/uart-2026-10-08.txt`](docs/logs/uart-2026-10-08.txt).
- The self-test runs once at boot. It erases sector 1 (`0x001000`), confirms every byte reads `0xFF`, writes
  a 64-byte pattern, reads it back, and compares. `All peripherals initialized` prints only if the MPU-6050,
  SSD1306, and W25Q128 initialized and the initial flash erase and the self-test all passed.
- The accelerometer and gyro values are raw sensor counts, not converted to g or degrees per second.
- This excerpt does not show the logger's own flash writes being read back. The main loop reports flash
  write errors only. The sampling rate is not measured (see Known limits).

## Debugging stories

Four of the faults found during Nucleo bring-up, in short. The symptom, diagnosis, and fix for these
and the others are in [`docs/nucleo-bringup-troubleshooting.md`](docs/nucleo-bringup-troubleshooting.md).

1. **I²C stuck at `HAL_BUSY`.** All three device inits failed. SWD reads of the I2C1 status registers
   showed arbitration lost and BUSY while both lines idled high, which ruled out a short. The board
   photo showed the silkscreen `SCL/D15` and `SDA/D14` are PB8/PB9, not the PB6/PB7 the firmware used.
   I moved I2C1 and the flash chip-select to match the Nucleo, which is why the firmware pin map now
   differs from the PCB.
2. **OLED never answered.** The bus was healthy and the MPU-6050 worked, but the OLED returned error
   `0x4` (acknowledge failure). A throwaway build scanned addresses 1 to 127 and found the module at
   `0x3D`, not the `0x3C` the firmware assumed.
3. **SPI flash returned no ID.** A throwaway build sent the JEDEC command `0x9F` and printed the raw
   bytes: `00 00 00` with no pull-up, `FF FF FF` with the PA6 (MISO) internal pull-up on. That showed
   MISO was floating rather than shorted, so the chip was not driving it. Correcting the wiring fixed
   it, and repeated erase, write, and readback passes then matched.
4. **I²C BUSY after debugger resets.** One snapshot showed SDA low with SCL high and BUSY set, which
   fits a slave holding SDA after a mid-transfer reset. It cleared after the wiring settled and three
   consecutive resets ran clean. A startup bus-recovery routine has not been added.

## Known limits

- **No soak test.** The logging loop has not been run for a long period.
- **No cold-start test.** A USB power-cycle start has not been checked.
- **"10 Hz" is nominal.** The loop ends with `HAL_Delay(100)`, but the I²C, OLED, and flash work in each
  pass adds time, and the actual rate has not been measured.
- **Logging reuses one flash sector.** Records go into sector 0 (4096 bytes, 16 bytes per record, so 256
  records). The sector is erased at every boot and again when it fills, so earlier samples are
  overwritten and nothing is kept across a reset.
- **No I²C bus recovery at startup.** If a cold start ever sticks on `HAL_BUSY`, the 9-clock recovery
  routine would be the fix.
- **Nucleo telemetry used the ST-Link virtual COM port.** The CH340C USB-UART path on the custom
  board has not been exercised.
- **The firmware targets the Nucleo pin map,** not the Revision 1 PCB routing (see the pin map above).
- **The custom PCB has not been fabricated or tested.**

## Repository structure

```
firmware/
├── Core/             # CubeMX-generated HAL core (main, clock, MSP, startup)
├── Drivers/          # STM32 HAL & CMSIS
├── Peripherals/      # Authored drivers — i2c/ (MPU6050, SSD1306), spi/ (W25Q128)
├── tests/            # Host-side mocked W25Q128 behavioral tests
├── firmware.ioc      # Reproducible CubeMX pin/clock/peripheral configuration
└── Makefile
hardware/
├── altium/           # Altium source design (.PrjPcb, .SchDoc, .PcbDoc, .BomDoc, .OutJob, libraries/)
├── manufacturing/
│   └── rev1/         # Reviewed release: gerbers.zip, bom.xlsx, cpl.xlsx
└── exports/          # pcb-top.png (3D render), schematic.pdf (draft); bottom render TODO
docs/
├── datasheets/       # MPU6050, SSD1306, W25Q128, STM32F446RE
└── wiring/
```

## License

Original software is covered by [MIT + NO CLAUDE (MITNC-1.0)](LICENSE).
The original hardware design remains under the [MIT license](hardware/LICENSE).
STM32 HAL/CMSIS retain their original STMicroelectronics licenses.

Detailed development history is maintained in [`DEVLOG.md`](DEVLOG.md).
