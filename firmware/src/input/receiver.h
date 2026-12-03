#pragma once
/*
  input::Receiver — abstract RC receiver interface.
  Concrete implementations: CrsfReceiver (ELRS), SbusReceiver (S.Bus).
  Raw channel values are in the CRSF/SBUS convention (~172 min, 992 center, ~1811 max),
  so one channel-map calibration works for both link types.
*/
#include <Arduino.h>

namespace input {

class Receiver {
public:
  virtual void begin()      = 0;
  virtual void update()     = 0;   // pump the link (call every loop)
  virtual bool linkUp()     = 0;   // link healthy / not failsafe
  virtual int  raw(int ch)  = 0;   // raw value of channel ch (1..16)
  virtual ~Receiver() {}
};

}  // namespace input
