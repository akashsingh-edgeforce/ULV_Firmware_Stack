#include "config_store.h"
#include <Preferences.h>

// NVS namespace for rover config (see rover-configurator-project.md).
static const char *NVS_NAMESPACE = "rover_cfg";

static Preferences prefs;

// USB-serial line assembler (non-blocking).
#define CFG_BUF_SIZE 96
static char    cfgBuf[CFG_BUF_SIZE];
static uint8_t cfgIdx = 0;

// Process one complete command line.
static void processLine(char *line)
{
  // Tokenize: command, then up to two arguments.
  char *cmd = strtok(line, " \t");
  if (cmd == nullptr) return;

  if (strcmp(cmd, "PING") == 0)
  {
    Serial.println("PONG");
  }
  else if (strcmp(cmd, "SAVE") == 0)
  {
    // No parameters registered yet — commit is a no-op but we ack the protocol.
    // TODO(next pass): prefs writes happen on SET; SAVE may trigger a reboot.
    Serial.println("SAVED");
  }
  else if (strcmp(cmd, "SET") == 0)
  {
    char *key = strtok(nullptr, " \t");
    char *val = strtok(nullptr, " \t");
    if (key == nullptr || val == nullptr)
      Serial.println("ERR SET requires <key> <value>");
    else
      Serial.printf("ERR unknown key %s\n", key);   // no params registered yet
  }
  else if (strcmp(cmd, "GET") == 0)
  {
    char *key = strtok(nullptr, " \t");
    if (key == nullptr)
      Serial.println("ERR GET requires <key>");
    else
      Serial.printf("ERR unknown key %s\n", key);
  }
  else
  {
    Serial.printf("ERR unknown command %s\n", cmd);
  }
}

namespace config_store {

void begin()
{
  // Open (and create if missing) the NVS namespace in read/write mode.
  prefs.begin(NVS_NAMESPACE, false);
  // TODO(next pass): load each registered parameter here, e.g.
  //   rover_width = prefs.getInt("rover_width", 450);
  prefs.end();
}

void handleSerial()
{
  while (Serial.available())
  {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (cfgIdx > 0)
      {
        cfgBuf[cfgIdx] = '\0';
        processLine(cfgBuf);
      }
      cfgIdx = 0;
    }
    else if (cfgIdx < CFG_BUF_SIZE - 1)
    {
      cfgBuf[cfgIdx++] = c;
    }
    else
    {
      cfgIdx = 0;   // overflow → drop line
    }
  }
}

}  // namespace config_store
