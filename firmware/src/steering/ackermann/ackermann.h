#pragma once
/*
  Ackermann — steering-servo + drive. steer drives a steering servo (PWM); throttle
  drives BOTH wheels at equal speed through the active output driver + direction relays.
  Tunables from cfg.ack.
*/
#include "steering/steering.h"

namespace steering {

class Ackermann : public Steering {
public:
  void compute(float throttle, float steer, bool payload, bool autoMode, Outputs &o) override;
};

}  // namespace steering
