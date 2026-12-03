#pragma once
/*
  Pin map — Main controller: ESP32 DevKit (esp32dev)

  Two output-mode PROFILES share most pins. Output mode is chosen at runtime (NVS),
  so BOTH profiles are defined here; actuators/output resolve the active pins from
  cfg.outputMode at boot.

  - EXTERNAL DAC (default, = original firmware): MCP4922 over SPI; right dir/brake on 25/26.
  - INTERNAL DAC: onboard DAC on GPIO25/26 (fixed by silicon), so the SPI pins (5/18/23)
    are free and the displaced right dir/brake + the steering servo move onto them.

  NOTE: GPIO12 is a strapping pin — must be LOW at boot. GPIO2/15 are also strapping pins.
*/

// ── Common pins (both profiles) ──
#define CRSF_RX_PIN       16    // RC receiver RX (CRSF or SBUS) on Serial2
#define CRSF_TX_PIN       17    // CRSF telemetry back to receiver
#define RELAY_LEFT_PIN    27    // LEFT direction relay
#define BRAKE_LEFT_PIN    13    // LEFT brake relay
#define LED_RELAY_PIN     14    // LED relay
#define BUZZER_PIN        19    // buzzer (AUTO beep)
#define BEACON_PIN        32    // beacon (armed)
#define AGX_RX_PIN         4    // AGX Serial1 RX
#define AGX_TX_PIN        33    // AGX Serial1 TX
#define I2C_SDA           21
#define I2C_SCL           22

// ── EXTERNAL-DAC profile (output_mode = 0) ──
#define EXT_DAC_CS_PIN     5    // MCP4922 chip-select (SPI)
#define EXT_DAC_SCK_PIN   18
#define EXT_DAC_MOSI_PIN  23
#define EXT_DAC_MISO_PIN  -1    // unused (frees GPIO19 for buzzer)
#define EXT_RELAY_RIGHT_PIN 25  // RIGHT direction relay
#define EXT_BRAKE_RIGHT_PIN 26  // RIGHT brake relay
#define EXT_SERVO_PIN      2    // steering servo (tentative; strapping pin — verify)

// ── INTERNAL-DAC profile (output_mode = 1) ──
#define INT_DAC_LEFT_PIN  25    // onboard DAC1 (left speed)
#define INT_DAC_RIGHT_PIN 26    // onboard DAC2 (right speed)
#define INT_RELAY_RIGHT_PIN 5   // RIGHT direction relay (reuses freed SPI CS)
#define INT_BRAKE_RIGHT_PIN 18  // RIGHT brake relay (reuses freed SPI SCK)
#define INT_SERVO_PIN     23    // steering servo (reuses freed SPI MOSI)
