#pragma once
/*
  autonomy — Jetson AGX serial input path (Serial1).
  Parses "$CMD,<throttle>,<steer>\n" and runs the 500ms watchdog.
  (steer = yaw for skid, steering angle for ackermann.)
*/
#include <Arduino.h>

namespace autonomy {

  void  begin();      // init Serial1 (AGX link)
  void  poll();       // read/parse incoming $CMD + watchdog (call every loop)

  float throttle();   // latest commanded throttle (-1..+1), 0 if not alive
  float yaw();        // latest commanded steer/yaw (-1..+1), 0 if not alive
  bool  alive();      // valid $CMD within AGX_TIMEOUT_MS
}
