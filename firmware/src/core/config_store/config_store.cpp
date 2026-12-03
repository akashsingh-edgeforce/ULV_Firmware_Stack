#include "core/config_store/config_store.h"
#include "rover_config.h"
#include "config.h"
#include <Preferences.h>

// ── Global runtime config ──
RoverConfig cfg;

static const char *NVS_NS = "rover_cfg";
static Preferences prefs;

// Active receiver, bound at boot, used by the RAW command (channel assignment aid).
static input::Receiver *g_rx = nullptr;

// ── Parameter registry: NVS key (≤15 chars) → type + pointer into cfg ──
enum PType { P_U8, P_I16, P_U16, P_F32, P_BOOL };
struct Param { const char *key; PType type; void *ptr; };

static const Param PARAMS[] = {
  {"steer_type",  P_U8,   &cfg.steerType},
  {"tx_type",     P_U8,   &cfg.txType},
  {"output_mode", P_U8,   &cfg.outputMode},

  {"thr_ch",  P_U8,   &cfg.throttle.ch}, {"thr_ctr", P_I16, &cfg.throttle.center},
  {"thr_min", P_I16,  &cfg.throttle.min},{"thr_max", P_I16, &cfg.throttle.max},
  {"thr_rev", P_BOOL, &cfg.throttle.rev},

  {"str_ch",  P_U8,   &cfg.steer.ch},    {"str_ctr", P_I16, &cfg.steer.center},
  {"str_min", P_I16,  &cfg.steer.min},   {"str_max", P_I16, &cfg.steer.max},
  {"str_rev", P_BOOL, &cfg.steer.rev},

  {"arm_ch",  P_U8, &cfg.arm.ch},     {"arm_th",  P_I16, &cfg.arm.thresh},     {"arm_hi",  P_BOOL, &cfg.arm.onHigh},
  {"mode_ch", P_U8, &cfg.mode.ch},    {"mode_th", P_I16, &cfg.mode.thresh},    {"mode_hi", P_BOOL, &cfg.mode.onHigh},
  {"dm_ch",   P_U8, &cfg.deadman.ch}, {"dm_th",   P_I16, &cfg.deadman.thresh}, {"dm_hi",   P_BOOL, &cfg.deadman.onHigh},
  {"led_ch",  P_U8, &cfg.led.ch},     {"led_th",  P_I16, &cfg.led.thresh},     {"led_hi",  P_BOOL, &cfg.led.onHigh},
  {"pld_ch",  P_U8, &cfg.payload.ch}, {"pld_th",  P_I16, &cfg.payload.thresh}, {"pld_hi",  P_BOOL, &cfg.payload.onHigh},

  {"mix_mode",    P_U8,  &cfg.skid.mixerMode},
  {"outer_boost", P_F32, &cfg.skid.outerBoost},
  {"yaw_scale",   P_F32, &cfg.skid.yawScale},
  {"norm_power",  P_F32, &cfg.skid.normPower},
  {"norm_spin",   P_F32, &cfg.skid.normSpin},
  {"norm_blend",  P_F32, &cfg.skid.normBlend},
  {"norm_turn",   P_F32, &cfg.skid.normTurn},
  {"ramp_up",     P_F32, &cfg.skid.rampUp},
  {"ramp_dn",     P_F32, &cfg.skid.rampDn},
  {"yramp_up",    P_F32, &cfg.skid.yawRampUp},
  {"yramp_dn",    P_F32, &cfg.skid.yawRampDn},

  {"srv_ctr",     P_U16, &cfg.ack.srvCenterUs},
  {"srv_min",     P_U16, &cfg.ack.srvMinUs},
  {"srv_max",     P_U16, &cfg.ack.srvMaxUs},
  {"steer_rev",   P_BOOL,&cfg.ack.steerRev},
  {"ack_power",   P_F32, &cfg.ack.power},
  {"ack_pld_pwr", P_F32, &cfg.ack.payloadPower},
  {"ack_ramp_up", P_F32, &cfg.ack.rampUp},
  {"ack_ramp_dn", P_F32, &cfg.ack.rampDn},

  {"relay_hi",    P_BOOL,&cfg.relayActiveHigh},
};
static const size_t NPARAMS = sizeof(PARAMS) / sizeof(PARAMS[0]);

