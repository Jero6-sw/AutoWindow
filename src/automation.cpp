#include "automation.h"
#include "config.h"
#include "settings.h"
#include "aw_time.h"

const char* const AW_PHASES[] = {
  "Repos", "Ouverture imminente", "Ouverture", "Fenêtre ouverte",
  "Fermeture", "Sécurité présence TOP", "Manuel"
};

static uint32_t t0 = 0;            // debut de la phase courante (ms)
static uint32_t closeLeftMs = 0;   // temps de fermeture restant (ms)
static uint32_t topClearMs = 0;    // TOP inactif depuis (0 = encore actif)
static bool sideSeen = false;      // SIDE vu pendant la fermeture (option)
static uint32_t forceAccMs   = 0;  // accumulation minute par minute (ouverture forcee)
static uint32_t cadMs        = 0;  // dernier passage (cadence, millis)
static uint16_t forceLeftMin = 0;  // minutes restantes avant ouverture forcee
static bool     forcePending = false;  // echeance atteinte : ouverture des que possible
static bool     forceInit    = false;  // compte a rebours initialise ?

static void setPhase(uint8_t p) { AW.phase = p; t0 = millis(); }

// Restant (s) d'un delai de secs secondes demarre a t0.
static uint16_t remainOf(uint16_t secs) {
  uint32_t e = millis() - t0, d = (uint32_t)secs * 1000UL;
  return (e >= d) ? 0 : (uint16_t)((d - e + 999UL) / 1000UL);
}

// Demarre ou reprend une course de fermeture (up/dn = dn, on/off = on).
// closeLeftMs est positionne par l'appelant : course complete ou restant.
static void startClosing() {
  actuatorSet(true, false);
  setPhase(AW_CLOSING);
}

// Plage sans ouverture (NVS + heure NTP) : vrai si le declenchement de
// l'ouverture est interdit en ce moment. Heure non synchronisee (255) ou
// plage vide (from == to) : la plage est ignoree, comportement normal.
bool nightBlocked() {
  if (!AW_night.on) return false;
  uint8_t h = timeHour();
  if (h > 23) return false;
  uint8_t a = AW_night.from, b = AW_night.to;
  if (a == b) return false;              // plage vide
  return (a < b) ? (h >= a && h < b)     // plage dans la meme journee
                 : (h >= a || h < b);    // plage a cheval sur minuit
}

// Retour au repos : verin coupe (changement de mode, securite).
void automationReset() {
  actuatorSet(false, false);      // on/off = off, up/dn = dn
  closeLeftMs = 0;
  topClearMs = 0;
  sideSeen = false;
  setPhase(AW_IDLE);
}

// Minutes restantes avant la prochaine ouverture forcee (0 = a l'echeance).
uint16_t forceCountdown() { return forcePending ? 0 : forceLeftMin; }

