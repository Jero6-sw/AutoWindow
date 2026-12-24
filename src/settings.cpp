#include "settings.h"
#include "config.h"
#include <Preferences.h>

AwTimes AW_times;   // definition ; declaree extern dans settings.h

static Preferences awNvs;   // espace "awindow" : temps, mode, position

void timesLoad() {
  awNvs.begin("awindow", true);
  AW_times.preOpen   = awNvs.getUShort("tpre",   (uint16_t)DEF_T_PREOPEN);
  AW_times.open      = awNvs.getUShort("topen",  (uint16_t)DEF_T_OPEN);
  AW_times.waitClose = awNvs.getUShort("twait",  (uint16_t)DEF_T_WAITCLOSE);
  AW_times.close     = awNvs.getUShort("tclose", (uint16_t)DEF_T_CLOSE);
  AW_times.resume    = awNvs.getUShort("tres",   (uint16_t)DEF_T_RESUME);
  awNvs.end();
}

void timesSave() {
  awNvs.begin("awindow", false);
  awNvs.putUShort("tpre",   AW_times.preOpen);
  awNvs.putUShort("topen",  AW_times.open);
  awNvs.putUShort("twait",  AW_times.waitClose);
  awNvs.putUShort("tclose", AW_times.close);
  awNvs.putUShort("tres",   AW_times.resume);
  awNvs.end();
}

bool modeLoad() {
  awNvs.begin("awindow", true);
  bool m = awNvs.getBool("mode", true);
  awNvs.end();
  return m;
}

void modeSave(bool autoMode) {
  awNvs.begin("awindow", false);
  awNvs.putBool("mode", autoMode);
  awNvs.end();
}

uint8_t posLoad() {
  awNvs.begin("awindow", true);
  uint8_t p = awNvs.getUChar("pos", 0);
  awNvs.end();
  return p;
}

void posSave(uint8_t pos) {
  awNvs.begin("awindow", false);
  awNvs.putUChar("pos", pos);
  awNvs.end();
}