static void setDefaults()
{
  cfg.steerType  = (SteerType)DEF_STEER_TYPE;
  cfg.txType     = (TxType)DEF_TX_TYPE;
  cfg.outputMode = (OutputMode)DEF_OUTPUT_MODE;

  cfg.throttle = { DEF_THROTTLE_CH, DEF_AXIS_CENTER, DEF_AXIS_MIN, DEF_AXIS_MAX, false };
  cfg.steer    = { DEF_STEER_CH,    DEF_AXIS_CENTER, DEF_AXIS_MIN, DEF_AXIS_MAX, false };

  cfg.arm     = { DEF_ARM_CH,     SWITCH_THRESH, true };
  cfg.mode    = { DEF_MODE_CH,    SWITCH_THRESH, true };
  cfg.deadman = { DEF_DEADMAN_CH, SWITCH_THRESH, true };
  cfg.led     = { DEF_LED_CH,     SWITCH_THRESH, true };
  cfg.payload = { DEF_PAYLOAD_CH, SWITCH_THRESH, true };

  cfg.skid = { MIXER_MODE, OUTER_BOOST, YAW_SCALE,
               NORMAL_POWER_LIMIT, NORMAL_SPIN_LIMIT, NORMAL_SPIN_BLEND, NORMAL_TURN_LIMIT,
               NORMAL_RAMP_UP_S, NORMAL_RAMP_DOWN_S, NORMAL_YAW_RAMP_UP_S, NORMAL_YAW_RAMP_DOWN_S };

  cfg.ack = { DEF_SRV_CENTER_US, DEF_SRV_MIN_US, DEF_SRV_MAX_US, false,
              DEF_ACK_POWER, DEF_ACK_PAYLOAD_PWR, DEF_ACK_RAMP_UP, DEF_ACK_RAMP_DN };

  cfg.relayActiveHigh = RELAY_ACTIVE_HIGH;
}

static const Param *find(const char *key)
{
  for (size_t i = 0; i < NPARAMS; i++)
    if (strcmp(PARAMS[i].key, key) == 0) return &PARAMS[i];
  return nullptr;
}

static void printVal(const Param *p)
{
  switch (p->type)
  {
    case P_U8:   Serial.print(*(uint8_t*)p->ptr);        break;
    case P_I16:  Serial.print(*(int16_t*)p->ptr);        break;
    case P_U16:  Serial.print(*(uint16_t*)p->ptr);       break;
    case P_F32:  Serial.print(*(float*)p->ptr, 4);       break;
    case P_BOOL: Serial.print(*(bool*)p->ptr ? 1 : 0);   break;
  }
}

static void applySet(const Param *p, const char *valStr)
{
  prefs.begin(NVS_NS, false);
  switch (p->type)
  {
    case P_U8:   { uint8_t  v = (uint8_t) strtol(valStr, nullptr, 10); *(uint8_t*)p->ptr  = v; prefs.putUChar (p->key, v); } break;
    case P_I16:  { int16_t  v = (int16_t) strtol(valStr, nullptr, 10); *(int16_t*)p->ptr  = v; prefs.putShort (p->key, v); } break;
    case P_U16:  { uint16_t v = (uint16_t)strtol(valStr, nullptr, 10); *(uint16_t*)p->ptr = v; prefs.putUShort(p->key, v); } break;
    case P_F32:  { float    v = strtof(valStr, nullptr);              *(float*)p->ptr    = v; prefs.putFloat (p->key, v); } break;
    case P_BOOL: { bool     v = (atoi(valStr) != 0);                  *(bool*)p->ptr     = v; prefs.putBool  (p->key, v); } break;
  }
  prefs.end();
}

// ── USB-serial line assembler ──
#define CFG_BUF_SIZE 96
static char    cfgBuf[CFG_BUF_SIZE];
static uint8_t cfgIdx = 0;

