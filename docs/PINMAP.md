# Pin Map — Main Controller

Defined in `firmware/include/board_devkit.h` (and `board_s3.h`). Selected at build
time by `-D BOARD_DEVKIT` / `-D BOARD_S3`.

## ESP32 DevKit (`esp32dev`) — current hardware

| GPIO | Function              | Notes                                   |
|------|-----------------------|-----------------------------------------|
| 16   | CRSF RX (Serial2)     | RP1 TX → ESP32                          |
| 17   | CRSF TX (Serial2)     | Telemetry back to RP1                   |
| 5    | MCP4922 CS (SPI)      | Active LOW                              |
| 18   | MCP4922 SCK (SPI)     |                                         |
| 23   | MCP4922 SDI/MOSI (SPI)| MISO set to -1 (frees GPIO19)           |
| 27   | Left direction relay  |                                         |
| 25   | Right direction relay |                                         |
| 13   | Left brake relay      |                                         |
| 26   | Right brake relay     |                                         |
| 14   | LED relay             |                                         |
| 19   | Buzzer                | Beeps 1s ON/OFF in AUTO mode            |
| 32   | Beacon                | ON when armed                           |
| 21   | I2C SDA               | Encoder ESP32 (slave 0x10)              |
| 22   | I2C SCL               | Encoder ESP32 (slave 0x10)              |
| 4    | AGX Serial1 RX        | ESP32 receives from AGX                 |
| 33   | AGX Serial1 TX        | ESP32 sends $ODM/$STS to AGX            |

> ⚠ GPIO12 is a strapping pin — must be LOW at boot. Verify the relay module
> does not pull it HIGH at power-on.

## ESP32-S3 — PLACEHOLDER

`board_s3.h` currently copies the DevKit numbers so the `s3` env compiles. **These
are not validated for the S3** (different GPIO/strapping). Revalidate every pin
against the S3 board before flashing.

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
