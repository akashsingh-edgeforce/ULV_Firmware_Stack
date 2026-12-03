#pragma once
/*
  odometry — I2C master that polls the separate encoder ESP32 (slave 0x10) for wheel
  tick counts. Owns the I2C (Wire) bus.
*/
#include <Arduino.h>
#include "types.h"

namespace odometry {

  void begin();                   // init Wire master
  void read();                    // request one EncoderPacket from the slave
  bool connected();               // true if the last read returned a full packet
  const EncoderPacket &data();    // latest packet
}
