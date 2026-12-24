#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

// ---------- Variables de temps (toutes persistees en NVS) ----------
// Modifiables depuis la page web (POST /api/settings), espace "awindow".
struct AwTimes {
  uint16_t preOpen;     // presence SIDE -> debut d'ouverture
  uint16_t open;        // duree de la course d'ouverture (on/off = on)
  uint16_t waitClose;   // fenetre ouverte -> controle du capteur TOP
  uint16_t close;       // duree de la course de fermeture
  uint16_t resume;      // TOP redevenu inactif -> reprise fermeture
};
extern AwTimes AW_times;

void    timesLoad();              // NVS -> AW_times (defauts de config.h)
void    timesSave();              // AW_times -> NVS
bool    modeLoad();               // mode auto/manuel persiste
void    modeSave(bool autoMode);
uint8_t posLoad();                // position estimee archivee
void    posSave(uint8_t pos);

#endif
