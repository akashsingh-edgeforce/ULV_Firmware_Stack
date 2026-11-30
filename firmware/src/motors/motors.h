#pragma once
/*
  motors — actuator output layer. Owns all output GPIO: MCP4922 DAC (SPI),
  direction/brake/LED relays, and the beacon + buzzer indicators.
*/
#include <Arduino.h>
#include "types.h"

namespace motors {

  void begin();                  // init SPI+DAC, relays (safe defaults), indicators
  void apply(const Outputs &o);  // write DAC values + direction/brake/LED relays
  void setBeacon(bool on);       // armed indicator
  void setBuzzer(bool on);       // AUTO-mode beep
}
