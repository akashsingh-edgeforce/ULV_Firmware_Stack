# ULV Firmware Stack

Modular firmware + desktop configurator for the ULV differential-drive rover
(ESP32, manual + autonomous control).

This repository is a clean, modular rework of the proven single-file firmware in
`../ESP_32_older_Code/`. The working logic is preserved — it is split into
responsibility-based modules and prepared for runtime (NVS) configuration.

## Repository layout

```
ULV_Firmware_Stack/
├── firmware/            # Main controller ESP32 (PlatformIO, Arduino framework)
│   ├── include/         # Shared headers: config.h, board_*.h, types.h
│   ├── src/
│   │   ├── main.cpp     # setup()/loop() orchestrator only
│   │   ├── manual/      # CRSF / RC input (manual mode)
│   │   ├── autonomous/  # Jetson AGX serial input + watchdog (auto mode)
│   │   ├── mixer/       # Differential-drive mixer (shared by both modes)
│   │   ├── motors/      # MCP4922 DAC + direction/brake relays
│   │   ├── safety/      # Arm / dead-man / fail-safe gate
│   │   ├── telemetry/   # $ODM / $STS senders to AGX
│   │   ├── encoders/    # I2C master read from encoder ESP32
│   │   └── config_store/# NVS load/save + SET/SAVE/PING serial protocol
│   └── test/
│
├── encoder_firmware/    # Separate encoder ESP32 (I2C slave @ 0x10)
│
├── configurator/        # Python/Tkinter desktop app (flash + configure over USB)
│
└── docs/                # ARCHITECTURE.md, PINMAP.md, SERIAL_PROTOCOL.md
```

## Hardware / build

- **Board:** ESP32 DevKit (`esp32dev`) now; ESP32-S3 planned (per-board pin maps).
- **Framework:** Arduino + PlatformIO. Runtime config via the `Preferences` (NVS) library.

```bash
cd firmware
pio run -e devkit              # build main controller
pio run -e devkit -t upload    # flash
pio device monitor -b 115200   # serial monitor
```

## Status

Phase A (modular refactor) and Phase B (multi-configuration firmware + desktop
configurator) are **done and hardware-verified**. A portable, one-click install
package runs the configurator on any Linux laptop (desktop icon + toolchain-free
flashing), tested on a second machine. Next up is B3 on-hardware calibration with
the RadioMaster Zorro (ELRS).

➡️ **See [`PROJECT_STATUS.md`](PROJECT_STATUS.md) for the full resume point** —
what's done, what was parked (FlySky), and the future roadmap.

User-facing setup/UI guides live in
[`configurator/docs/`](configurator/docs/) (`SETUP_GUIDE`, `UI_GUIDE`).
