#include "settings.h"
#include "config.h"
#include <Preferences.h>

AwTimes AW_times;   // definition ; declaree extern dans settings.h
AwIgnore AW_ignore; // idem : options de detection pendant la fermeture
AwNight AW_night;   // idem : plage sans ouverture (heures locales)
AwForce AW_force;   // idem : ouverture forcee periodique (minutes)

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

void ignoreLoad() {
  awNvs.begin("awindow", true);
  AW_ignore.top  = awNvs.getBool("igtop",  DEF_IGN_TOP  != 0);
  AW_ignore.side = awNvs.getBool("igside", DEF_IGN_SIDE != 0);
  awNvs.end();
}

void ignoreSave() {
  awNvs.begin("awindow", false);
  awNvs.putBool("igtop",  AW_ignore.top);
  awNvs.putBool("igside", AW_ignore.side);
  awNvs.end();
}

void nightLoad() {
  awNvs.begin("awindow", true);
  AW_night.on   = awNvs.getBool("ngon",   DEF_NIGHT_ON != 0);
  AW_night.from = awNvs.getUChar("ngfrom", DEF_NIGHT_FROM);
  AW_night.to   = awNvs.getUChar("ngto",   DEF_NIGHT_TO);
  awNvs.end();
}

void nightSave() {
  awNvs.begin("awindow", false);
  awNvs.putBool("ngon",   AW_night.on);
  awNvs.putUChar("ngfrom", AW_night.from);
  awNvs.putUChar("ngto",   AW_night.to);
  awNvs.end();
}

void forceLoad() {
  awNvs.begin("awindow", true);
  AW_force.on     = awNvs.getBool("fon", DEF_FORCE_ON != 0);
  AW_force.period = awNvs.getUShort("fper", (uint16_t)DEF_FORCE_PERIOD);
  awNvs.end();
}

void forceSave() {
  awNvs.begin("awindow", false);
  awNvs.putBool("fon", AW_force.on);
  awNvs.putUShort("fper", AW_force.period);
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
