#include "aw_time.h"
#include "config.h"
#include <time.h>

void timeInit() {
  configTzTime(AW_TZ, "pool.ntp.org", "time.nist.gov");
  Serial.println("[AW] SNTP demarre : heure NTP des que le WiFi est connecte");
}

bool timeOk() {
  return time(nullptr) > 1600000000LL;    // ~ sept. 2020 : heure NTP valide
}

uint8_t timeHour() {
  if (!timeOk()) return 255;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  return (uint8_t)lt.tm_hour;
}
