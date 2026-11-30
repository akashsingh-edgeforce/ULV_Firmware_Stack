#include "motors.h"
#include "config.h"
#include <SPI.h>

// MCP4922 16-bit command word:
//   bit 15   : channel (0 = A / left, 1 = B / right)
//   bit 14   : BUF  (1 = buffered Vref)
//   bit 13   : GA   (1 = 1x gain, 0 = 2x gain)
//   bit 12   : SHDN (1 = active, 0 = shutdown)
//   bits 11-0: 12-bit data
static void writeMCP4922(uint8_t channel, uint16_t value)
{
  uint16_t cmd = ((channel & 1) << 15)
               | (1 << 14)   // buffered
               | (1 << 13)   // 1x gain
               | (1 << 12)   // active
               | (value & 0x0FFF);
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAC_CS_PIN, LOW);
  SPI.transfer16(cmd);
  digitalWrite(DAC_CS_PIN, HIGH);
  SPI.endTransaction();
}

namespace motors {

void begin()
{
  // Direction relays
  pinMode(RELAY_LEFT_PIN,  OUTPUT);
  pinMode(RELAY_RIGHT_PIN, OUTPUT);
  digitalWrite(RELAY_LEFT_PIN,  RELAY_OFF);
  digitalWrite(RELAY_RIGHT_PIN, RELAY_OFF);

  // Brake relays — engaged at startup (safe)
  pinMode(BRAKE_LEFT_PIN,  OUTPUT);
  pinMode(BRAKE_RIGHT_PIN, OUTPUT);
  digitalWrite(BRAKE_LEFT_PIN,  RELAY_ON);
  digitalWrite(BRAKE_RIGHT_PIN, RELAY_ON);

  // LED relay — off at startup
  pinMode(LED_RELAY_PIN, OUTPUT);
  digitalWrite(LED_RELAY_PIN, RELAY_OFF);

  // MCP4922 external DAC via SPI
  pinMode(DAC_CS_PIN, OUTPUT);
  digitalWrite(DAC_CS_PIN, HIGH);
  SPI.begin(DAC_SPI_SCK, DAC_SPI_MISO, DAC_SPI_MOSI);  // MISO=-1 frees GPIO19
  writeMCP4922(0, 0);
  writeMCP4922(1, 0);

  // Beacon and buzzer — init AFTER SPI to reclaim GPIO19 from SPI MISO
  pinMode(BEACON_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BEACON_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

void apply(const Outputs &o)
{
  writeMCP4922(0, o.dacLeft);   // channel A → left motor
  writeMCP4922(1, o.dacRight);  // channel B → right motor
  digitalWrite(RELAY_LEFT_PIN,  o.relayLeft  ? RELAY_ON : RELAY_OFF);
  digitalWrite(RELAY_RIGHT_PIN, o.relayRight ? RELAY_ON : RELAY_OFF);
  digitalWrite(BRAKE_LEFT_PIN,  o.brakeLeft  ? RELAY_ON : RELAY_OFF);
  digitalWrite(BRAKE_RIGHT_PIN, o.brakeRight ? RELAY_ON : RELAY_OFF);
  digitalWrite(LED_RELAY_PIN,   o.led        ? RELAY_ON : RELAY_OFF);
}

void setBeacon(bool on) { digitalWrite(BEACON_PIN, on ? HIGH : LOW); }
void setBuzzer(bool on) { digitalWrite(BUZZER_PIN, on ? HIGH : LOW); }

}  // namespace motors
