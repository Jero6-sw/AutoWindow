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

// ---------- Detection pendant la fermeture (NVS, page web Reglages) ----------
//   top  : TOP ignore pendant la fermeture (securite anti-ecrasement coupee)
//   side : SIDE ignore pendant la fermeture : une presence vue pendant la
//          course ne redeclenche PAS l'ouverture ; SIDE doit d'abord revenir
//          inactif, puis une nouvelle detection relance le cycle.
struct AwIgnore {
  bool top;
  bool side;
};
extern AwIgnore AW_ignore;

// ---------- Plage sans ouverture (NVS, page web Reglages) ----------
// Pendant la plage locale [from, to[ (heures pleines 0..23), le mode auto ne
// declenche PAS d'ouverture. Plage a cheval sur minuit : from > to (ex. 22
// -> 6). Necessite l'heure NTP (aw_time.*) ; sans synchronisation la plage
// est ignoree. Une fenetre deja ouverte termine normalement son cycle.
struct AwNight {
  bool    on;
  uint8_t from;
  uint8_t to;
};
extern AwNight AW_night;

void    timesLoad();              // NVS -> AW_times (defauts de config.h)
void    timesSave();              // AW_times -> NVS
void    ignoreLoad();             // NVS -> AW_ignore (defauts de config.h)
void    ignoreSave();             // AW_ignore -> NVS
// ---------- Ouverture forcee periodique (NVS, page web Reglages) ----------
// Pendant la periode d'ouverture autorisee (hors plage sans ouverture), le
// mode auto ouvre la fenetre une fois toutes les "period" minutes, meme sans
// detection SIDE. Le compte a rebours n'avance ni pendant la plage ni en
// mode manuel ; il repart a zero apres chaque ouverture. A l'echeance,
// l'ouverture attend que la fenetre soit revenue au repos.
struct AwForce {
  bool     on;
  uint16_t period;   // minutes (1..1440)
};
extern AwForce AW_force;

void    nightLoad();              // NVS -> AW_night (defauts de config.h)
void    nightSave();              // AW_night -> NVS
void    forceLoad();              // NVS -> AW_force (defauts de config.h)
void    forceSave();              // AW_force -> NVS
bool    modeLoad();               // mode auto/manuel persiste
void    modeSave(bool autoMode);
uint8_t posLoad();                // position estimee archivee
void    posSave(uint8_t pos);

#endif
