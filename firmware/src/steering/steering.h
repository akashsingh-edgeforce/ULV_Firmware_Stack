#pragma once
/*
  steering::Steering — abstract steering/mix layer. Turns throttle + steer into the
  Outputs motion fields. Concretes: Skid (differential) and Ackermann (servo + drive).
*/
#include <Arduino.h>
#include "types.h"

namespace steering {

class Steering {
public:
  // throttle/steer: -1..+1. payload/autoMode select the power-cap behaviour.
  // Fills o.dacLeft/dacRight, relayLeft/right, brakeLeft/right, steerServoUs, drive.
  virtual void compute(float throttle, float steer, bool payload, bool autoMode, Outputs &o) = 0;
  virtual ~Steering() {}
};

}  // namespace steering
