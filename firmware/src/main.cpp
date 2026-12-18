/*
  ROVER — Multi-configuration firmware (skid/ackermann · CRSF/SBUS · ext/int DAC/CAN)
  ====================================================================================
  One firmware. At boot it loads cfg from NVS and binds the active receiver, output
  driver and steering module from the selectors (steer_type / tx_type / output_mode).
  Defaults (empty NVS) reproduce the original: skid + CRSF + external DAC.

  Layers:  input/ (receiver + channel_map + manual shaping) · autonomy/ (AGX $CMD) ·
           core/ (safety + config_store) · steering/ (skid|ackermann) ·
           output/ (ext|int DAC|can) · actuators/ (relays/servo) · odometry/ · telemetry/
  See docs/ARCHITECTURE.md, PINMAP.md, SERIAL_PROTOCOL.md.
*/
#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "rover_config.h"

#include "core/config_store/config_store.h"
#include "core/safety/safety.h"

#include "input/receiver.h"
#include "input/crsf_receiver/crsf_receiver.h"
#include "input/sbus_receiver/sbus_receiver.h"
#include "input/ibus_receiver/ibus_receiver.h"
#include "input/channel_map/channel_map.h"
#include "input/manual/manual.h"

#include "autonomy/autonomy.h"

#include "steering/steering.h"
#include "steering/skid/skid.h"
#include "steering/ackermann/ackermann.h"

#include "output/output.h"
#include "output/dac_external/dac_external.h"
#include "output/dac_internal/dac_internal.h"
#include "output/can/can.h"

#include "actuators/actuators.h"
#include "odometry/odometry.h"
#include "telemetry/telemetry.h"

// ── Concrete instances (one of each; the active one is selected at boot) ──
static input::CrsfReceiver crsfRx;
static input::SbusReceiver sbusRx;
static input::IbusReceiver ibusRx;
static input::Receiver    *rx = nullptr;

static steering::Skid       skidSteer;
static steering::Ackermann  ackSteer;
static steering::Steering  *steer = nullptr;

static output::DacExternal dacExt;
static output::DacInternal dacInt;
static output::Can         canOut;
static output::Driver     *outDrv = nullptr;

// ── Loop timers ──
static uint32_t lastI2CRead = 0;
static uint32_t lastODMSend = 0;
static uint32_t lastSTSSend = 0;
static uint32_t lastOUTSend = 0;
static uint32_t lastCFGSend = 0;
static uint32_t lastPrint   = 0;

// Safety gate → source select → steering mix → outputs.
static Outputs computeOutputs()
{
  Outputs o = {};
  o.drive      = MODE_STOP;
  o.brakeLeft  = true;
  o.brakeRight = true;

  o.armed    = channel_map::arm(*rx);
  o.autoMode = channel_map::mode(*rx);
  o.deadMan  = channel_map::deadman(*rx);
  o.led      = channel_map::led(*rx);
  bool payloadRequest = channel_map::payload(*rx);

  bool canMove = safety::canMove(o.armed, o.autoMode, o.deadMan, autonomy::alive());

  if (!canMove || o.autoMode)
    manual::setIdle(payloadRequest);
  o.payload = manual::isPayload();

  if (!canMove)
    return o;

  float throttle, steerVal;
  if (o.autoMode)
  {
    throttle = autonomy::throttle();
    steerVal = autonomy::yaw();
  }
  else
  {
    float stickT = channel_map::throttle(*rx);
    float stickS = channel_map::steer(*rx);
    manual::computeCommand(stickT, stickS, payloadRequest, throttle, steerVal);
    o.payload = manual::isPayload();
  }

  o.throttle = throttle;   // [telemetry] record the values entering the mixer for $OUT
  o.yaw      = steerVal;

  steer->compute(throttle, steerVal, o.payload, o.autoMode, o);
  return o;
}

