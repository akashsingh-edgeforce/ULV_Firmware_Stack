#pragma once
/*
  manual — RC / CRSF input path (RadioMaster Pocket via RP1).
  Owns the CRSF instance, RC link state, and the manual-mode control shaping
  (NORMAL ramp + PAYLOAD sub-mode latch). AUTO mode does not use the shaping.
*/
#include <Arduino.h>

namespace manual {

  void begin();            // init CRSF + link callbacks; halts on failure
  void update();           // pump CRSF (call every loop)
  bool isLinkUp();         // RC link status
  int  getChannel(int ch); // raw CRSF channel value

  // Manual command: CRSF sticks → throttle/yaw, applying the NORMAL ramp or
  // PAYLOAD linear behavior. Manages the sub-mode latch + ramp state internally.
  void computeCommand(int ch3, int ch1, bool payloadRequest,
                      float &throttle, float &yaw);

  // Force sub-mode to payloadRequest and restart the ramp from zero.
  // Used when the rover is not allowed to move, or in AUTO mode.
  void setIdle(bool payloadRequest);

  // Reset to NORMAL and zero the ramp (used on RC link loss).
  void resetSubmode();

  bool isPayload();        // current latched sub-mode (true = PAYLOAD)
}
