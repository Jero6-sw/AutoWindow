#ifndef HISTORY_H
#define HISTORY_H

#include <Arduino.h>

// ---------- Historique horaire 24 h ----------
// Compteurs par tranche d'1 h (24 buckets roulants), persistes en NVS
// (espace "awindow", cle "hist", sauvegarde au roulement horaire et au
// plus toutes les 60 s s'il y a eu des evenements).
// idx = bucket de l'heure courante ; le bucket idx+1 est le plus ancien.
struct AwHist {
  uint16_t open[24];   // ouvertures declenchees (courses en direction ouverture)
  uint16_t side[24];   // detections capteur SIDE (front montant)
  uint16_t top[24];    // detections capteur TOP (front montant)
  uint8_t  idx;        // bucket courant (0..23)
};
extern AwHist AW_hist;

void histInit();               // NVS -> RAM (appelee dans setup())
void histTick();               // roulement horaire + sauvegarde (loop())
void histCountOpen();          // +1 ouverture (heure courante)
void histCountSide();          // +1 detection SIDE
void histCountTop();           // +1 detection TOP

#endif