static void processLine(char *line)
{
  char *cmd = strtok(line, " \t");
  if (cmd == nullptr) return;

  if (strcmp(cmd, "PING") == 0)
  {
    Serial.println("PONG");
  }
  else if (strcmp(cmd, "DUMP") == 0)
  {
    for (size_t i = 0; i < NPARAMS; i++)
    {
      Serial.print(PARAMS[i].key); Serial.print(' '); printVal(&PARAMS[i]); Serial.println();
    }
    Serial.println("END");
  }
  else if (strcmp(cmd, "SAVE") == 0)
  {
    Serial.println("SAVED");   // SET already persists; this acks the protocol
  }
  else if (strcmp(cmd, "RAW") == 0)
  {
    // One-shot snapshot of all 16 raw channels + link, for live channel assignment.
    if (g_rx == nullptr) { Serial.println("ERR no receiver"); return; }
    Serial.print("RAW");
    for (int ch = 1; ch <= 16; ch++) { Serial.print(' '); Serial.print(g_rx->raw(ch)); }
    Serial.print(' '); Serial.println(g_rx->linkUp() ? 1 : 0);
  }
  else if (strcmp(cmd, "REBOOT") == 0)
  {
    Serial.println("REBOOTING");
    delay(50);
    ESP.restart();
  }
  else if (strcmp(cmd, "GET") == 0)
  {
    char *key = strtok(nullptr, " \t");
    if (key == nullptr) { Serial.println("ERR GET requires <key>"); return; }
    const Param *p = find(key);
    if (p == nullptr) { Serial.printf("ERR unknown key %s\n", key); return; }
    Serial.print("VAL "); Serial.print(key); Serial.print(' '); printVal(p); Serial.println();
  }
  else if (strcmp(cmd, "SET") == 0)
  {
    char *key = strtok(nullptr, " \t");
    char *val = strtok(nullptr, " \t");
    if (key == nullptr || val == nullptr) { Serial.println("ERR SET requires <key> <value>"); return; }
    const Param *p = find(key);
    if (p == nullptr) { Serial.printf("ERR unknown key %s\n", key); return; }
    applySet(p, val);
    Serial.print("OK "); Serial.print(key); Serial.print(' '); Serial.println(val);
  }
  else
  {
    Serial.printf("ERR unknown command %s\n", cmd);
  }
}

namespace config_store {

void begin()
{
  setDefaults();
  prefs.begin(NVS_NS, true);   // read-only
  for (size_t i = 0; i < NPARAMS; i++)
  {
    const Param &p = PARAMS[i];
    switch (p.type)
    {
      case P_U8:   *(uint8_t*)p.ptr  = prefs.getUChar (p.key, *(uint8_t*)p.ptr);  break;
      case P_I16:  *(int16_t*)p.ptr  = prefs.getShort (p.key, *(int16_t*)p.ptr);  break;
      case P_U16:  *(uint16_t*)p.ptr = prefs.getUShort(p.key, *(uint16_t*)p.ptr); break;
      case P_F32:  *(float*)p.ptr    = prefs.getFloat (p.key, *(float*)p.ptr);    break;
      case P_BOOL: *(bool*)p.ptr     = prefs.getBool  (p.key, *(bool*)p.ptr);     break;
    }
  }
  prefs.end();
  Serial.printf("[OK] config loaded (steer=%u tx=%u out=%u)\n",
                (unsigned)cfg.steerType, (unsigned)cfg.txType, (unsigned)cfg.outputMode);
}

void setReceiver(input::Receiver *rx)
{
  g_rx = rx;
}

void handleSerial()
{
  while (Serial.available())
  {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (cfgIdx > 0) { cfgBuf[cfgIdx] = '\0'; processLine(cfgBuf); }
      cfgIdx = 0;
    }
    else if (cfgIdx < CFG_BUF_SIZE - 1)
    {
      cfgBuf[cfgIdx++] = c;
    }
    else
    {
      cfgIdx = 0;
    }
  }
}

}  // namespace config_store
