#include "output/dac_internal/dac_internal.h"
#include "config.h"

namespace output {

void DacInternal::begin()
{
  dacWrite(INT_DAC_LEFT_PIN, 0);
  dacWrite(INT_DAC_RIGHT_PIN, 0);
  Serial.println("[OK] output: onboard DAC (GPIO25/26, 8-bit)");
}

void DacInternal::write(uint16_t left12, uint16_t right12)
{
  dacWrite(INT_DAC_LEFT_PIN,  (uint8_t)(left12  >> 4));   // 12-bit → 8-bit
  dacWrite(INT_DAC_RIGHT_PIN, (uint8_t)(right12 >> 4));
}

}  // namespace output
