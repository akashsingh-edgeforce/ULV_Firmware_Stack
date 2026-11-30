#pragma once
/*
  Pin map — Main controller: ESP32-S3 (PLACEHOLDER)
  =================================================
  ⚠ TODO: These are copied from the DevKit map so the `s3` build env compiles.
  They are NOT validated for the ESP32-S3 — GPIO numbering and strapping pins
  differ. Revalidate every pin against the S3 datasheet and your board before
  flashing an S3. Do not run hardware on this map until reviewed.
*/

// ── RC receiver (CRSF on Serial2) ──
#define CRSF_RX_PIN       16
#define CRSF_TX_PIN       17

// ── MCP4922 dual DAC (SPI) ──
#define DAC_CS_PIN         5
#define DAC_SPI_SCK       18
#define DAC_SPI_MOSI      23
#define DAC_SPI_MISO      -1

// ── Direction / brake / LED relays ──
#define RELAY_LEFT_PIN    27
#define RELAY_RIGHT_PIN   25
#define BRAKE_LEFT_PIN    13
#define BRAKE_RIGHT_PIN   26
#define LED_RELAY_PIN     14

// ── Indicators ──
#define BUZZER_PIN        19
#define BEACON_PIN        32

// ── Jetson AGX link (Serial1) ──
#define AGX_RX_PIN         4
#define AGX_TX_PIN        33

// ── I2C master (encoder ESP32 slave) ──
#define I2C_SDA           21
#define I2C_SCL           22
