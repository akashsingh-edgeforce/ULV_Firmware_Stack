#include "input/crsf_receiver/crsf_receiver.h"
#include "config.h"
#include <CRSFforArduino.hpp>

static CRSFforArduino crsf(&Serial2, CRSF_RX_PIN, CRSF_TX_PIN);
static volatile bool  linkIsUp = false;
static void onLinkUp()   { linkIsUp = true; }
static void onLinkDown() { linkIsUp = false; }

namespace input {

void CrsfReceiver::begin()
{
  if (!crsf.begin())
  {
    Serial.println("[ERROR] CRSF init failed — check wiring on GPIO16/17");
    while (true) { delay(1000); }
  }
  crsf.setLinkUpCallback(onLinkUp);
  crsf.setLinkDownCallback(onLinkDown);
  Serial.println("[OK] CRSF (ELRS) initialised — waiting for RC link...");
}

void CrsfReceiver::update()   { crsf.update(); }
bool CrsfReceiver::linkUp()   { return linkIsUp; }
int  CrsfReceiver::raw(int ch){ return crsf.getChannel(ch); }

}  // namespace input
