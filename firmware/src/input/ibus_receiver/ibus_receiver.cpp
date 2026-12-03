#include "input/ibus_receiver/ibus_receiver.h"
#include "config.h"

#define IBUS_BAUD        115200
#define IBUS_FRAME_LEN   32
#define IBUS_CHANNELS    14
#define IBUS_H0          0x20    // frame length byte (=32)
#define IBUS_H1          0x40    // command byte (servo data)
#define IBUS_TIMEOUT_MS  150     // no valid frame within this → link down
#define IBUS_US_MIN      1000    // i-BUS channel value range (µs)
#define IBUS_US_MAX      2000

static uint8_t  frame[IBUS_FRAME_LEN];
static uint8_t  idx = 0;
static uint16_t ch[IBUS_CHANNELS] = {0};
static uint32_t lastFrameMs = 0;
static bool     linkGood = false;

static void decode()
{
  // Validate checksum: 0xFFFF - sum(bytes[0..29]) == LE word at [30..31].
  uint16_t sum = 0;
  for (int i = 0; i < IBUS_FRAME_LEN - 2; i++) sum += frame[i];
  uint16_t chk = (uint16_t)(frame[30] | (frame[31] << 8));
  if ((uint16_t)(0xFFFF - sum) != chk) return;    // corrupt frame, ignore

  // 14 channels, little-endian, starting at byte 2.
  for (int c = 0; c < IBUS_CHANNELS; c++)
    ch[c] = (uint16_t)(frame[2 + c * 2] | (frame[3 + c * 2] << 8));

  lastFrameMs = millis();
}

namespace input {

void IbusReceiver::begin()
{
  // i-BUS is a plain (non-inverted) 115200 8N1 UART.
  Serial2.begin(IBUS_BAUD, SERIAL_8N1, CRSF_RX_PIN, CRSF_TX_PIN, false);
  Serial.println("[OK] i-BUS on Serial2 RX (115200 8N1) — waiting for frames...");
}

void IbusReceiver::update()
{
  while (Serial2.available())
  {
    uint8_t b = (uint8_t)Serial2.read();
    if (idx == 0)
    {
      if (b == IBUS_H0) frame[idx++] = b;           // expect length byte
    }
    else if (idx == 1)
    {
      if (b == IBUS_H1) frame[idx++] = b;           // expect command byte
      else { idx = 0; if (b == IBUS_H0) frame[idx++] = b; }   // resync
    }
    else
    {
      frame[idx++] = b;
      if (idx == IBUS_FRAME_LEN)
      {
        idx = 0;
        decode();                                   // checksum-validated inside
      }
    }
  }
  // i-BUS servo frames carry no failsafe flag; use a frame-age watchdog.
  linkGood = (millis() - lastFrameMs < IBUS_TIMEOUT_MS);
}

bool IbusReceiver::linkUp() { return linkGood; }

int IbusReceiver::raw(int c)
{
  if (c < 1 || c > IBUS_CHANNELS) return DEF_AXIS_CENTER;
  // Rescale 1000..2000 µs → DEF_AXIS_MIN..DEF_AXIS_MAX (CRSF/SBUS convention).
  int32_t us = ch[c - 1];
  if (us < IBUS_US_MIN) us = IBUS_US_MIN;
  if (us > IBUS_US_MAX) us = IBUS_US_MAX;
  int32_t span = (int32_t)DEF_AXIS_MAX - (int32_t)DEF_AXIS_MIN;
  return (int)(DEF_AXIS_MIN + (us - IBUS_US_MIN) * span / (IBUS_US_MAX - IBUS_US_MIN));
}

}  // namespace input
