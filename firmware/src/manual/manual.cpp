#include "manual.h"
#include "config.h"
#include <CRSFforArduino.hpp>

// ── CRSF instance + link status ──
static CRSFforArduino crsf(&Serial2, CRSF_RX_PIN, CRSF_TX_PIN);
static volatile bool  linkIsUp = false;
static void onLinkUp()   { linkIsUp = true; }
static void onLinkDown() { linkIsUp = false; }

// ── NORMAL sub-mode / ramp state ──
static bool     payloadMode  = false;   // latched sub-mode, default NORMAL
static float    rampThrottle = 0.0f;    // NORMAL-mode smoothed throttle
static float    rampYaw      = 0.0f;    // NORMAL-mode smoothed yaw
static uint32_t lastRampMs   = 0;

static void resetRamp()
{
  rampThrottle = 0.0f;
  rampYaw      = 0.0f;
  lastRampMs   = millis();
}

static float normalizeStick(int ch)
{
  if (ch >= CRSF_CENTER_HIGH)
    return (float)(ch - CRSF_CENTER_HIGH) / (CRSF_MAX - CRSF_CENTER_HIGH);
  if (ch <= CRSF_CENTER_LOW)
    return -(float)(CRSF_CENTER_LOW - ch) / (CRSF_CENTER_LOW - CRSF_MIN);
  return 0.0f;
}

// Move `cur` toward `target`. Moving away from zero uses the ramp-up rate,
// moving toward zero uses the ramp-down rate. A sign change always passes
// through zero first (slow down, then speed up the other way).
static float rampToward(float cur, float target, float dt,
                        float upS, float downS)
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
  return cur + delta;   // lands exactly on goal when within one step
}

namespace manual {

void begin()
{
  if (!crsf.begin())
  {
    Serial.println("[ERROR] CRSF init failed — check wiring on GPIO16/17");
    while (true) { delay(1000); }
  }
  crsf.setLinkUpCallback(onLinkUp);
  crsf.setLinkDownCallback(onLinkDown);
  Serial.println("[OK] CRSF initialised — waiting for RC link...");
}

void update()            { crsf.update(); }
bool isLinkUp()          { return linkIsUp; }
int  getChannel(int ch)  { return crsf.getChannel(ch); }
bool isPayload()         { return payloadMode; }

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

void computeCommand(int ch3, int ch1, bool payloadRequest,
                    float &throttle, float &yaw)
{
  ch3 = constrain(ch3, CRSF_MIN, CRSF_MAX);
  ch1 = constrain(ch1, CRSF_MIN, CRSF_MAX);
  float stickT = normalizeStick(ch3);
  float stickY = normalizeStick(ch1);

  // Sub-mode change while driving only when fully stopped (sticks centred)
  if (stickT == 0.0f && stickY == 0.0f &&
      rampThrottle == 0.0f && rampYaw == 0.0f)
    payloadMode = payloadRequest;

  if (payloadMode)
  {
    // PAYLOAD: original linear behaviour, no ramp
    resetRamp();
    throttle = stickT;
    yaw      = stickY;
  }
  else
  {
    // NORMAL: smooth stick inputs before the mixer
    uint32_t nowMs = millis();
    float dt = (nowMs - lastRampMs) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;          // guard against long gaps
    lastRampMs = nowMs;

    rampThrottle = rampToward(rampThrottle, stickT, dt,
                              NORMAL_RAMP_UP_S, NORMAL_RAMP_DOWN_S);
    rampYaw      = rampToward(rampYaw,      stickY, dt,
                              NORMAL_YAW_RAMP_UP_S, NORMAL_YAW_RAMP_DOWN_S);
    throttle = rampThrottle;
    yaw      = rampYaw;
  }
}

}  // namespace manual
