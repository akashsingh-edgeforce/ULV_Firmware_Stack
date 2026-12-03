#include "core/safety/safety.h"

namespace safety {

bool canMove(bool armed, bool autoMode, bool deadMan, bool agxAlive)
{
  bool m = armed;
  if (autoMode)
    m = m && agxAlive;    // auto needs AGX alive
  else
    m = m && deadMan;     // manual needs dead man pressed
  return m;
}

}  // namespace safety
