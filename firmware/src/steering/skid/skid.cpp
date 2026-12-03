#include "steering/skid/skid.h"
#include "rover_config.h"

namespace steering {

void Skid::compute(float throttle, float yaw, bool payload, bool autoMode, Outputs &o)
{
  const SkidParams &s = cfg.skid;
  float left, right;

  if (s.mixerMode == 0)
  {
    // Asymmetric: outer wheel = throttle, inner wheel slows toward zero
    if (throttle == 0.0f && yaw != 0.0f)
    {
      left  = yaw;
      right = -yaw;
    }
    else if (yaw >= 0.0f)
    {
      left  = throttle + s.outerBoost * yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
      right = throttle - yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
    }
    else
    {
      left  = throttle + yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
      right = throttle - s.outerBoost * yaw * (throttle >= 0.0f ? 1.0f : -1.0f);
    }
  }
  else
  {
    // Scaled yaw: standard differential mixer with reduced turn rate
    float scaledYaw = yaw * s.yawScale;
    left  = throttle + scaledYaw;
    right = throttle - scaledYaw;
  }

  left  = constrain(left,  -1.0f, 1.0f);
  right = constrain(right, -1.0f, 1.0f);

  // NORMAL power cap (manual NORMAL sub-mode only): blend spin→drive cap, rise with yaw.
  if (!autoMode && !payload)
  {
    float k = fabsf(throttle) / s.normBlend;
    if (k > 1.0f) k = 1.0f;
    float turnCap = s.normPower + (s.normTurn - s.normPower) * fabsf(yaw);
    float cap = s.normSpin + (turnCap - s.normSpin) * k;
    left  *= cap;
    right *= cap;
  }

  o.dacLeft      = (uint16_t)(fabsf(left)  * 4095.0f);
  o.dacRight     = (uint16_t)(fabsf(right) * 4095.0f);
  o.relayLeft    = (left  < 0.0f);
  o.relayRight   = (right < 0.0f);
  o.steerServoUs = 0;   // n/a for skid

  bool driving = (o.dacLeft > 0 || o.dacRight > 0);
  o.brakeLeft  = !driving;
  o.brakeRight = !driving;

  // Display mode
  bool hasThrottle = (throttle != 0.0f);
  bool hasYaw      = (yaw != 0.0f);
  if      (!hasThrottle && !hasYaw)   o.drive = MODE_STOP;
  else if (!hasThrottle &&  yaw > 0)  o.drive = MODE_SPIN_R;
  else if (!hasThrottle &&  yaw < 0)  o.drive = MODE_SPIN_L;
  else if ( throttle > 0 && !hasYaw)  o.drive = MODE_FWD;
  else if ( throttle < 0 && !hasYaw)  o.drive = MODE_REV;
  else if ( throttle > 0 &&  yaw > 0) o.drive = MODE_FWD_R;
  else if ( throttle > 0 &&  yaw < 0) o.drive = MODE_FWD_L;
  else if ( throttle < 0 &&  yaw > 0) o.drive = MODE_REV_R;
  else                                o.drive = MODE_REV_L;
}

}  // namespace steering
