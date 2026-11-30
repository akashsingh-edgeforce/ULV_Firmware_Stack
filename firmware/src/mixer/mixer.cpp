#include "mixer.h"
#include "config.h"

namespace mixer {

void compute(float throttle, float yaw, bool applyNormalCap, Outputs &o)
{
  float left, right;

#if MIXER_MODE == 0
  // Asymmetric: outer wheel = throttle, inner wheel slows toward zero
  if (throttle == 0.0f && yaw != 0.0f)
  {
    left  = yaw;
    right = -yaw;
  }
  else if (yaw >= 0.0f)
  {
    left  = throttle + OUTER_BOOST * yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
    right = throttle - yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
  }
  else
  {
    left  = throttle + yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
    right = throttle - OUTER_BOOST * yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
  }
#else
  // Scaled yaw: standard differential mixer with reduced turn rate
  float scaledYaw = yaw * YAW_SCALE;
  left  = throttle + scaledYaw;
  right = throttle - scaledYaw;
#endif

  left  = constrain(left,  -1.0f, 1.0f);
  right = constrain(right, -1.0f, 1.0f);

  // ── NORMAL power cap: scale both wheels equally (keeps L/R ratio) ──
  // Cap blends from NORMAL_SPIN_LIMIT (throttle 0) to NORMAL_POWER_LIMIT
  // (|throttle| >= NORMAL_SPIN_BLEND) so zero-turns get enough torque.
  if (applyNormalCap)
  {
    float k = fabsf(throttle) / NORMAL_SPIN_BLEND;
    if (k > 1.0f) k = 1.0f;
    // Driving cap rises with yaw (straight = POWER_LIMIT, full yaw = TURN_LIMIT)
    float turnCap = NORMAL_POWER_LIMIT +
                    (NORMAL_TURN_LIMIT - NORMAL_POWER_LIMIT) * fabsf(yaw);
    // Fade from SPIN_LIMIT (throttle 0) to the driving cap (|throttle| >= BLEND)
    float cap = NORMAL_SPIN_LIMIT + (turnCap - NORMAL_SPIN_LIMIT) * k;
    left  *= cap;
    right *= cap;
  }

  o.dacLeft    = (uint16_t)(fabsf(left)  * 4095.0f);
  o.dacRight   = (uint16_t)(fabsf(right) * 4095.0f);
  o.relayLeft  = (left  < 0.0f);
  o.relayRight = (right < 0.0f);

  // ── Brakes: release when motors are driving ──
  bool driving = (o.dacLeft > 0 || o.dacRight > 0);
  o.brakeLeft  = !driving;
  o.brakeRight = !driving;

  // ── Display mode ──
  bool hasThrottle = (throttle != 0.0f);
  bool hasYaw      = (yaw != 0.0f);

  if      (!hasThrottle && !hasYaw)        o.drive = MODE_STOP;
  else if (!hasThrottle &&  yaw > 0)       o.drive = MODE_SPIN_R;
  else if (!hasThrottle &&  yaw < 0)       o.drive = MODE_SPIN_L;
  else if ( throttle > 0 && !hasYaw)       o.drive = MODE_FWD;
  else if ( throttle < 0 && !hasYaw)       o.drive = MODE_REV;
  else if ( throttle > 0 &&  yaw > 0)      o.drive = MODE_FWD_R;
  else if ( throttle > 0 &&  yaw < 0)      o.drive = MODE_FWD_L;
  else if ( throttle < 0 &&  yaw > 0)      o.drive = MODE_REV_R;
  else                                      o.drive = MODE_REV_L;
}

}  // namespace mixer
