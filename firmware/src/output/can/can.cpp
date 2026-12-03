#include "output/can/can.h"

namespace output {

void Can::begin()
{
  Serial.println("[WARN] output: CAN selected — PROVISION ONLY, not implemented. No drive output.");
  // TODO(future): init ESP32 TWAI (CAN) controller — pins, bitrate, motor-controller IDs.
}

void Can::write(uint16_t /*left12*/, uint16_t /*right12*/)
{
  // No-op until CAN is implemented.
}

}  // namespace output
