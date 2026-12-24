#include "peripherals.h"
#include "config.h"
#include "settings.h"

AwState AW;

// ---------- Initialisation ----------
void awInit() {
  pinMode(PIN_ONOFF, OUTPUT);
  pinMode(PIN_UPDN,  OUTPUT);
  pinMode(PIN_PIR_TOP,  INPUT);
  pinMode(PIN_PIR_SIDE, INPUT);
  AW.pos = posLoad();              // position estimee archivee en NVS
  AW.autoMode = modeLoad();        // mode au dernier arret
  actuatorSet(false, false);       // etat de securite : verin coupe, repos
}

// ---------- Sorties verin ----------
// Ordre prudent : a la mise en marche, la direction est stabilisee AVANT
// l'alimentation ; a la coupure, l'alimentation est retiree d'abord, puis
// le relais de direction est mis AU REPOS (UP_LEVEL, GPIO23 = 0).
// AW.up memorise la direction DEMANDEE (utilisee a la prochaine mise en
// marche) : en mode manuel on peut choisir la direction verin eteint.
void actuatorSet(bool on, bool up) {
  if (on) {
    digitalWrite(PIN_UPDN,  up ? UP_LEVEL : DN_LEVEL);
    digitalWrite(PIN_ONOFF, ON_LEVEL);
  } else {
    digitalWrite(PIN_ONOFF, OFF_LEVEL);
    digitalWrite(PIN_UPDN,  UP_LEVEL);   // relais direction au repos
  }
  if (AW.on && !on) posSave(AW.pos);   // fin de course : position archivee
  AW.on = on;
  AW.up = up;
}

// ---------- Capteurs + estimation de position (loop, non bloquant) ----------
void awTick() {
  static uint32_t lastMs = 0, lastDiagMs = 0;
  uint32_t now = millis();
  float dt = (lastMs == 0) ? 0 : (now - lastMs) / 1000.0f;
  lastMs = now;

  AW.pirTop  = digitalRead(PIN_PIR_TOP)  == HIGH;
  AW.pirSide = digitalRead(PIN_PIR_SIDE) == HIGH;

  // Position estimee par integration du temps de course (0..100 %)
  if (AW.on && dt > 0) {
    float rate = AW.up ? 100.0f / AW_times.open : -100.0f / AW_times.close;
    float p = constrain((float)AW.pos + rate * dt, 0.0f, 100.0f);
    AW.pos = (uint8_t)p;
  }

  if (now - lastDiagMs >= 1000) {      // diagnostics 1 Hz
    lastDiagMs = now;
    AW.chipTempC = temperatureRead();
  }
}
