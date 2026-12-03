#pragma once
/*
  Pin map — Main controller: ESP32-S3 (PLACEHOLDER)
  =================================================
  ⚠ TODO: copied from the DevKit map so the `s3` build env compiles. NOT validated for
  the ESP32-S3 (different GPIO/strapping; onboard DAC does NOT exist on the S3, so the
  internal-DAC output mode is unsupported there). Revalidate before flashing an S3.
*/

// ── Common pins ──
#define CRSF_RX_PIN       16
#define CRSF_TX_PIN       17
#define RELAY_LEFT_PIN    27
#define BRAKE_LEFT_PIN    13
#define LED_RELAY_PIN     14
#define BUZZER_PIN        19
#define BEACON_PIN        32
#define AGX_RX_PIN         4
#define AGX_TX_PIN        33
#define I2C_SDA           21
#define I2C_SCL           22

// ── EXTERNAL-DAC profile ──
#define EXT_DAC_CS_PIN     5
#define EXT_DAC_SCK_PIN   18
#define EXT_DAC_MOSI_PIN  23
#define EXT_DAC_MISO_PIN  -1
#define EXT_RELAY_RIGHT_PIN 25
#define EXT_BRAKE_RIGHT_PIN 26
#define EXT_SERVO_PIN      2

// ── INTERNAL-DAC profile (NOT available on S3 — placeholder values) ──
#define INT_DAC_LEFT_PIN  25
#define INT_DAC_RIGHT_PIN 26
#define INT_RELAY_RIGHT_PIN 5
#define INT_BRAKE_RIGHT_PIN 18
#define INT_SERVO_PIN     23
