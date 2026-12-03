# Architecture

Differential/Ackermann rover controlled by an ESP32. One firmware adapts to the vehicle
and hardware via NVS config (`cfg`), bound to concrete modules at boot:

```
MANUAL:  TX (ELRS/CRSF, S.Bus, or FlySky i-BUS) → receiver → channel_map → manual shaping ┐
AUTO:    Jetson AGX → Serial1 ($CMD) → autonomy ───────────────────────────┤
                                                                            ▼
                                          steering (skid | ackermann) → actuators
                                          → output driver (ext/int DAC | CAN) + relays/servo → motors
```

Three NVS selectors choose the active path: `steer_type`, `tx_type`, `output_mode`.
Defaults (empty NVS) = skid + CRSF + external DAC = the original firmware's behavior.

## Module layers (firmware/src/)

| Layer / module | Responsibility |
|----------------|----------------|
| `core/config_store` | `cfg` (RoverConfig) + NVS load + SET/GET/SAVE/DUMP/REBOOT protocol |
| `core/safety` | `canMove()` gate: armed AND (AUTO agxAlive \| MANUAL dead-man) |
| `input/receiver` | abstract receiver; `crsf_receiver` (ELRS), `sbus_receiver` (Futaba/FrSky S.Bus), `ibus_receiver` (FlySky i-BUS) |
| `input/channel_map` | function→channel + per-function calibration (raw → logical throttle/steer/switches) |
| `input/manual` | manual shaping: NORMAL ramp + PAYLOAD sub-mode (skid ramps yaw; ackermann steers direct) |
| `autonomy` | AGX `$CMD` parse + 500 ms watchdog |
| `steering/skid` | differential mix + NORMAL power cap (original math, runtime params) |
| `steering/ackermann` | throttle → both wheels equal; steer → steering-servo angle |
| `output/dac_external` | MCP4922 SPI 12-bit · `output/dac_internal` onboard 8-bit · `output/can` stub |
| `actuators` | relays/brakes/LED/beacon/buzzer + steering servo (LEDC); delegates speed to output driver; resolves pins by output_mode |
| `odometry` | encoder I2C master read |
| `telemetry` | `$ODM` / `$STS` senders |
| `main.cpp` | boot dispatch (select receiver/output/steering) + loop + `computeOutputs()` |

Shared headers in `include/`: `config.h` (defaults + board select), `board_devkit.h`/
`board_s3.h` (pin profiles), `types.h` (`Outputs` incl. `steerServoUs`, `EncoderPacket`,
`DriveMode`), `rover_config.h` (`RoverConfig` + selector/func enums).

## Control pipeline (each loop)

```
receiver.update()  autonomy.poll()  config_store.handleSerial()
   odometry.read (20Hz) → telemetry.sendODM (20Hz)
   link up? ── no → manual.resetSubmode(), safe stop
        │ yes → computeOutputs():
        │   channel_map switches → safety.canMove →
        │   (manual shaping | autonomy) → steering.compute → Outputs
   actuators.apply(out)   telemetry.sendSTS (5Hz)   beacon/buzzer   debug print
```

## Safety chain

Movement requires: (1) RC link up, (2) armed, (3) MANUAL dead-man **or** AUTO agxAlive.
Fail-safes: link lost / disarmed / AUTO timeout → full stop, brakes ON. CAN output mode
drives nothing (stub). Safe defaults everywhere: brakes ON, speed 0, relays OFF, LED OFF.

## Relation to the original firmware

Behavior-preserving at defaults. The skid math, ramp/sub-mode, safety gate, MCP4922 word,
AGX parser and encoder/telemetry are the original logic, relocated into the layers above.
Ackermann, S.Bus, onboard-DAC/CAN output, the channel map, and runtime config are new.
