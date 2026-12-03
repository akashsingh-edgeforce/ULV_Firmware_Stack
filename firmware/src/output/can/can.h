#pragma once
/*
  Can — CAN-bus output driver. PROVISION ONLY: not implemented yet.
  Selecting output_mode = CAN logs a warning and drives nothing (safe no-op), so the
  wiring/UI option exists for future work (ESP32 TWAI) without any motion.
*/
#include "output/output.h"

namespace output {

class Can : public Driver {
public:
  void begin() override;
  void write(uint16_t left12, uint16_t right12) override;
};

}  // namespace output
