#ifndef AW_TIME_H
#define AW_TIME_H

#include <Arduino.h>

// ---------- Heure NTP (SNTP) ----------
// Synchronisation automatique via le WiFi (des la connexion, puis mise a
// jour periodique). Fuseau POSIX defini par AW_TZ dans config.h.
// Utilisee par la plage sans ouverture (automation.*).
void    timeInit();          // demarre la synchronisation SNTP
bool    timeOk();            // vrai des que l'heure est synchronisee
uint8_t timeHour();          // heure locale 0..23 (255 si non synchronisee)

#endif
