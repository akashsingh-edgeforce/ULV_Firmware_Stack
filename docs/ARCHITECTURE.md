# Architecture

Differential-drive rover controlled by an ESP32. Two operating modes share one
motor-control pipeline — only the input source changes.

```
MANUAL:  RadioMaster Pocket → ELRS → RP1 → CRSF (Serial2) → ESP32 → MCP4922 → KLE motors
AUTO:    Jetson AGX (ROS2) → bridge → Serial1 ($CMD) ──────→ ESP32 → MCP4922 → KLE motors
```

CH5 selects the source at runtime. Everything downstream — mix, DAC, relays,
brakes, safety — is identical for both modes.

## Module responsibilities (firmware/src/)

| Module        | Responsibility |
|---------------|----------------|
| `manual`      | CRSF instance + RC link; sticks → throttle/yaw; NORMAL ramp + PAYLOAD sub-mode latch |
| `autonomous`  | AGX `$CMD` parse on Serial1; 500 ms watchdog; exposes throttle/yaw/alive |
| `safety`      | `canMove()` gate: armed AND (AUTO: agxAlive \| MANUAL: dead-man) |
| `mixer`       | throttle/yaw → per-wheel DAC + direction + brakes + drive label; NORMAL power cap |
| `motors`      | MCP4922 DAC (SPI), direction/brake/LED relays, beacon, buzzer; safe-state init |
| `encoders`    | I2C master poll of encoder ESP32 (slave 0x10) |
| `telemetry`   | `$ODM` / `$STS` senders to AGX |
| `config_store`| NVS (Preferences) + `SET/SAVE/PING/GET` serial protocol (configurator seam) |
| `main.cpp`    | `setup()` wiring + `loop()` orchestration (incl. `computeOutputs()` pipeline) |

Shared headers in `include/`: `config.h` (defaults/tunables + board select),
`board_devkit.h` / `board_s3.h` (pin maps), `types.h` (`Outputs`, `DriveMode`,
`EncoderPacket`).

## Control pipeline (each loop)

```
manual::update()  autonomous::poll()  config_store::handleSerial()
        │
   read encoders (20Hz) → telemetry::sendODM (20Hz)
        │
   link up? ── no → manual::resetSubmode(), output = safe stop
        │ yes
   computeOutputs():
        switches → safety::canMove → (manual::computeCommand | autonomous::*)
        → mixer::compute → Outputs
        │
   motors::apply(out)   telemetry::sendSTS (5Hz)   beacon/buzzer   debug print
```

## Safety chain

Movement requires ALL of: (1) RC link up, (2) armed (CH8), and (3) MANUAL:
dead-man (CH9) **or** AUTO: agxAlive (valid `$CMD` within 500 ms).

| Event              | Result                                    |
|--------------------|-------------------------------------------|
| RC link lost       | Full stop, brakes ON, LED/beacon/buzzer OFF |
| Disarmed           | Full stop, brakes ON, beacon OFF          |
| AUTO + AGX timeout | Full stop, brakes ON                      |
| CH5 → MANUAL       | Instant AGX cut; dead-man required        |

Safe defaults everywhere: brakes ON, DACs zero, direction relays OFF, LED OFF.

## Relationship to the old code

This is a behavior-preserving refactor of
`../ESP_32_older_Code/rover_ESP32_pocket_final_with_payload/src/main_rover_pocket.cpp`.
The 717-line monolith was split into the modules above; logic is unchanged. The
`config_store` module is new plumbing for the desktop configurator (`configurator/`).
