#pragma once
/*
  DacInternal — ESP32 onboard DAC (GPIO25 = left, GPIO26 = right), 8-bit.
  12-bit input is scaled down (>>4) to the 8-bit DAC range.
*/
#include "output/output.h"

namespace output {

class DacInternal : public Driver {
public:
  void begin() override;
  void write(uint16_t left12, uint16_t right12) override;
};

}  // namespace output
