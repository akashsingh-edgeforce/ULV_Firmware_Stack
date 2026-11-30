#pragma once
/*
  autonomous — Jetson AGX serial input path (Serial1).
  Parses "$CMD,<throttle>,<yaw>\n" packets and runs the 500ms watchdog.
  Owns the AGX UART link (Serial1).
*/
#include <Arduino.h>

namespace autonomous {

  void  begin();      // init Serial1 (AGX link)
  void  poll();       // read/parse incoming $CMD, update watchdog (call every loop)

  float throttle();   // latest commanded throttle (-1..+1), 0 if not alive
  float yaw();        // latest commanded yaw      (-1..+1), 0 if not alive
  bool  alive();      // true if a valid $CMD arrived within AGX_TIMEOUT_MS
}
