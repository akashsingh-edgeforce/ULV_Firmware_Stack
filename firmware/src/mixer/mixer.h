#pragma once
/*
  mixer — differential (tank-drive) mix, shared by MANUAL and AUTO.
  Turns throttle + yaw into per-wheel DAC magnitude, direction relays, brakes,
  and a drive-mode label. `applyNormalCap` applies the MANUAL NORMAL power cap.
*/
#include <Arduino.h>
#include "types.h"

namespace mixer {

  // Fills the motion fields of `o`:
  //   dacLeft/dacRight, relayLeft/relayRight, brakeLeft/brakeRight, drive.
  // Leaves the flag fields (armed/autoMode/deadMan/led/payload) untouched.
  void compute(float throttle, float yaw, bool applyNormalCap, Outputs &o);
}
