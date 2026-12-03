#include "steering/ackermann/ackermann.h"
#include "rover_config.h"

namespace steering {

void Ackermann::compute(float throttle, float steer, bool payload, bool autoMode, Outputs &o)
{
  const AckermannParams &a = cfg.ack;

  // ── Drive: both wheels equal speed, power-capped (AUTO = full) ──
  float cap   = autoMode ? 1.0f : (payload ? a.payloadPower : a.power);
  float drive = constrain(throttle, -1.0f, 1.0f) * cap;

  uint16_t mag = (uint16_t)(fabsf(drive) * 4095.0f);
  o.dacLeft    = mag;
  o.dacRight   = mag;
  o.relayLeft  = (drive < 0.0f);
  o.relayRight = (drive < 0.0f);

  bool driving = (mag > 0);
  o.brakeLeft  = !driving;
  o.brakeRight = !driving;

  // ── Steering servo: steer (-1..+1) → [srvMin .. srvMax] around srvCenter ──
  float st = constrain(steer, -1.0f, 1.0f);
  if (a.steerRev) st = -st;
  uint16_t us;
  if (st >= 0.0f) us = (uint16_t)(a.srvCenterUs + st * (float)(a.srvMaxUs   - a.srvCenterUs));
  else            us = (uint16_t)(a.srvCenterUs + st * (float)(a.srvCenterUs - a.srvMinUs));
  o.steerServoUs = us;

  // ── Display mode ──
  bool hasT = (drive != 0.0f);
  bool hasS = (st    != 0.0f);
  if      (!hasT)            o.drive = MODE_STOP;
  else if (!hasS)           o.drive = (drive > 0) ? MODE_FWD   : MODE_REV;
  else if (drive > 0)        o.drive = (st > 0)    ? MODE_FWD_R : MODE_FWD_L;
  else                       o.drive = (st > 0)    ? MODE_REV_R : MODE_REV_L;
}

}  // namespace steering
