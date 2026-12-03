# Pin Map — Main Controller

Defined in `firmware/include/board_devkit.h` (and `board_s3.h`); board chosen at build
time (`-D BOARD_DEVKIT` / `-D BOARD_S3`). The **output profile** is chosen at runtime
from `cfg.outputMode` — both profiles' pins are defined; `actuators`/`output` pick the
active ones at boot.

## ESP32 DevKit — common pins (both profiles)

| GPIO | Function              |
|------|-----------------------|
| 16   | RC RX (Serial2 — CRSF or SBUS) |
| 17   | CRSF TX (Serial2)     |
| 27   | Left direction relay  |
| 13   | Left brake relay      |
| 14   | LED relay             |
| 19   | Buzzer (AUTO beep)    |
| 32   | Beacon (armed)        |
| 21   | I2C SDA (encoder 0x10)|
| 22   | I2C SCL (encoder 0x10)|
| 4    | AGX Serial1 RX        |
| 33   | AGX Serial1 TX        |

## Output-mode profiles (mode-dependent pins)

| Signal          | EXTERNAL DAC (output_mode 0, default) | INTERNAL DAC (output_mode 1) |
|-----------------|---------------------------------------|------------------------------|
| Left speed      | MCP4922 ch A (SPI)                    | GPIO25 (onboard DAC1)        |
| Right speed     | MCP4922 ch B (SPI)                    | GPIO26 (onboard DAC2)        |
| SPI CS / SCK / MOSI | 5 / 18 / 23 (MISO = -1)          | — (SPI unused, pins freed)   |
| Right dir relay | 25                                    | 5  (freed CS)                |
| Right brake     | 26                                    | 18 (freed SCK)               |
| Steering servo (Ackermann) | 2 *(tentative — strapping; verify)* | 23 (freed MOSI) |

CAN (output_mode 2) is a stub — no pins driven yet.

> ⚠ Strapping pins: GPIO12 must be LOW at boot; GPIO2/15 are also strapping. The servo
> pin in external-DAC mode (GPIO2) is only driven in Ackermann mode; the default config
> (skid) never touches it.

## ESP32-S3 — PLACEHOLDER

`board_s3.h` copies the DevKit numbers so the `s3` env compiles. **Not validated for the
S3** (different GPIO/strapping; the S3 has no onboard DAC, so internal-DAC mode is
unsupported there). Revalidate before flashing an S3.

## Encoder ESP32 (separate device — `encoder_firmware/`)

| GPIO | Function                    |
|------|-----------------------------|
| 34   | Left encoder A (white)      |
| 35   | Left encoder B (green)      |
| 27   | Right encoder A (white)     |
| 19   | Right encoder B (green)     |
| 21   | I2C SDA (to main ESP32)     |
| 22   | I2C SCL (to main ESP32)     |

Encoder: 600 PPR × 4 (quadrature) = 2400 counts/rev. I2C slave @ 0x10, 400 kHz.
SDA/SCL have 4.7kΩ pull-ups to 3.3V; GND shared between both ESP32s.
