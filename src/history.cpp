#include "history.h"
#include <Preferences.h>
#include <string.h>

AwHist AW_hist;

static uint32_t lastHourMs = 0;   // debut du bucket courant
static uint32_t lastSaveMs = 0;   // derniere sauvegarde NVS
static bool     dirty     = false;

static void histSave() {
  Preferences p;
  p.begin("awindow", false);
  p.putBytes("hist", &AW_hist, sizeof(AW_hist));
  p.end();
}

void histInit() {
  memset(&AW_hist, 0, sizeof(AW_hist));
  Preferences p;
  p.begin("awindow", true);
  if (p.getBytesLength("hist") == sizeof(AW_hist))
    p.getBytes("hist", &AW_hist, sizeof(AW_hist));
  p.end();
  if (AW_hist.idx >= 24) {              // NVS incoherente -> historique vierge
    memset(&AW_hist, 0, sizeof(AW_hist));
    AW_hist.idx = 0;
  }
  lastHourMs = millis();
  lastSaveMs = millis();
  Serial.printf("[AW] Historique 24 h charge (bucket courant %u)\n", AW_hist.idx);
}

void histCountOpen() {
  if (AW_hist.open[AW_hist.idx] < 0xFFFF) AW_hist.open[AW_hist.idx]++;
  dirty = true;
}
void histCountSide() {
  if (AW_hist.side[AW_hist.idx] < 0xFFFF) AW_hist.side[AW_hist.idx]++;
  dirty = true;
}
void histCountTop() {
  if (AW_hist.top[AW_hist.idx] < 0xFFFF) AW_hist.top[AW_hist.idx]++;
  dirty = true;
}

void histTick() {
  uint32_t now = millis();
  if (now - lastHourMs >= 3600000UL) {   // roulement : nouvelle tranche d'1 h
    lastHourMs = now;
    AW_hist.idx = (AW_hist.idx + 1) % 24;
    AW_hist.open[AW_hist.idx] = 0;
    AW_hist.side[AW_hist.idx] = 0;
    AW_hist.top[AW_hist.idx]  = 0;
    histSave();
    dirty = false;
    lastSaveMs = now;
    return;
  }
  if (dirty && now - lastSaveMs >= 60000UL) {   // sauvegarde throtlee 1/min
    histSave();
    dirty = false;
    lastSaveMs = now;
  }
}
