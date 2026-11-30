# Serial Protocols

Three serial links are involved. Baud 115200, 8N1 throughout.

## 1. AGX ↔ ESP32 (Serial1 — autonomous mode)

**AGX → ESP32** (`autonomous` module parses):
```
$CMD,<throttle>,<yaw>\n     throttle/yaw floats -1.000..+1.000, 20 Hz
```
Watchdog: no valid `$CMD` within 500 ms → `agxAlive = false` → rover stops.

**ESP32 → AGX** (`telemetry` module sends):
```
$ODM,<leftTicks>,<rightTicks>,<timestampMs>\n     20 Hz encoder odometry
$STS,<mode>,<armed>,<rcLink>,<led>,<deadman>\n      5 Hz status
```
`$STS` fields: `mode` 0=MANUAL/1=AUTO; `armed/rcLink/led/deadman` = 0/1.

## 2. Encoder ESP32 → Main ESP32 (I2C)

Main ESP32 is master, polls slave `0x10` at 20 Hz. Slave returns a 12-byte
little-endian `EncoderPacket { int32 leftTicks; int32 rightTicks; uint32 timestampMs; }`.

## 3. Configurator ↔ ESP32 (USB Serial — `config_store` module)

Text line protocol for the desktop configurator. **Transport implemented; the
parameter set is added in a later pass.**

**PC → ESP32**
```
PING\n
SET <nvs_key> <value>\n
GET <nvs_key>\n
SAVE\n
```
**ESP32 → PC**
```
PONG\n                 response to PING (connection check)
OK <key> <value>\n     ack after a valid SET
VAL <key> <value>\n    response to GET
SAVED\n                ack after SAVE (commits NVS)
ERR <message>\n         invalid key/value/command
```

NVS namespace: `rover_cfg`. The firmware `config_store` and the configurator's
`parameters.py` share the NVS key names as the contract — keep them in sync.

> **Open item:** USB `Serial` currently also carries the debug stream. A future
> "config mode" (quiet debug while configuring) may be added so responses are not
> interleaved with telemetry prints.
