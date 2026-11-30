#pragma once
/*
  config_store — runtime configuration over NVS + USB serial.
  ===========================================================
  This is the SEAM for the desktop configurator. It currently implements the
  transport mechanism only; the actual parameter set is added in a later pass
  (the user supplies the parameter list). A fresh board with empty NVS behaves
  exactly like the compile-time defaults in config.h.

  Serial protocol (USB Serial, PC → ESP32 → PC), from rover-configurator-project.md:
    PING            → PONG
    SET <key> <val> → OK <key> <val>   | ERR <msg>
    GET <key>       → VAL <key> <val>   | ERR <msg>
    SAVE            → SAVED             (commits NVS)

  TODO(next pass):
    - Define the RoverConfig struct + parameter table (keys, types, defaults).
    - load() reads each key from NVS with its config.h default.
    - Register SET/GET handlers per key; wire values into the modules.
    - Decide config-mode vs always-on (USB Serial is shared with debug output).
*/
#include <Arduino.h>

namespace config_store {

  void begin();         // open NVS namespace + load config (defaults for now)
  void handleSerial();  // non-blocking: parse one line of commands if available
}
