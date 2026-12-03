#pragma once
/*
  CrsfReceiver — ELRS / CRSF link on Serial2 (via CRSFforArduino).
  Refactored out of the original manual module.
*/
#include "input/receiver.h"

namespace input {

class CrsfReceiver : public Receiver {
public:
  void begin() override;    // init CRSF + link callbacks (halts on failure)
  void update() override;
  bool linkUp() override;
  int  raw(int ch) override;
};

}  // namespace input
