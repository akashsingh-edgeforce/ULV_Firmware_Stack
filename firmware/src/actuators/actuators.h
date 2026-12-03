#pragma once
/*
  actuators — the APPLY layer. Owns the direction/brake/LED relays, beacon, buzzer, and
  the steering servo (Ackermann). Resolves mode-dependent pins (right dir/brake, servo)
  from cfg.outputMode at begin(), and delegates wheel speed to the active output driver.
*/
#include "types.h"
#include "output/output.h"

namespace actuators {

  void begin(output::Driver *drv);  // resolve pins, init relays (safe), servo if ackermann
  void apply(const Outputs &o);     // speed via driver + relays/brakes/LED + steering servo
  void setBeacon(bool on);
  void setBuzzer(bool on);
}
