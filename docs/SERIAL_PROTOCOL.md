# Serial Protocols

Baud 115200, 8N1 on the USB + AGX links.

## 1. AGX ↔ ESP32 (Serial1 — autonomous mode)

**AGX → ESP32** (`autonomy` module): `$CMD,<throttle>,<steer>\n`, floats -1.000..+1.000,
20 Hz. `steer` = yaw for skid, steering angle for Ackermann. 500 ms watchdog → stop.

**ESP32 → AGX** (`telemetry` module):
```
$ODM,<leftTicks>,<rightTicks>,<timestampMs>\n     20 Hz encoder odometry
$STS,<mode>,<armed>,<rcLink>,<led>,<deadman>\n      5 Hz status
```

## 2. Encoder ESP32 → Main ESP32 (I2C)

Master polls slave `0x10` at 20 Hz; 12-byte little-endian
`EncoderPacket { int32 leftTicks; int32 rightTicks; uint32 timestampMs; }`.

## 3. Configurator ↔ ESP32 (USB Serial — `core/config_store`)

Text line protocol. NVS namespace `rover_cfg`. `SET` persists immediately; selector
changes (`steer_type`/`tx_type`/`output_mode`) need `REBOOT` to re-bind modules; tuning
keys apply live.

**PC → ESP32**
```
PING                 connection check
DUMP                 list every "key value", terminated by END
GET <key>            read one value
SET <key> <value>    write + persist one value
SAVE                 ack (SET already persists)
RAW                  one-shot raw channel snapshot (channel-assignment aid)
REBOOT               restart to apply selector changes
```
**ESP32 → PC**
```
PONG | <key> <value>…END | VAL <key> <value> | OK <key> <value> | SAVED | REBOOTING | ERR <msg>
RAW <c1> <c2> … <c16> <link>     (16 raw channel values + link 0/1; polled ~10 Hz for a live monitor)
```

### Parameter keys (shared contract with configurator/app/core/parameters.py)

| Group | Keys |
|-------|------|
| Selectors | `steer_type` (0 skid,1 ackermann), `tx_type` (0 crsf,1 sbus,2 ibus), `output_mode` (0 ext,1 int,2 can) |
| Throttle axis | `thr_ch thr_ctr thr_min thr_max thr_rev` |
| Steer axis | `str_ch str_ctr str_min str_max str_rev` |
| Switches | `arm_ch arm_th arm_hi` · `mode_ch mode_th mode_hi` · `dm_ch dm_th dm_hi` · `led_ch led_th led_hi` · `pld_ch pld_th pld_hi` |
| Skid tuning | `mix_mode outer_boost yaw_scale norm_power norm_spin norm_blend norm_turn ramp_up ramp_dn yramp_up yramp_dn` |
| Ackermann | `srv_ctr srv_min srv_max steer_rev ack_power ack_pld_pwr ack_ramp_up ack_ramp_dn` |
| Misc | `relay_hi` |

Axis keys: `_ch` 1–16 (0=disabled), `_ctr/_min/_max` raw values, `_rev` 0/1.
Switch keys: `_ch`, `_th` threshold, `_hi` 1 = (value>thresh is ON).
Defaults (empty NVS) = original fixed map: thr=CH3, str=CH1, mode=CH5, pld=CH6, led=CH7,
arm=CH8, dm=CH9; axis 992/174/1811; switch thresh 1500 onHigh.

> USB `Serial` also carries the debug stream; a future "config mode" may quiet it while
> configuring so responses aren't interleaved with telemetry prints.
