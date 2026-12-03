#pragma once
/*
  output::Driver — abstract speed-delivery driver.
  Takes per-wheel magnitude in the 12-bit domain (0..4095); each concrete driver scales
  to its hardware. Concretes: DacExternal (MCP4922 SPI), DacInternal (onboard DAC), Can (stub).
*/
#include <Arduino.h>

namespace output {

class Driver {
public:
  virtual void begin()                            = 0;
  virtual void write(uint16_t left12, uint16_t right12) = 0;
  virtual ~Driver() {}
};

}  // namespace output
