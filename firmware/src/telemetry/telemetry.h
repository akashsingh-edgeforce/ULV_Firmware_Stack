#pragma once
/*
  telemetry — outbound status/odometry to the Jetson AGX over Serial1.
  (Serial1 is opened by autonomous::begin(); this module only writes to it.)
    $ODM,<leftTicks>,<rightTicks>,<timestampMs>\n   — 20 Hz encoder odometry
    $STS,<mode>,<armed>,<rcLink>,<led>,<deadman>\n  —  5 Hz status
*/
#include <Arduino.h>
#include "types.h"

namespace telemetry {

  void sendODM(const EncoderPacket &enc);
  void sendSTS(const Outputs &o, bool linkUp);
}