// ────────────────────────────────────────────────────────────────────
void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("==================================================");
  Serial.println("ROVER — Multi-config firmware");
  Serial.println("==================================================");

  config_store::begin();   // load cfg from NVS (defaults from config.h)

  // Bind active modules from selectors
  switch (cfg.txType)
  {
    case TX_SBUS: rx = &sbusRx; break;
    case TX_IBUS: rx = &ibusRx; break;
    default:      rx = &crsfRx; break;
  }
  steer  = (cfg.steerType == STEER_ACKERMANN) ? (steering::Steering*)&ackSteer
                                              : (steering::Steering*)&skidSteer;
  switch (cfg.outputMode)
  {
    case OUT_INT_DAC: outDrv = &dacInt; break;
    case OUT_CAN:     outDrv = &canOut; break;
    default:          outDrv = &dacExt; break;
  }

  Serial.printf("Steering=%s  TX=%s  Output=%s\n",
                (cfg.steerType == STEER_ACKERMANN) ? "ACKERMANN" : "SKID",
                (cfg.txType == TX_SBUS) ? "SBUS" :
                (cfg.txType == TX_IBUS) ? "IBUS" : "CRSF",
                (cfg.outputMode == OUT_INT_DAC) ? "INT_DAC" :
                (cfg.outputMode == OUT_CAN) ? "CAN" : "EXT_DAC");

  config_store::setReceiver(rx);   // enable the RAW channel-monitor command
  actuators::begin(outDrv);   // output driver + relays (safe) + servo
  autonomy::begin();          // AGX serial (Serial1)
  odometry::begin();          // I2C master
  rx->begin();                // receiver (CRSF halts on failure)

  // Start $OUT 25 ms out of phase with $ODM so the two 20 Hz lines are not
  // sent in the same loop pass (keeps each burst inside the UART FIFO).
  lastOUTSend = millis() - OUT_SEND_INTERVAL / 2;
  lastCFGSend = millis();
}

// ────────────────────────────────────────────────────────────────────
void loop()
{
  rx->update();
  autonomy::poll();
  config_store::handleSerial();

  uint32_t now_i2c = millis();
  if (now_i2c - lastI2CRead >= I2C_READ_INTERVAL)
  {
    odometry::read();
    lastI2CRead = now_i2c;
  }
  if (now_i2c - lastODMSend >= ODM_SEND_INTERVAL)
  {
    if (odometry::connected())
      telemetry::sendODM(odometry::data());
    lastODMSend = now_i2c;
  }

  Outputs out = {};
  out.drive      = MODE_STOP;
  out.brakeLeft  = true;
  out.brakeRight = true;

  if (rx->linkUp())
  {
    out = computeOutputs();
  }
  else
  {
    manual::resetSubmode();   // link lost → NORMAL, ramp zero
  }

  actuators::apply(out);

  if (millis() - lastSTSSend >= STS_SEND_INTERVAL)
  {
    telemetry::sendSTS(out, rx->linkUp());
    lastSTSSend = millis();
  }

  // $OUT (20 Hz): motor/mixer state + raw RC channels. $CFG (1 Hz): tuning constants.
  // Read-only reports to the Jetson — they change no output or safety behaviour.
  if (millis() - lastOUTSend >= OUT_SEND_INTERVAL)
  {
    telemetry::sendOUT(out, rx->linkUp(), autonomy::alive(),
                       rx->raw(1), rx->raw(3), rx->raw(5),
                       rx->raw(6), rx->raw(8), rx->raw(9));
    lastOUTSend = millis();
  }
  if (millis() - lastCFGSend >= CFG_SEND_INTERVAL)
  {
    telemetry::sendCFG();
    lastCFGSend = millis();
  }

  actuators::setBeacon(rx->linkUp() && out.armed);

  if (rx->linkUp() && out.autoMode)
    actuators::setBuzzer(((millis() / 1000) % 2) == 0);
  else
    actuators::setBuzzer(false);

  uint32_t now = millis();
  if (now - lastPrint >= PRINT_INTERVAL_MS)
  {
    lastPrint = now;

    if (!rx->linkUp())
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

    Serial.printf("%s %s %s %s [%s] L=%4u R=%4u dirL=%d dirR=%d brk=%d led=%d",
                  out.armed    ? "ARM " : "DSRM",
                  out.autoMode ? "AUTO" : "MAN ",
                  out.autoMode ? "   " : (out.payload ? "PLD" : "NRM"),
                  (!out.autoMode && out.deadMan) ? "DM" : "  ",
                  driveName,
                  out.dacLeft, out.dacRight,
                  out.relayLeft  ? 1 : 0,
                  out.relayRight ? 1 : 0,
                  out.brakeLeft  ? 1 : 0,
                  out.led ? 1 : 0);

    if (cfg.steerType == STEER_ACKERMANN)
      Serial.printf("  SRV=%uus", out.steerServoUs);

    if (out.autoMode)
      Serial.printf("  AGX:%s t=%.2f y=%.2f",
                    autonomy::alive() ? "OK" : "DEAD",
                    autonomy::throttle(), autonomy::yaw());

    if (odometry::connected())
      Serial.printf("  ENC: L=%ld R=%ld t=%lu",
                    odometry::data().leftTicks, odometry::data().rightTicks,
                    odometry::data().timestampMs);
    else
      Serial.print("  ENC:NONE");

    Serial.println();
  }
}
