#include "history.h"
#include "peripherals.h"
#include <Preferences.h>
#include <string.h>

AwHist AW_hist;

// Anti-usure flash : la NVS n'est ecrite qu'une fois toutes les 6 heures
// (et immediatement apres un reset watchdog, ou sur demande explicite).
#define HIST_SAVE_MS 21600000UL

static uint32_t lastHourMs = 0;   // debut du bucket courant
static uint32_t lastSaveMs = 0;   // derniere sauvegarde NVS
static uint32_t wdtTotal = 0;     // compteur total watchdog (NVS "wdtcnt")
static uint32_t lastTickMs = 0;   // dernier passage dans histTick
static uint32_t openAccMs  = 0;   // accumulateur du temps de fenetre ouverte

static void histSave() {
  Preferences p;
  p.begin("awindow", false);
  p.putBytes("hist", &AW_hist, sizeof(AW_hist));
  p.end();
}

void histSaveNow() {
  histSave();
  lastSaveMs = millis();
}

void histInit() {
  memset(&AW_hist, 0, sizeof(AW_hist));
  Preferences p;
  p.begin("awindow", true);
  if (p.getBytesLength("hist") == sizeof(AW_hist))
    p.getBytes("hist", &AW_hist, sizeof(AW_hist));
  wdtTotal = p.getUInt("wdtcnt", 0);
  p.end();
  if (AW_hist.idx >= 24) {              // NVS incoherente -> historique vierge
    memset(&AW_hist, 0, sizeof(AW_hist));
    AW_hist.idx = 0;
  }
  lastHourMs = millis();
  lastSaveMs = millis();
  lastTickMs = millis();
  openAccMs  = 0;
  Serial.printf("[AW] Historique 24 h charge (bucket %u, %u resets watchdog)\n",
                AW_hist.idx, (unsigned)wdtTotal);
}

// Les compteurs vivent en RAM ; la NVS n'est touchee que toutes les 6 h
// (histTick) ou immediatement apres un reset watchdog (histSaveNow).
void histCountOpen() { if (AW_hist.open[AW_hist.idx] < 0xFFFF) AW_hist.open[AW_hist.idx]++; }
void histCountSide() { if (AW_hist.side[AW_hist.idx] < 0xFFFF) AW_hist.side[AW_hist.idx]++; }
void histCountTop()  { if (AW_hist.top[AW_hist.idx]  < 0xFFFF) AW_hist.top[AW_hist.idx]++; }

// Reset watchdog : evenement rare, on ecrit le total TOUT DE SUITE en NVS
// (l'historique lui-meme est sauvegarde par histSaveNow depuis le setup).
void histCountWdt() {
  if (AW_hist.wdt[AW_hist.idx] < 0xFFFF) AW_hist.wdt[AW_hist.idx]++;
  wdtTotal++;
  Preferences p;
  p.begin("awindow", false);
  p.putUInt("wdtcnt", wdtTotal);
  p.end();
}

uint32_t wdtCountGet() { return wdtTotal; }

void wdtCountReset() {
  wdtTotal = 0;
  Preferences p;
  p.begin("awindow", false);
  p.putUInt("wdtcnt", 0);
  p.end();
}

void histTick() {
  uint32_t now = millis();
  // Fenetre ouverte (position estimee > 0 ou verin alimente) : accumulation
  // du temps d'ouverture, bascule en minutes dans le bucket courant.
  if (AW.pos > 0 || AW.on) openAccMs += now - lastTickMs;
  lastTickMs = now;
  if (openAccMs >= 60000UL) {
    uint8_t m = (uint8_t)(openAccMs / 60000UL);
    openAccMs -= (uint32_t)m * 60000UL;
    uint16_t v = (uint16_t)AW_hist.opm[AW_hist.idx] + m;
    AW_hist.opm[AW_hist.idx] = (uint8_t)(v > 60 ? 60 : v);  // plafond 60 min/h
  }
  if (now - lastHourMs >= 3600000UL) {   // roulement : nouvelle tranche (RAM)
    lastHourMs = now;
    AW_hist.idx = (AW_hist.idx + 1) % 24;
    AW_hist.open[AW_hist.idx] = 0;
    AW_hist.side[AW_hist.idx] = 0;
    AW_hist.top[AW_hist.idx]  = 0;
    AW_hist.wdt[AW_hist.idx]  = 0;
    AW_hist.opm[AW_hist.idx]  = 0;
  }
  if (now - lastSaveMs >= HIST_SAVE_MS) {   // NVS : 1 fois / 6 h seulement
    histSaveNow();
  }
}
