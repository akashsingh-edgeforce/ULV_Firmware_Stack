#include "autonomy/autonomy.h"
#include "config.h"

static float    agxThrottle     = 0.0f;
static float    agxYaw          = 0.0f;
static uint32_t agxLastPacketMs = 0;
static bool     agxAlive        = false;

#define AGX_BUF_SIZE 64
static char     agxBuf[AGX_BUF_SIZE];
static uint8_t  agxBufIdx = 0;

namespace autonomy {

void begin()
{
  Serial1.begin(AGX_BAUD, SERIAL_8N1, AGX_RX_PIN, AGX_TX_PIN);
  Serial.printf("[OK] AGX serial on GPIO%d(RX)/GPIO%d(TX) @ %d baud\n",
                AGX_RX_PIN, AGX_TX_PIN, AGX_BAUD);
}

void poll()
{
  while (Serial1.available())
  {
    char c = (char)Serial1.read();

    if (c == '\n' || c == '\r')
    {
      if (agxBufIdx > 0)
      {
        agxBuf[agxBufIdx] = '\0';

        if (agxBufIdx > 5 && strncmp(agxBuf, "$CMD,", 5) == 0)
        {
          float t, y;
          if (sscanf(agxBuf + 5, "%f,%f", &t, &y) == 2)
          {
            agxThrottle     = constrain(t, -1.0f, 1.0f);
            agxYaw          = constrain(y, -1.0f, 1.0f);
            agxLastPacketMs = millis();
          }
        }
      }
      agxBufIdx = 0;
    }
    else if (agxBufIdx < AGX_BUF_SIZE - 1)
    {
      agxBuf[agxBufIdx++] = c;
    }
    else
    {
      agxBufIdx = 0;
    }
  }

  agxAlive = (millis() - agxLastPacketMs < AGX_TIMEOUT_MS);
  if (!agxAlive)
  {
    agxThrottle = 0.0f;
    agxYaw      = 0.0f;
  }
}

float throttle() { return agxThrottle; }
float yaw()      { return agxYaw; }
bool  alive()    { return agxAlive; }

}  // namespace autonomy
