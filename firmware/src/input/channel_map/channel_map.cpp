#include "input/channel_map/channel_map.h"
#include "rover_config.h"
#include "config.h"

// Symmetric deadband around an axis center (matches the original ±30 behaviour).
static const int AXIS_DEADBAND = 30;

// Normalize a raw channel value to -1..+1 using an axis calibration.
// Reproduces the original normalizeStick() when center/min/max = 992/174/1811.
static float axis(const AxisCal &a, input::Receiver &rx)
{
  if (a.ch == 0) return 0.0f;                 // unassigned
  int v = rx.raw(a.ch);
  if (v < a.min) v = a.min;
  if (v > a.max) v = a.max;

  int hi = a.center + AXIS_DEADBAND;
  int lo = a.center - AXIS_DEADBAND;
  float out;
  if (v >= hi && a.max > hi)
    out = (float)(v - hi) / (float)(a.max - hi);
  else if (v <= lo && lo > a.min)
    out = -(float)(lo - v) / (float)(lo - a.min);
  else
    out = 0.0f;

  return a.rev ? -out : out;
}

static bool sw(const SwitchCal &s, input::Receiver &rx)
{
  if (s.ch == 0) return false;                // unassigned → inactive
  int v = rx.raw(s.ch);
  return s.onHigh ? (v > s.thresh) : (v < s.thresh);
}

namespace channel_map {

float throttle(input::Receiver &rx) { return axis(cfg.throttle, rx); }
float steer(input::Receiver &rx)    { return axis(cfg.steer,    rx); }
bool  arm(input::Receiver &rx)      { return sw(cfg.arm,     rx); }
bool  mode(input::Receiver &rx)     { return sw(cfg.mode,    rx); }
bool  deadman(input::Receiver &rx)  { return sw(cfg.deadman, rx); }
bool  led(input::Receiver &rx)      { return sw(cfg.led,     rx); }
bool  payload(input::Receiver &rx)  { return sw(cfg.payload, rx); }

}  // namespace channel_map
