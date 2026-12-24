#ifndef PERIPHERALS_H
#define PERIPHERALS_H

#include <Arduino.h>

// ---------- Etat global AutoWindow (partage par tous les modules) ----------
struct AwState {
  // Capteurs AM312
  bool  pirTop = false, pirSide = false;
  // Sorties verin
  bool  on = false, up = false;
  // Position estimee de la fenetre : 0 = fermee, 100 = ouverte (persistee)
  uint8_t pos = 0;
  // Mode : true = automatique, false = manuel (persiste en NVS)
  bool  autoMode = true;
  // Phase courante de l'automate (index dans AW_PHASES, automation.h)
  uint8_t phase = 0;
  // Secondes restantes de la phase en cours (affichage web)
  uint16_t remain = 0;
  // Diagnostics
  float chipTempC = 0;
};

extern AwState AW;

void awInit();                        // broches + etat de securite (off/dn)
void actuatorSet(bool on, bool up);   // applique les sorties du verin
void awTick();                        // capteurs + position (loop, non bloquant)

#endif
