# STM32 Multi-Protocol IMU Data Logger

A custom two-layer STM32F446 PCB and firmware architecture for a multi-protocol IMU data logger —
designed to sample an IMU over I²C, log to SPI flash, drive an OLED, and stream telemetry through a
USB-UART bridge. The board was designed from first principles in Altium and taken through schematic,
layout, DRC, and a full manufacturing (Gerber/BOM/CPL) review.

> **Project status — hardware-design and firmware prototype.** Revision 1 of the PCB is
> design-complete, with manufacturing outputs prepared and reviewed for JLCPCB. The firmware
> cross-compiles successfully for the STM32F446, and permanent host-side mocked tests validate the
> W25Q128 driver's success, retry, timeout, error, chip-select, and three-byte JEDEC-ID paths. The
> CubeMX `.ioc` configuration is committed for reproducibility. No physical hardware validation has
> been performed: live IMU readings, OLED output, UART output, flash write/readback, and electrical
> measurements remain pending until hardware is available. Treat this as a PCB + firmware-
> architecture prototype, not a fully validated data logger — see
> [Known limitations](#known-limitations--revision-2).

The point of the project is to demonstrate the electrical-level work a breakout module hides —
component selection, bus loading, pull-up sizing, decoupling, power, PCB layout, and design-rule
verification — not just firmware running on a dev board.

## Board preview

![Altium 3D render of the Revision 1 board, top side](hardware/exports/pcb-top.png)

*Altium 3D render — top side, Revision 1.*

<!-- TODO after Altium export: hardware/exports/pcb-bottom.png + a clean schematic-only PDF -->
<!-- TODO after fabrication: assembled-board photo + a 20–40s demo GIF (IMU motion -> live OLED
     values -> UART telemetry in a terminal -> logged samples read back from flash) -->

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
    MCU <-->|"I2C1 (PB6/PB7)"| MPU
    MCU <-->|"I2C1 (shared bus)"| OLED
    MCU <-->|"SPI1 (PA4-PA7)"| FLASH
```

- **I2C1** — the MCU reads the MPU-6050 IMU and drives the SSD1306 OLED: two devices sharing one bus
  (bus loading, shared pull-ups, address arbitration).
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
- **Manufacturing:** JLCPCB SMT assembly (parts chosen JLCPCB-Basic where possible). The reviewed
  Revision 1 release lives in [`hardware/manufacturing/rev1/`](hardware/manufacturing/rev1).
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
automatic sector-erase wraparound → paced at 10 Hz via `HAL_Delay`. Every peripheral call checks its
HAL status and reports failures over UART.

The firmware cross-compiles cleanly for the STM32F446. Host-side mocked tests exercise the W25Q128
driver's success and failure behavior without hardware. Physical bring-up is still required to
validate live I²C data, OLED rendering, UART output, SPI flash operation, and electrical timing (see
[Known limitations](#known-limitations--revision-2)).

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
make TOOLCHAIN=/path/to/arm-none-eabi-  # cross-compile; outputs under build/ (gitignored)
make test                               # compile and run host-side W25Q128 mocks
```

The committed `firmware/firmware.ioc` records the STM32F446 pin, clock, and peripheral configuration.
SPI1 uses PA5/PA6/PA7 for SCK/MISO/MOSI; PA4 remains a GPIO output for software-controlled flash
chip-select and starts high (deselected).

**Hardware:** open `hardware/altium/IMU sensor node hardware.PrjPcb` in Altium Designer. Manufacturing
outputs are regenerated from the project's OutJob (`IMU sensor node hardware.OutJob`); the reviewed
Revision 1 set is committed under `hardware/manufacturing/rev1/`.

## Verification results

- **Design verification (done):** schematic ERC clean; PCB DRC clean (with ShortCircuit and
  Board-Outline-clearance rules enabled); schematic-to-PCB comparison reviewed; JLCPCB matched all
  assembled BOM line items and previewed placement.
- **Firmware verification (host-side):** the STM32 firmware cross-compiles cleanly; `make test` builds
  and runs 16 mocked W25Q128 behavioral cases covering success, retries, timeout/error propagation,
  chip-select release, read/write/erase, and the complete `EF 40 18` JEDEC ID.
- **Hardware verification (pending):** power-rail, short-circuit, SWD, USB-UART, I²C, SPI, and
  firmware bring-up will be recorded after fabrication — planned under `docs/verification/` (logic-
  analyzer captures, measured I²C rise time vs. the calculated limit, SPI mode/clock, flash
  read/write/erase, power-rail measurements).

## Known limitations & Revision 2

**Hardware:** not yet fabricated, assembled, or electrically tested. The MPU-6050 is obsolete
(retained for Rev 1 because it's still JLCPCB-stocked) — migrate to a current IMU in Rev 2. The
1×5 SWD header (J1) is excluded from PCBA and hand-soldered. Silkscreen designators are still being
normalized (some unconventional refs — `S`/`M`/`B`/`C` — and `U?` placeholders remain, visible in the
top render) and will be cleaned up before fabrication.

**Firmware (open items before it can be called validated):**
- Physical execution is not yet validated. Live IMU reads, OLED rendering, UART output, and flash
  write/readback remain to be exercised with the modules wired to a target board.
- `SystemClock_Config()` currently runs the core from the **16 MHz HSI with no PLL**, not the 180 MHz
  the dev log mentions; the PLL config needs to be added.

**Documentation & exports:**
- [`hardware/exports/schematic.pdf`](hardware/exports/schematic.pdf) is a **draft/reference** export,
  not a polished package: page 2 is clipped, title blocks are incomplete, and the PCB page is small
  with excess whitespace. A clean schematic-only PDF export is pending (requires Altium).
- The top-side 3D render (`pcb-top.png`) is included; the **bottom-side** render is not yet exported.
- The `hardware/altium/*.OutJob` uses absolute Windows paths; its source/output paths must be
  reassigned in Altium after cloning (see [`hardware/README.md`](hardware/README.md)).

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

MIT — see [`LICENSE`](LICENSE). Covers the authored firmware drivers and hardware design.
STM32 HAL/CMSIS retain their original STMicroelectronics licenses.

## Changelog

### 2026-07-25 — SPI hardening and reproducible host tests

- Corrected the PA4 conflict by keeping flash chip-select as a GPIO output with software NSS.
- Added bounded retry and exact HAL status propagation to the W25Q128 driver.
- Validated the complete three-byte JEDEC ID (`EF 40 18`).
- Committed `firmware.ioc` and a permanent 16-case mocked test harness runnable with `make test`.
- Added readable UART status reporting for `HAL_ERROR`, `HAL_BUSY`, and `HAL_TIMEOUT`.

### 2026-07-24 — Firmware cross-build

Built the firmware cleanly for the STM32F446 with the GNU ARM toolchain. Physical execution and
peripheral success paths remain unverified until hardware is available.

### 2026-07-23 — Firmware: end-to-end data-logging loop

Implemented the main application loop in `main.c`: reads MPU-6050 accel + gyro over I²C, renders both
lines on the SSD1306 (added an `SSD1306_SetCursor` helper for multi-line output), streams the values
over UART, and logs a 12-byte record per sample to the W25Q128 — with 16-byte page alignment and
automatic sector-erase wraparound (with the erase status checked before the write pointer resets).
Every peripheral call is status-checked with UART fault reporting; loop paced at 10 Hz. The firmware
has since been cross-compiled successfully, but has not been hardware-tested.

### 2026-07-21 — Revision 1 manufacturing-ready

- Altium design finalized: ERC/DRC clean, Gerbers (corrected key-shaped outline), drill, BOM, and CPL
  generated and reviewed in JLCPCB; placement previewed. Board ≈ 46.1 × 55.37 mm, 2-layer, ENIG.
- MPU-6050 exposed-pad footprint corrected (no paste/routing/vias beneath the die pad; continuous
  bottom GND plane kept for shielding).
- Power/UART path finalized: single USB-C, CH340C USB-UART bridge on USART2 (3.3 V, no level shift),
  AMS1117-3.3 LDO. HSE crystal made optional.
- I²C pull-ups set to 2.2 kΩ (`C25879`, JLCPCB Basic).
- JLCPCB quote $185.35; order deferred for budget. J1 excluded from PCBA (hand-soldered).
- Repository: imported the Altium project and published the reviewed Rev 1 manufacturing release
  under `hardware/`.

### 2026-07-08 — Pre-Altium design phase

Worked through every schematic decision from first principles before entering Altium — I²C trace
width, bus capacitance vs. the 400 pF ceiling, pull-up sizing, W25Q128 SPI mode, and the STM32
crystal/reset/boot/decoupling support circuitry. (The 1.5 kΩ pull-up chosen here was later revised to
2.2 kΩ for JLCPCB Basic-tier sourcing.)

### 2026-04-30 – 2026-06-30 — Firmware drivers

MPU-6050 (I²C), SSD1306 (I²C), and W25Q128 (SPI) drivers written for the STM32F446; Makefile build
system; peripheral init and error reporting in `main.c`. See `DEVLOG.md` for the detailed per-commit
history.
