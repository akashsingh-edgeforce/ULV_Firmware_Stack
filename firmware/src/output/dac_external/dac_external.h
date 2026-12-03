#pragma once
/*
  DacExternal — MCP4922 dual 12-bit DAC over SPI (the original output path).
  Channel A = left, Channel B = right.
*/
#include "output/output.h"

namespace output {

class DacExternal : public Driver {
public:
  void begin() override;
  void write(uint16_t left12, uint16_t right12) override;
};

}  // namespace output
