#pragma once
/*
  Skid — differential (tank-drive) steering. Same math as the original firmware,
  with the tunables read from cfg.skid at runtime (MIXER_MODE is now runtime too).
*/
#include "steering/steering.h"

namespace steering {

class Skid : public Steering {
public:
  void compute(float throttle, float steer, bool payload, bool autoMode, Outputs &o) override;
};

}  // namespace steering
