#include "peripherals.h"
#include "config.h"
#include "settings.h"
#include "history.h"

AwState AW;

// ---------- Initialisation ----------
void awInit() {
  pinMode(PIN_ONOFF, OUTPUT);
  pinMode(PIN_UPDN,  OUTPUT);
  pinMode(PIN_PIR_TOP,  INPUT);
  pinMode(PIN_PIR_SIDE, INPUT);
#if PIN_VCC_SENSE >= 0
  pinMode(PIN_VCC_SENSE, INPUT);                      // surveillance tension alim
  analogSetPinAttenuation(PIN_VCC_SENSE, ADC_11db);  // pleine echelle au niveau GPIO
#endif
  AW.pos = posLoad();              // position estimee archivee en NVS
  AW.autoMode = modeLoad();        // mode au dernier arret
  actuatorSet(false, false);       // repos : les DEUX GPIO a 0
}

// ---------- Mode test (manuel) : ecriture directe des GPIO ----------
// Aucun autre mecanisme : les deux sorties sont appliquees telles quelles,
// independamment l'une de l'autre (test du cablage).
void gpioSet(bool on, bool up) {
  if (on && up && !AW.on) histCountOpen();   // nouvelle course d'ouverture
  AW.on = on;
  AW.up = up;
  digitalWrite(PIN_ONOFF, on ? ON_LEVEL : OFF_LEVEL);
  digitalWrite(PIN_UPDN,  up ? UP_LEVEL : DN_LEVEL);
}

// ---------- Commande automatique ----------
// Ordre prudent : a la mise en marche, la direction est stabilisee AVANT
// l'alimentation ; a la coupure, l'alimentation est retiree d'abord, puis
// la direction revient au repos (GPIO22 = 0 = ouverture).
void actuatorSet(bool on, bool up) {
  if (on && up && !AW.on) histCountOpen();   // nouvelle course d'ouverture
  if (on) {
    digitalWrite(PIN_UPDN,  up ? UP_LEVEL : DN_LEVEL);
    digitalWrite(PIN_ONOFF, ON_LEVEL);
  } else {
    digitalWrite(PIN_ONOFF, OFF_LEVEL);
    digitalWrite(PIN_UPDN,  UP_LEVEL);   // direction au repos (GPIO22 = 0)
  }
  if (AW.on && !on) posSave(AW.pos);   // fin de course : position archivee
  AW.on = on;
  AW.up = up;
}

// ---------- Capteurs + position + diagnostics (loop, non bloquant) ----------
void awTick() {
  static uint32_t lastMs = 0, lastDiagMs = 0;
  static bool lastTop = false, lastSide = false;
  uint32_t now = millis();
  float dt = (lastMs == 0) ? 0 : (now - lastMs) / 1000.0f;
  lastMs = now;

  AW.pirTop  = digitalRead(PIN_PIR_TOP)  == HIGH;
  AW.pirSide = digitalRead(PIN_PIR_SIDE) == HIGH;

  // Historique : detections comptees sur front montant
  if (AW.pirSide && !lastSide) histCountSide();
  if (AW.pirTop  && !lastTop)  histCountTop();
  lastSide = AW.pirSide;
  lastTop  = AW.pirTop;

  // Position estimee par integration du temps de course (0..100 %)
  if (AW.on && dt > 0) {
    float rate = AW.up ? 100.0f / AW_times.open : -100.0f / AW_times.close;
    float p = constrain((float)AW.pos + rate * dt, 0.0f, 100.0f);
    AW.pos = (uint8_t)p;
  }

  if (now - lastDiagMs >= 1000) {      // diagnostics 1 Hz
    lastDiagMs = now;
    AW.chipTempC = temperatureRead();
#if PIN_VCC_SENSE >= 0
    AW.vccmV = analogReadMilliVolts(PIN_VCC_SENSE) * VCC_DIVIDER;
#else
    AW.vccmV = 0;                      // surveillance non cablee
#endif
  }
}
