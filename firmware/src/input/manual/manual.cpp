#include "input/manual/manual.h"
#include "rover_config.h"

static bool     payloadMode  = false;
static float    rampThrottle = 0.0f;
static float    rampSteer    = 0.0f;
static uint32_t lastRampMs   = 0;

static void resetRamp()
{
  rampThrottle = 0.0f;
  rampSteer    = 0.0f;
  lastRampMs   = millis();
}

// Move `cur` toward `target`. Away from zero uses up-rate, toward zero uses down-rate.
// A sign change passes through zero first. upS/downS = 0 → instant.
static float rampToward(float cur, float target, float dt, float upS, float downS)
{
  bool accel = (cur >= 0.0f && target > cur) || (cur <= 0.0f && target < cur);
  float goal, maxStep;

  if (accel)
  {
    goal    = target;
    maxStep = (upS > 0.0f) ? dt / upS : 2.0f;
  }
  else
  {
    bool signFlip = (cur > 0.0f && target < 0.0f) || (cur < 0.0f && target > 0.0f);
    goal    = signFlip ? 0.0f : target;
    maxStep = (downS > 0.0f) ? dt / downS : 2.0f;
  }

  float delta = goal - cur;
  if (delta >  maxStep) delta =  maxStep;
  if (delta < -maxStep) delta = -maxStep;
  return cur + delta;
}

namespace manual {

bool isPayload() { return payloadMode; }

void setIdle(bool payloadRequest)
{
  resetRamp();
  payloadMode = payloadRequest;
}

void resetSubmode()
{
  payloadMode = false;
  resetRamp();
}

void computeCommand(float stickT, float stickS, bool payloadRequest,
                    float &throttle, float &steer)
{
  // Sub-mode change only when fully stopped (sticks centred, ramp settled)
  if (stickT == 0.0f && stickS == 0.0f &&
      rampThrottle == 0.0f && rampSteer == 0.0f)
    payloadMode = payloadRequest;

  if (payloadMode)
  {
    // PAYLOAD: linear, no ramp
    resetRamp();
    throttle = stickT;
    steer    = stickS;
    return;
  }

  // NORMAL: smooth inputs before the steering module
  uint32_t nowMs = millis();
  float dt = (nowMs - lastRampMs) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  lastRampMs = nowMs;

  bool skid = (cfg.steerType == STEER_SKID);
  float tUp = skid ? cfg.skid.rampUp : cfg.ack.rampUp;
  float tDn = skid ? cfg.skid.rampDn : cfg.ack.rampDn;

  rampThrottle = rampToward(rampThrottle, stickT, dt, tUp, tDn);

  if (skid)
  {
    // Skid yaw is ramped like the original firmware.
    rampSteer = rampToward(rampSteer, stickS, dt, cfg.skid.yawRampUp, cfg.skid.yawRampDn);
    steer = rampSteer;
  }
  else
  {
    // Ackermann steering is direct (servo follows the stick immediately).
    rampSteer = stickS;
    steer = stickS;
  }

  throttle = rampThrottle;
}

}  // namespace manual
