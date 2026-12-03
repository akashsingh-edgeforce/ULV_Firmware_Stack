#pragma once
/*
  rover_config.h — the runtime configuration model.

  One RoverConfig instance (`cfg`, defined in core/config_store) is loaded from NVS at
  boot, falling back to the compile-time defaults in config.h. Every module reads `cfg`;
  the desktop configurator writes the same keys over serial. Keys are listed in
  core/config_store/config_store.cpp and docs/SERIAL_PROTOCOL.md.
*/
#include <Arduino.h>

// ── Top-level selectors ──
enum SteerType  : uint8_t { STEER_SKID = 0, STEER_ACKERMANN = 1 };
enum TxType     : uint8_t { TX_CRSF = 0, TX_SBUS = 1, TX_IBUS = 2 };
enum OutputMode : uint8_t { OUT_EXT_DAC = 0, OUT_INT_DAC = 1, OUT_CAN = 2 };

// ── Logical control functions (assigned to physical channels) ──
enum Func : uint8_t {
  FN_THROTTLE = 0,  // axis
  FN_STEER,         // axis (yaw for skid, steering angle for ackermann)
  FN_ARM,           // switch
  FN_MODE,          // switch: manual / auto
  FN_DEADMAN,       // switch
  FN_LED,           // switch
  FN_PAYLOAD,       // switch: normal / payload sub-mode
  FN_COUNT
};

// Axis calibration: channel + endpoints. value→[-1,+1] via center/min/max, optional reverse.
struct AxisCal {
  uint8_t ch;       // 1..16, 0 = disabled
  int16_t center;
  int16_t min;
  int16_t max;
  bool    rev;
};

// Switch calibration: channel + threshold + which side counts as "active".
struct SwitchCal {
  uint8_t ch;       // 1..16, 0 = disabled
  int16_t thresh;
  bool    onHigh;   // true: value > thresh = ON; false: value < thresh = ON
};

// Skid-steer tuning (differential mixer + NORMAL ramp/caps).
struct SkidParams {
  uint8_t mixerMode;     // 0 = asymmetric, 1 = scaled yaw
  float   outerBoost;
  float   yawScale;
  float   normPower;
  float   normSpin;
  float   normBlend;
  float   normTurn;
  float   rampUp;
  float   rampDn;
  float   yawRampUp;
  float   yawRampDn;
};

// Ackermann tuning (steering servo + drive).
struct AckermannParams {
  uint16_t srvCenterUs;
  uint16_t srvMinUs;
  uint16_t srvMaxUs;
  bool     steerRev;
  float    power;         // NORMAL drive power cap (0..1)
  float    payloadPower;  // PAYLOAD drive power cap (0..1)
  float    rampUp;
  float    rampDn;
};

struct RoverConfig {
  SteerType  steerType;
  TxType     txType;
  OutputMode outputMode;

  // Channel map (one entry per Func)
  AxisCal   throttle;
  AxisCal   steer;
  SwitchCal arm;
  SwitchCal mode;
  SwitchCal deadman;
  SwitchCal led;
  SwitchCal payload;

  SkidParams      skid;
  AckermannParams ack;

  bool relayActiveHigh;
};

// Global config, defined in core/config_store/config_store.cpp.
extern RoverConfig cfg;
