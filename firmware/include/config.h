#pragma once
/*
  config.h — board select + compile-time defaults/tunables for the main controller.

  These values are the defaults. Parameters that will become runtime-configurable
  (via NVS / the desktop configurator) keep their value here as the fallback used
  when NVS is empty — see src/config_store/. Adding runtime config later does not
  change behavior on a fresh board.
*/
#include <Arduino.h>

// ── Board pin map (selected by build flag from platformio.ini) ──
#if defined(BOARD_S3)
  #include "board_s3.h"
#else
  #include "board_devkit.h"
#endif

// ── Jetson AGX serial link ──
#define AGX_BAUD            115200
#define AGX_TIMEOUT_MS      500     // no valid $CMD within this → agxAlive = false

// ── I2C encoder slave + loop timing ──
#define ENCODER_I2C_ADDR    0x10
#define I2C_READ_INTERVAL   50      // request encoder data every 50ms (20 Hz)
#define ODM_SEND_INTERVAL   50      // send $ODM to AGX every 50ms (20 Hz)
#define STS_SEND_INTERVAL   200     // send $STS to AGX every 200ms (5 Hz)
#define OUT_SEND_INTERVAL   50      // send $OUT to AGX every 50ms (20 Hz)
#define CFG_SEND_INTERVAL   1000    // send $CFG to AGX every 1s (1 Hz)
#define TELEMETRY_PROTO     1       // $OUT/$CFG layout version. Bump if the fields change.
#define FW_ID "ulv_multicfg_v1"     // shown in $CFG; change it whenever the firmware changes

// ── Mixer ──
// 0 = Asymmetric (outer wheel boost); 1 = Scaled yaw
#define MIXER_MODE          0
#define OUTER_BOOST         0.54f   // outer-wheel boost fraction (MIXER_MODE 0)
#define YAW_SCALE           0.5f    // only used when MIXER_MODE = 1

// ── Manual NORMAL sub-mode tunables (CH6 = 191) ──
#define NORMAL_POWER_LIMIT  0.40f   // NORMAL max power (straight line)
#define NORMAL_SPIN_LIMIT   0.53f   // NORMAL cap during zero-turn
#define NORMAL_SPIN_BLEND   0.20f   // |throttle| at which cap reaches POWER_LIMIT
#define NORMAL_TURN_LIMIT   0.55f   // NORMAL cap at full yaw while driving
#define NORMAL_RAMP_UP_S    0.75f   // throttle: seconds 0 → full stick
#define NORMAL_RAMP_DOWN_S  0.5f    // throttle: seconds full → 0 (0 = instant)
#define NORMAL_YAW_RAMP_UP_S    0.3f
#define NORMAL_YAW_RAMP_DOWN_S  0.2f

// ── Relay polarity ──
// 1 if relay module energises on HIGH; 0 for active-LOW boards.
#define RELAY_ACTIVE_HIGH   1
#if RELAY_ACTIVE_HIGH
  #define RELAY_ON   HIGH
  #define RELAY_OFF  LOW
#else
  #define RELAY_ON   LOW
  #define RELAY_OFF  HIGH
#endif

// ── CRSF value band points ──
#define CRSF_MIN            174
#define CRSF_CENTER_LOW     962     // centre 992 − 30 (symmetric deadband)
#define CRSF_CENTER_HIGH    1022    // centre 992 + 30
#define CRSF_MAX            1811
#define SWITCH_THRESH       1500    // toggle threshold (between 191/1004 and 1792)

// ── Default channel map (reproduces the original fixed assignment) ──
// Axes use center 992, endpoints CRSF_MIN/MAX. Switches use SWITCH_THRESH, onHigh.
#define DEF_THROTTLE_CH     3
#define DEF_STEER_CH        1       // yaw (skid) / steering (ackermann)
#define DEF_MODE_CH         5
#define DEF_PAYLOAD_CH      6
#define DEF_LED_CH          7
#define DEF_ARM_CH          8
#define DEF_DEADMAN_CH      9
#define DEF_AXIS_CENTER     992
#define DEF_AXIS_MIN        CRSF_MIN
#define DEF_AXIS_MAX        CRSF_MAX

// ── Selector defaults (fresh board = today's configuration) ──
#define DEF_STEER_TYPE      0       // 0 = skid, 1 = ackermann
#define DEF_TX_TYPE         0       // 0 = crsf/elrs, 1 = sbus
#define DEF_OUTPUT_MODE     0       // 0 = ext DAC, 1 = int DAC, 2 = CAN

// ── Ackermann defaults ──
#define DEF_SRV_CENTER_US   1500
#define DEF_SRV_MIN_US      1000
#define DEF_SRV_MAX_US      2000
#define DEF_ACK_POWER       0.40f   // NORMAL drive cap
#define DEF_ACK_PAYLOAD_PWR 1.00f   // PAYLOAD drive cap
#define DEF_ACK_RAMP_UP     0.75f
#define DEF_ACK_RAMP_DN     0.5f
#define SERVO_LEDC_CHANNEL  7       // LEDC channel for the steering servo (50 Hz)
#define SERVO_LEDC_FREQ_HZ  50
#define SERVO_LEDC_BITS     16

// ── Debug ──
#define PRINT_INTERVAL_MS   100
