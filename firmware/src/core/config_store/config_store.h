#pragma once
/*
  config_store — runtime configuration over NVS + USB serial.
  ===========================================================
  Defines the global `cfg` (RoverConfig), loads it from NVS at boot (falling back to the
  config.h defaults), and serves the configurator protocol on USB Serial.

  Protocol (see docs/SERIAL_PROTOCOL.md):
    PING            → PONG
    DUMP            → "<key> <value>" for every param, then END
    GET <key>       → VAL <key> <value>   | ERR ...
    SET <key> <val> → OK <key> <val>      | ERR ...   (persists to NVS immediately)
    SAVE            → SAVED                (no-op ack; SET already persists)
    RAW             → RAW <c1..c16> <link> (live raw channel snapshot, for assignment)
    REBOOT          → REBOOTING + restart (needed to apply selector changes)

  Tuning params (mixer/ackermann/channel-map) are read live from `cfg` each loop, so
  they apply immediately. The selectors (steer_type/tx_type/output_mode) bind the active
  modules at boot, so changing them needs a REBOOT.
*/
#include <Arduino.h>
#include "input/receiver.h"

namespace config_store {

  void begin();                                 // load cfg from NVS (defaults from config.h)
  void setReceiver(input::Receiver *rx);        // bind the active receiver for the RAW command
  void handleSerial();                          // non-blocking: parse one line of commands if available
}
