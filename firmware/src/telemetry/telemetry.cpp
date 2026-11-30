#include "telemetry.h"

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

}  // namespace telemetry
