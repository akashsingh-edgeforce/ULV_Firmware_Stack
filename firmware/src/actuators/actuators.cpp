#include "actuators/actuators.h"
#include "rover_config.h"
#include "config.h"

static output::Driver *driver = nullptr;

// Resolved pins (mode-dependent)
static int  relayRightPin;
static int  brakeRightPin;
static int  servoPin;
static bool servoEnabled = false;

static int  relayOn;   // active level for relays (from cfg.relayActiveHigh)
static int  relayOff;

static inline void relayWrite(int pin, bool on) { digitalWrite(pin, on ? relayOn : relayOff); }

namespace actuators {

void begin(output::Driver *drv)
{
  driver = drv;

  relayOn  = cfg.relayActiveHigh ? HIGH : LOW;
  relayOff = cfg.relayActiveHigh ? LOW  : HIGH;

  // Mode-dependent pins: internal DAC frees the SPI pins for the displaced signals.
  bool internal = (cfg.outputMode == OUT_INT_DAC);
  relayRightPin = internal ? INT_RELAY_RIGHT_PIN : EXT_RELAY_RIGHT_PIN;
  brakeRightPin = internal ? INT_BRAKE_RIGHT_PIN : EXT_BRAKE_RIGHT_PIN;
  servoPin      = internal ? INT_SERVO_PIN       : EXT_SERVO_PIN;

  // Direction relays
  pinMode(RELAY_LEFT_PIN, OUTPUT);
  pinMode(relayRightPin,  OUTPUT);
  relayWrite(RELAY_LEFT_PIN, false);
  relayWrite(relayRightPin,  false);

  // Brake relays — engaged at startup (safe)
  pinMode(BRAKE_LEFT_PIN, OUTPUT);
  pinMode(brakeRightPin,  OUTPUT);
  relayWrite(BRAKE_LEFT_PIN, true);
  relayWrite(brakeRightPin,  true);

  // LED relay — off
  pinMode(LED_RELAY_PIN, OUTPUT);
  relayWrite(LED_RELAY_PIN, false);

  // Output driver (external/internal DAC, or CAN stub)
  if (driver) driver->begin();

  // Steering servo (Ackermann only) — LEDC 50 Hz PWM
  servoEnabled = (cfg.steerType == STEER_ACKERMANN);
  if (servoEnabled)
  {
    ledcAttach(servoPin, SERVO_LEDC_FREQ_HZ, SERVO_LEDC_BITS);
    // center the servo at startup
    uint32_t duty = (uint32_t)cfg.ack.srvCenterUs * ((1UL << SERVO_LEDC_BITS) - 1) / 20000UL;
    ledcWrite(servoPin, duty);
    Serial.printf("[OK] steering servo on GPIO%d (LEDC %dHz)\n", servoPin, SERVO_LEDC_FREQ_HZ);
  }

  // Beacon and buzzer
  pinMode(BEACON_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BEACON_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

void apply(const Outputs &o)
{
  if (driver) driver->write(o.dacLeft, o.dacRight);

  relayWrite(RELAY_LEFT_PIN, o.relayLeft);
  relayWrite(relayRightPin,  o.relayRight);
  relayWrite(BRAKE_LEFT_PIN, o.brakeLeft);
  relayWrite(brakeRightPin,  o.brakeRight);
  relayWrite(LED_RELAY_PIN,  o.led);

  if (servoEnabled)
  {
    uint32_t duty = (uint32_t)o.steerServoUs * ((1UL << SERVO_LEDC_BITS) - 1) / 20000UL;
    ledcWrite(servoPin, duty);
  }
}

void setBeacon(bool on) { digitalWrite(BEACON_PIN, on ? HIGH : LOW); }
void setBuzzer(bool on) { digitalWrite(BUZZER_PIN, on ? HIGH : LOW); }

}  // namespace actuators
