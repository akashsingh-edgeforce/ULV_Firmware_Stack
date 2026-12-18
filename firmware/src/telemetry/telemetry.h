#pragma once
/*
  telemetry — outbound status/odometry to the Jetson AGX over Serial1.
  (Serial1 is opened by autonomous::begin(); this module only writes to it.)
    $ODM,<leftTicks>,<rightTicks>,<timestampMs>\n   — 20 Hz encoder odometry
    $STS,<mode>,<armed>,<rcLink>,<led>,<deadman>\n  —  5 Hz status
    $OUT,<ms>,<flags>,<thr>,<yaw>,<dacL>,<dacR>,<bits>,<ch1>,<ch3>,<ch5>,<ch6>,<ch8>,<ch9>\n
                                                     — 20 Hz, what the motors got + raw RC channels
    $CFG,<proto>,<fw_id>,<mixer>,<outerBoost>,<yawScale>,<agxTimeout>,<normPower>,
         <normSpin>,<normTurn>,<normBlend>,<rampUp>,<rampDn>,<yawRampUp>,<yawRampDn>,<build>\n
                                                     —  1 Hz tuning constants (read-only report)
*/
#include <Arduino.h>
#include "types.h"

namespace telemetry {

  void sendODM(const EncoderPacket &enc);
  void sendSTS(const Outputs &o, bool linkUp);
  // $OUT: motor/mixer state + raw RC channels. Channels are zeroed when linkUp is false.
  void sendOUT(const Outputs &o, bool linkUp, bool agxAlive,
               int ch1, int ch3, int ch5, int ch6, int ch8, int ch9);
  // $CFG: the tuning constants this firmware runs with (so the Jetson needn't hardcode them).
  void sendCFG();
}