void automationTick() {
  uint32_t now = millis();

  // Ouverture forcee periodique (NVS) : compte a rebours en minutes qui
  // n'avance QUE pendant la periode d'ouverture autorisee (hors plage) et
  // en mode auto. A l'echeance : ouverture des que la fenetre est au repos.
  if (!forceInit) { forceInit = true; forceLeftMin = AW_force.period; cadMs = now; }
  if (!AW_force.on) forcePending = false;    // desactivee : echeance annulee
  if (cadMs == 0) cadMs = now;
  if (AW.autoMode && AW_force.on && !nightBlocked()) {
    forceAccMs += now - cadMs;
    if (forceAccMs >= 60000UL) {
      uint16_t m = (uint16_t)(forceAccMs / 60000UL);
      forceAccMs -= (uint32_t)m * 60000UL;
      if (forceLeftMin > m) forceLeftMin -= m;
      else { forceLeftMin = 0; forcePending = true; }
    }
    if (forceLeftMin > AW_force.period)     // intervalle raccourci : immediat
      forceLeftMin = AW_force.period;
  }
  cadMs = now;

  if (!AW.autoMode) {             // mode manuel : pas de sequence automatique
    if (AW.phase != AW_MANUAL) setPhase(AW_MANUAL);
    AW.remain = 0;
    return;
  }

  switch (AW.phase) {

    case AW_IDLE:                 // 1. attente : SIDE ou ouverture forcee
      AW.remain = 0;
      // Ouverture forcee periodique arrivee a echeance : uniquement pendant
      // la periode autorisee, fenetre au repos et SIDE non bloquant.
      if (AW_force.on && forcePending && !nightBlocked() &&
          !(sideSeen && AW_ignore.side)) {
        forcePending = false;
        forceLeftMin = AW_force.period;
        setPhase(AW_PRE_OPEN);
        break;
      }
      if (!AW.pirSide) sideSeen = false;   // SIDE libere : detection reactivee
      // Option (NVS) : SIDE ignore pendant la fermeture -> une presence vue
      // pendant la course ne redeclenche pas l'ouverture ; il faut que SIDE
      // soit revenu inactif, puis une NOUVELLE detection.
      else if (!(sideSeen && AW_ignore.side) && !nightBlocked()) {
        forceLeftMin = AW_force.period;    // la cadence repart de zero
        setPhase(AW_PRE_OPEN);   // plage sans ouverture : pas de declenchement
      }
      break;

    case AW_PRE_OPEN:             // delai presence SIDE -> ouverture
      AW.remain = remainOf(AW_times.preOpen);
      if (AW.remain == 0) {
        actuatorSet(true, true);  // up/dn = up, on/off = on
        setPhase(AW_OPENING);
      }
      break;

    case AW_OPENING:              // course d'ouverture
      AW.remain = remainOf(AW_times.open);
      if (AW.remain == 0) {
        actuatorSet(false, true); // on/off = off (direction laissee sur up)
        setPhase(AW_OPEN_HOLD);
      }
      break;

    case AW_OPEN_HOLD:            // fenetre ouverte
      // Option « ignorer TOP » : TOP n'est PAS ignore ici ; chaque detection
      // rearme la tempo waitClose. TOP n'est ignore que pendant la course.
      if (AW.pirSide || (AW_ignore.top && AW.pirTop)) t0 = now;
      AW.remain = remainOf(AW_times.waitClose);
      if (AW.remain == 0) {
        closeLeftMs = (uint32_t)AW_times.close * 1000UL;
        if (AW_ignore.top) startClosing();  // TOP ignore pendant la course
        else if (AW.pirTop) {               // TOP actif : fermeture interdite
          actuatorSet(false, false);
          topClearMs = 0;
          setPhase(AW_TOP_WAIT);
        } else startClosing();
      }
      break;

    case AW_CLOSING: {            // course de fermeture
      if (AW_ignore.side && AW.pirSide) sideSeen = true;  // memorise (option)
      if (AW.pirTop && !AW_ignore.top) {  // securite : coupure immediate
        uint32_t e = now - t0;
        closeLeftMs = (e >= closeLeftMs) ? 0 : closeLeftMs - e;
        actuatorSet(false, false);            // on/off = off, up/dn = dn
        topClearMs = 0;
        setPhase(AW_TOP_WAIT);
        break;
      }
      uint32_t e = now - t0;
      if (e >= closeLeftMs) {     // fermeture terminee
        actuatorSet(false, false);            // on/off = off, up/dn = dn
        setPhase(AW_IDLE);
      } else {
        AW.remain = (uint16_t)((closeLeftMs - e + 999UL) / 1000UL);
      }
      break;
    }

    case AW_TOP_WAIT:             // TOP actif : verin coupe, attente degagement
      if (AW_ignore.top) {        // option active pendant l'attente : reprise
        startClosing();
        break;
      }
      if (AW.pirTop) topClearMs = 0;
      else if (topClearMs == 0) topClearMs = now;
      if (topClearMs == 0) { AW.remain = 0; break; }
      {
        uint32_t e = now - topClearMs, d = (uint32_t)AW_times.resume * 1000UL;
        if (e >= d) startClosing();            // finir la fermeture (restant)
        else AW.remain = (uint16_t)((d - e + 999UL) / 1000UL);
      }
      break;

    default:
      automationReset();
      break;
  }
}
