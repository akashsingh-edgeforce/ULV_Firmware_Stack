#pragma once
/*
  SbusReceiver — Futaba/FrSky S.Bus link on Serial2 RX (inverted UART, 100000 8E2).
  16 channels, 11-bit each. Channel values follow the ~172..1811 convention, so the
  same channel-map calibration used for CRSF applies.
*/
#include "input/receiver.h"

namespace input {

class SbusReceiver : public Receiver {
public:
  void begin() override;
  void update() override;
  bool linkUp() override;
  int  raw(int ch) override;
};

}  // namespace input
