#pragma once
/*
  types.h — shared data types used across modules.
*/
#include <Arduino.h>

// Drive-mode label (for debug/telemetry display only).
enum DriveMode {
  MODE_STOP, MODE_FWD, MODE_REV,
  MODE_FWD_L, MODE_FWD_R, MODE_REV_L, MODE_REV_R,
  MODE_SPIN_L, MODE_SPIN_R
};

// Full motor/relay output state computed each loop.
struct Outputs {
  uint16_t  dacLeft;
  uint16_t  dacRight;
  bool      relayLeft;
  bool      relayRight;
  bool      brakeLeft;
  bool      brakeRight;
  bool      led;
  DriveMode drive;
  bool      armed;
  bool      autoMode;
  bool      deadMan;
  bool      payload;    // manual sub-mode: true = PAYLOAD, false = NORMAL
};

// Encoder tick packet (I2C, little-endian, 12 bytes) — matches encoder_firmware.
struct EncoderPacket {
  int32_t  leftTicks;
  int32_t  rightTicks;
  uint32_t timestampMs;
};
