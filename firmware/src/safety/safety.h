#pragma once
/*
  safety — the movement-permission gate.
  Movement requires: armed AND (AUTO: agxAlive | MANUAL: dead-man pressed).
  RC-link loss is handled upstream (no link → nothing is evaluated → full stop).
*/
#include <Arduino.h>

namespace safety {

  bool canMove(bool armed, bool autoMode, bool deadMan, bool agxAlive);
}
