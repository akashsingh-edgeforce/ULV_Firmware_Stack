#pragma once
/*
  manual — manual-mode control shaping: NORMAL ramp + PAYLOAD sub-mode latch.
  Operates on already-normalized logical stick values (from channel_map). Ramp rates
  come from cfg (skid uses skid ramps; ackermann uses ack ramps and direct steering).
*/
#include <Arduino.h>

namespace manual {

  // stickT/stickS: logical throttle/steer (-1..+1) from channel_map.
  // Outputs shaped throttle/steer. Manages the sub-mode latch + ramp state.
  void computeCommand(float stickT, float stickS, bool payloadRequest,
                      float &throttle, float &steer);

  void setIdle(bool payloadRequest);  // force sub-mode + reset ramp (not moving / AUTO)
  void resetSubmode();                // back to NORMAL, ramp zero (RC link loss)
  bool isPayload();
}
