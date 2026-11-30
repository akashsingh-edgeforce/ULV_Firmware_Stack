/*
  ROVER — Manual + Autonomous Control (RadioMaster Pocket)
  =========================================================
  Modular refactor of ESP_32_older_Code/rover_ESP32_pocket_final_with_payload.
  Behavior is identical to the original single-file firmware; the logic is split
  into responsibility modules and orchestrated here.

    manual      — CRSF/RC input + NORMAL ramp + PAYLOAD sub-mode
    autonomous  — Jetson AGX serial ($CMD) + 500ms watchdog
    safety      — arm + dead-man / agxAlive movement gate
    mixer       — differential tank-drive mix (+ NORMAL power cap)
    motors      — MCP4922 DAC + direction/brake/LED relays + beacon/buzzer
    encoders    — I2C master read of the encoder ESP32
    telemetry   — $ODM / $STS to AGX
    config_store— NVS + SET/SAVE/PING serial protocol (configurator seam)

  See docs/ for pin map, serial protocol, and architecture.
*/
#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "manual/manual.h"
#include "autonomous/autonomous.h"
#include "safety/safety.h"
#include "mixer/mixer.h"
#include "motors/motors.h"
#include "encoders/encoders.h"
#include "telemetry/telemetry.h"
#include "config_store/config_store.h"

// ── Loop timers ──
static uint32_t lastI2CRead = 0;
static uint32_t lastODMSend = 0;
static uint32_t lastSTSSend = 0;
static uint32_t lastPrint   = 0;

// Safety gate → source select → differential mix → outputs.
static Outputs computeOutputs(int ch3, int ch1, int ch5, int ch6,
                              int ch7, int ch8, int ch9)
{
  Outputs o = {};
  o.drive      = MODE_STOP;
  o.brakeLeft  = true;
  o.brakeRight = true;

  // ── Toggle switches ──
  o.armed    = (ch8 > SWITCH_THRESH);
  o.autoMode = (ch5 > SWITCH_THRESH);
  o.deadMan  = (ch9 > SWITCH_THRESH);
  o.led      = (ch7 > SWITCH_THRESH);
  bool payloadRequest = (ch6 > SWITCH_THRESH);   // anything else → NORMAL

  // ── Can we move? ──
  bool canMove = safety::canMove(o.armed, o.autoMode, o.deadMan,
                                 autonomous::alive());

  // Manual not driving → safe to change sub-mode, restart ramp from zero
  if (!canMove || o.autoMode)
    manual::setIdle(payloadRequest);
  o.payload = manual::isPayload();

  if (!canMove)
    return o;   // brakes ON, DACs zero, direction relays OFF

  // ── Source select ──
  float throttle, yaw;
  if (o.autoMode)
  {
    throttle = autonomous::throttle();   // from AGX serial
    yaw      = autonomous::yaw();
  }
  else
  {
    manual::computeCommand(ch3, ch1, payloadRequest, throttle, yaw);
    o.payload = manual::isPayload();
  }

  // ── Differential mix (NORMAL cap only in manual NORMAL sub-mode) ──
  bool applyNormalCap = (!o.autoMode && !o.payload);
  mixer::compute(throttle, yaw, applyNormalCap, o);

  return o;
}

// ────────────────────────────────────────────────────────────────────
void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("==================================================");
  Serial.println("ROVER — Manual + Autonomous (RadioMaster Pocket)");
  Serial.println("==================================================");
  Serial.println("CH3/1 : throttle + yaw (tank-drive mix)");
  Serial.println("CH5   : MAN/AUTO   CH7: LED   CH8: ARM/DISARM");
  Serial.println("CH9   : dead man's switch (manual mode)");
  Serial.println("AUTO  : AGX serial on Serial1 ($CMD,t,y packets)");
  Serial.println("Safety: ARM + (dead man | AGX alive) → move.");

  motors::begin();        // relays safe (brakes ON), DAC zeroed, indicators off
  autonomous::begin();    // AGX serial link (Serial1)
  encoders::begin();      // I2C master
  config_store::begin();  // NVS load (defaults for now)
  manual::begin();        // CRSF (halts on failure) — last, like the original
}

