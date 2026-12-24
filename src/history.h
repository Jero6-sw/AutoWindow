#ifndef HISTORY_H
#define HISTORY_H

#include <Arduino.h>

// ---------- Historique horaire 24 h ----------
// Compteurs par tranche d'1 h (24 buckets roulants). ANTI-USURE FLASH :
// la NVS n'est ecrite qu'UNE FOIS TOUTES LES 6 HEURES, sauf sauvegarde
// IMMEDIATE apres un reset watchdog (le compteur watchdog doit etre
// fiable). Un redemarrage normal peut donc perdre au plus 6 h de
// compteurs horaires ; le compteur watchdog total, lui, est non volatile.
struct AwHist {
  uint16_t open[24];   // ouvertures declenchees (courses direction ouverture)
  uint16_t side[24];   // detections capteur SIDE (front montant)
  uint16_t top[24];    // detections capteur TOP (front montant)
  uint16_t wdt[24];    // resets watchdog
  uint8_t  opm[24];    // minutes de fenetre ouverte (plafond 60 par tranche)
  uint8_t  idx;        // bucket courant (0..23)
};
extern AwHist AW_hist;

void histInit();               // NVS -> RAM (appelee dans setup())
void histTick();               // roulement horaire + sauvegarde 6 h (loop())
void histCountOpen();          // +1 ouverture (heure courante)
void histCountSide();          // +1 detection SIDE
void histCountTop();           // +1 detection TOP
void histCountWdt();           // +1 reset watchdog (bucket + total NVS immediat)
void histSaveNow();            // sauvegarde NVS immediate (post-watchdog)
uint32_t wdtCountGet();        // compteur total de resets watchdog
void wdtCountReset();          // RAZ du compteur total (onglet Reglages)

#endif
