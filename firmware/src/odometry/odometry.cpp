#include "odometry/odometry.h"
#include "config.h"
#include <Wire.h>

static EncoderPacket encData      = {0, 0, 0};
static bool          encConnected = false;

namespace odometry {

void begin()
{
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  Serial.printf("[OK] I2C master on SDA=%d SCL=%d, encoder slave=0x%02X\n",
                I2C_SDA, I2C_SCL, ENCODER_I2C_ADDR);
}

void read()
{
  uint8_t bytesRead = Wire.requestFrom((uint8_t)ENCODER_I2C_ADDR,
                                       (uint8_t)sizeof(EncoderPacket));
  if (bytesRead == sizeof(EncoderPacket))
  {
    Wire.readBytes((uint8_t*)&encData, sizeof(EncoderPacket));
    encConnected = true;
  }
  else
  {
    while (Wire.available()) Wire.read();
    encConnected = false;
  }
}

bool connected()              { return encConnected; }
const EncoderPacket &data()   { return encData; }

}  // namespace odometry
