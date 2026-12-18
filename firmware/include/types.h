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

// Full actuator output state computed each loop by the active steering module.
struct Outputs {
  uint16_t  dacLeft;        // left  drive magnitude, 0..4095 (12-bit domain)
  uint16_t  dacRight;       // right drive magnitude, 0..4095
  bool      relayLeft;      // left  direction: true = reverse
  bool      relayRight;     // right direction: true = reverse
  bool      brakeLeft;
  bool      brakeRight;
  bool      led;
  uint16_t  steerServoUs;   // Ackermann steering servo pulse width (µs); 0 = n/a
  DriveMode drive;
  bool      armed;
  bool      autoMode;
  bool      deadMan;
  bool      payload;        // manual sub-mode: true = PAYLOAD, false = NORMAL
  float     throttle;       // [telemetry] value that entered the mixer (0 when not moving)
  float     yaw;            // [telemetry] value that entered the mixer (0 when not moving)
};

// Encoder tick packet (I2C, little-endian, 12 bytes) — matches encoder_firmware.
struct EncoderPacket {
  int32_t  leftTicks;
  int32_t  rightTicks;
  uint32_t timestampMs;
};
