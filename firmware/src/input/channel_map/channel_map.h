#pragma once
/*
  channel_map — turns raw receiver channels into logical control values, using the
  per-function calibration in cfg (works for any receiver / transmitter layout).
  Axes return -1..+1; switches return bool.
*/
#include "input/receiver.h"

namespace channel_map {

  float throttle(input::Receiver &rx);   // -1..+1
  float steer(input::Receiver &rx);      // -1..+1 (yaw for skid, steering for ackermann)
  bool  arm(input::Receiver &rx);
  bool  mode(input::Receiver &rx);       // true = AUTO
  bool  deadman(input::Receiver &rx);
  bool  led(input::Receiver &rx);
  bool  payload(input::Receiver &rx);    // true = PAYLOAD sub-mode requested
}
