#include "telemetry.h"
#include "config.h"
#include "rover_config.h"

namespace telemetry {

void sendODM(const EncoderPacket &enc)
{
  Serial1.printf("$ODM,%ld,%ld,%lu\n",
                 enc.leftTicks, enc.rightTicks, enc.timestampMs);
}

void sendSTS(const Outputs &o, bool linkUp)
{
  Serial1.printf("$STS,%d,%d,%d,%d,%d\n",
                 o.autoMode ? 1 : 0,
                 o.armed    ? 1 : 0,
                 linkUp     ? 1 : 0,
                 o.led      ? 1 : 0,
                 o.deadMan  ? 1 : 0);
}

void sendOUT(const Outputs &o, bool linkUp, bool agxAlive,
             int ch1, int ch3, int ch5, int ch6, int ch8, int ch9)
{
  unsigned flags = (o.armed   ? 1u  : 0u) | (o.autoMode ? 2u : 0u) |
                   (o.deadMan ? 4u  : 0u) | (o.payload  ? 8u : 0u) |
                   (linkUp    ? 16u : 0u) | (agxAlive   ? 32u : 0u);
  unsigned bits  = (o.relayLeft ? 1u : 0u) | (o.relayRight ? 2u : 0u) |
                   (o.brakeLeft ? 4u : 0u) | (o.brakeRight ? 8u : 0u);
  if (!linkUp)
    ch1 = ch3 = ch5 = ch6 = ch8 = ch9 = 0;   // channels are meaningless without a link

  Serial1.printf("$OUT,%lu,%u,%.3f,%.3f,%u,%u,%u,%d,%d,%d,%d,%d,%d\n",
                 (unsigned long)millis(), flags,
                 (double)o.throttle, (double)o.yaw,
                 (unsigned)o.dacLeft, (unsigned)o.dacRight, bits,
                 ch1, ch3, ch5, ch6, ch8, ch9);
}

void sendCFG()
{
  const SkidParams &s = cfg.skid;
  Serial1.printf("$CFG,%d,%s,%d,%.3f,%.3f,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%s %s\n",
                 TELEMETRY_PROTO, FW_ID, s.mixerMode,
                 (double)s.outerBoost, (double)s.yawScale, AGX_TIMEOUT_MS,
                 (double)s.normPower, (double)s.normSpin,
                 (double)s.normTurn, (double)s.normBlend,
                 (double)s.rampUp, (double)s.rampDn,
                 (double)s.yawRampUp, (double)s.yawRampDn,
                 __DATE__, __TIME__);
}

}  // namespace telemetry
