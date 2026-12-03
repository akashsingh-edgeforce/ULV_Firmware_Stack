#include "input/sbus_receiver/sbus_receiver.h"
#include "config.h"

#define SBUS_BAUD        100000
#define SBUS_FRAME_LEN   25
#define SBUS_HEADER      0x0F
#define SBUS_TIMEOUT_MS  150     // no valid frame within this → link down

static uint8_t  frame[SBUS_FRAME_LEN];
static uint8_t  idx = 0;
static uint16_t ch[16]       = {0};
static uint32_t lastFrameMs  = 0;
static bool     failsafe     = false;
static bool     linkGood     = false;

static void decode()
{
  // Standard 16-channel, 11-bit little-endian unpack from frame[1..22].
  ch[0]  = ((frame[1]        | frame[2]  << 8)                   & 0x07FF);
  ch[1]  = ((frame[2]  >> 3  | frame[3]  << 5)                   & 0x07FF);
  ch[2]  = ((frame[3]  >> 6  | frame[4]  << 2 | frame[5] << 10)  & 0x07FF);
  ch[3]  = ((frame[5]  >> 1  | frame[6]  << 7)                   & 0x07FF);
  ch[4]  = ((frame[6]  >> 4  | frame[7]  << 4)                   & 0x07FF);
  ch[5]  = ((frame[7]  >> 7  | frame[8]  << 1 | frame[9] << 9)   & 0x07FF);
  ch[6]  = ((frame[9]  >> 2  | frame[10] << 6)                   & 0x07FF);
  ch[7]  = ((frame[10] >> 5  | frame[11] << 3)                   & 0x07FF);
  ch[8]  = ((frame[12]       | frame[13] << 8)                   & 0x07FF);
  ch[9]  = ((frame[13] >> 3  | frame[14] << 5)                   & 0x07FF);
  ch[10] = ((frame[14] >> 6  | frame[15] << 2 | frame[16] << 10) & 0x07FF);
  ch[11] = ((frame[16] >> 1  | frame[17] << 7)                   & 0x07FF);
  ch[12] = ((frame[17] >> 4  | frame[18] << 4)                   & 0x07FF);
  ch[13] = ((frame[18] >> 7  | frame[19] << 1 | frame[20] << 9)  & 0x07FF);
  ch[14] = ((frame[20] >> 2  | frame[21] << 6)                   & 0x07FF);
  ch[15] = ((frame[21] >> 5  | frame[22] << 3)                   & 0x07FF);
  // Flags byte (frame[23]): bit2 = frame lost, bit3 = failsafe.
  failsafe = (frame[23] & 0x08) != 0;
}

namespace input {

void SbusReceiver::begin()
{
  // S.Bus is an inverted UART. ESP32 HardwareSerial inverts with the 6th arg.
  Serial2.begin(SBUS_BAUD, SERIAL_8E2, CRSF_RX_PIN, CRSF_TX_PIN, true);
  Serial.println("[OK] SBUS on Serial2 RX (inverted, 100000 8E2) — waiting for frames...");
}

void SbusReceiver::update()
{
  while (Serial2.available())
  {
    uint8_t b = (uint8_t)Serial2.read();
    if (idx == 0)
    {
      if (b == SBUS_HEADER) frame[idx++] = b;   // only start on a header byte
    }
    else
    {
      frame[idx++] = b;
      if (idx == SBUS_FRAME_LEN)
      {
        idx = 0;
        decode();                                // full frame captured
        lastFrameMs = millis();
      }
    }
  }
  linkGood = (millis() - lastFrameMs < SBUS_TIMEOUT_MS) && !failsafe;
}

bool SbusReceiver::linkUp() { return linkGood; }

int SbusReceiver::raw(int c)
{
  if (c < 1 || c > 16) return DEF_AXIS_CENTER;
  return (int)ch[c - 1];
}

}  // namespace input
