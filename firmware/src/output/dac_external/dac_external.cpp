#include "output/dac_external/dac_external.h"
#include "config.h"
#include <SPI.h>

// MCP4922 16-bit command word:
//   bit15 channel (0=A/left,1=B/right) · bit14 BUF · bit13 GA(1x) · bit12 SHDN(active) · 11-0 data
static void writeMCP4922(uint8_t channel, uint16_t value)
{
  uint16_t cmd = ((channel & 1) << 15) | (1 << 14) | (1 << 13) | (1 << 12) | (value & 0x0FFF);
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(EXT_DAC_CS_PIN, LOW);
  SPI.transfer16(cmd);
  digitalWrite(EXT_DAC_CS_PIN, HIGH);
  SPI.endTransaction();
}

namespace output {

void DacExternal::begin()
{
  pinMode(EXT_DAC_CS_PIN, OUTPUT);
  digitalWrite(EXT_DAC_CS_PIN, HIGH);
  SPI.begin(EXT_DAC_SCK_PIN, EXT_DAC_MISO_PIN, EXT_DAC_MOSI_PIN);  // MISO=-1 frees GPIO19
  writeMCP4922(0, 0);
  writeMCP4922(1, 0);
  Serial.println("[OK] output: external MCP4922 DAC (SPI, 12-bit)");
}

void DacExternal::write(uint16_t left12, uint16_t right12)
{
  writeMCP4922(0, left12  & 0x0FFF);
  writeMCP4922(1, right12 & 0x0FFF);
}

}  // namespace output
