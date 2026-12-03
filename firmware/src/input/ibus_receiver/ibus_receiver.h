#pragma once
/*
  IbusReceiver — FlySky i-BUS link on Serial2 RX (115200 8N1, NOT inverted).
  32-byte servo frame (0x20 0x40 header, 14 channels × 2 bytes LE, 16-bit checksum).
  i-BUS channel values are ~1000..2000 µs; raw() rescales them to the ~172..1811
  convention used by CRSF/SBUS, so the same channel-map calibration/defaults apply.
  (FlySky FS-i6S + FS-iA6B output i-BUS, not true S.Bus.)
*/
#include "input/receiver.h"

namespace input {

class IbusReceiver : public Receiver {
public:
  void begin() override;
  void update() override;
  bool linkUp() override;
  int  raw(int ch) override;
};

}  // namespace input
