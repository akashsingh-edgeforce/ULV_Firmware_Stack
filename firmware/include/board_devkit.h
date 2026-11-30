#pragma once
/*
  Pin map — Main controller: ESP32 DevKit (esp32dev)
  Values are identical to the original working firmware
  (ESP_32_older_Code/rover_ESP32_pocket_final_with_payload).

  NOTE: GPIO12 is a strapping pin — must be LOW at boot. Ensure the relay
  module does not pull it HIGH at power-on.
*/

// ── RC receiver (CRSF on Serial2) ──
#define CRSF_RX_PIN       16    // RP1 TX  → ESP32
#define CRSF_TX_PIN       17    // ESP32  → RP1 (telemetry)

// ── MCP4922 dual DAC (SPI) ──
#define DAC_CS_PIN         5    // chip-select (active LOW)
#define DAC_SPI_SCK       18
#define DAC_SPI_MOSI      23
#define DAC_SPI_MISO      -1    // unused (frees GPIO19 for the buzzer)

// ── Direction / brake / LED relays ──
#define RELAY_LEFT_PIN    27    // LEFT  direction relay
#define RELAY_RIGHT_PIN   25    // RIGHT direction relay
#define BRAKE_LEFT_PIN    13    // LEFT  brake relay
#define BRAKE_RIGHT_PIN   26    // RIGHT brake relay
#define LED_RELAY_PIN     14    // LED on/off relay

// ── Indicators ──
#define BUZZER_PIN        19    // beeps in AUTO mode (SPI MISO freed to -1)
#define BEACON_PIN        32    // ON when armed

// ── Jetson AGX link (Serial1) ──
#define AGX_RX_PIN         4    // ESP32 RX ← AGX TX
#define AGX_TX_PIN        33    // ESP32 TX → AGX RX

// ── I2C master (encoder ESP32 slave) ──
#define I2C_SDA           21
#define I2C_SCL           22