// ────────────────────────────────────────────────────────────────────
void loop()
{
  manual::update();          // pump CRSF
  autonomous::poll();        // parse AGX $CMD + watchdog
  config_store::handleSerial();

  // Read encoder data from slave ESP32 at 20 Hz
  uint32_t now_i2c = millis();
  if (now_i2c - lastI2CRead >= I2C_READ_INTERVAL)
  {
    encoders::read();
    lastI2CRead = now_i2c;
  }

  // Send encoder data to AGX at 20 Hz
  if (now_i2c - lastODMSend >= ODM_SEND_INTERVAL)
  {
    if (encoders::connected())
      telemetry::sendODM(encoders::data());
    lastODMSend = now_i2c;
  }

  // Safe defaults: stopped, brakes on
  Outputs out = {};
  out.drive      = MODE_STOP;
  out.brakeLeft  = true;
  out.brakeRight = true;

  int ch3 = 992, ch1 = 992, ch5 = 191, ch6 = 191, ch7 = 1004, ch8 = 1792, ch9 = 191;

  if (manual::isLinkUp())
  {
    ch3 = manual::getChannel(3);
    ch1 = manual::getChannel(1);
    ch5 = manual::getChannel(5);
    ch6 = manual::getChannel(6);
    ch7 = manual::getChannel(7);
    ch8 = manual::getChannel(8);
    ch9 = manual::getChannel(9);
    out = computeOutputs(ch3, ch1, ch5, ch6, ch7, ch8, ch9);
  }
  else
  {
    // Link lost → back to NORMAL, ramp restarts from zero
    manual::resetSubmode();
  }

  motors::apply(out);

  // Send status telemetry to AGX at 5 Hz
  if (millis() - lastSTSSend >= STS_SEND_INTERVAL)
  {
    telemetry::sendSTS(out, manual::isLinkUp());
    lastSTSSend = millis();
  }

  // Beacon: ON when armed, OFF when disarmed or link lost
  motors::setBeacon(manual::isLinkUp() && out.armed);

  // Buzzer: beep 1s ON / 1s OFF in AUTO mode only
  if (manual::isLinkUp() && out.autoMode)
    motors::setBuzzer(((millis() / 1000) % 2) == 0);
  else
    motors::setBuzzer(false);

  uint32_t now = millis();
  if (now - lastPrint >= PRINT_INTERVAL_MS)
  {
    lastPrint = now;

    if (!manual::isLinkUp())
    {
      Serial.println("[WARN] No RC link — brakes ON, LED OFF");
      return;
    }

    const char *driveName;
    switch (out.drive)
    {
      case MODE_FWD:    driveName = "FWD  "; break;
      case MODE_REV:    driveName = "REV  "; break;
      case MODE_FWD_L:  driveName = "FWD-L"; break;
      case MODE_FWD_R:  driveName = "FWD-R"; break;
      case MODE_REV_L:  driveName = "REV-L"; break;
      case MODE_REV_R:  driveName = "REV-R"; break;
      case MODE_SPIN_L: driveName = "SPINL"; break;
      case MODE_SPIN_R: driveName = "SPINR"; break;
      default:          driveName = "STOP "; break;
    }

    float vL = 3.3f * out.dacLeft  / 4095.0f;
    float vR = 3.3f * out.dacRight / 4095.0f;

    Serial.printf("%s %s %s %s [%s] L=%4u(%.2fV) R=%4u(%.2fV) dirL=%d dirR=%d brk=%d led=%d",
                  out.armed    ? "ARM " : "DSRM",
                  out.autoMode ? "AUTO" : "MAN ",
                  out.autoMode ? "   " : (out.payload ? "PLD" : "NRM"),
                  (!out.autoMode && out.deadMan) ? "DM" : "  ",
                  driveName,
                  out.dacLeft,  vL,
                  out.dacRight, vR,
                  out.relayLeft  ? 1 : 0,
                  out.relayRight ? 1 : 0,
                  out.brakeLeft ? 1 : 0,
                  out.led ? 1 : 0);

    if (out.autoMode)
      Serial.printf("  AGX:%s t=%.2f y=%.2f",
                    autonomous::alive() ? "OK" : "DEAD",
                    autonomous::throttle(), autonomous::yaw());

    if (encoders::connected())
      Serial.printf("  ENC: L=%ld R=%ld t=%lu",
                    encoders::data().leftTicks, encoders::data().rightTicks,
                    encoders::data().timestampMs);
    else
      Serial.print("  ENC:NONE");

    Serial.println();
  }
}
