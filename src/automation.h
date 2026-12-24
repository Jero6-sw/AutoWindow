#ifndef AUTOMATION_H
#define AUTOMATION_H

#include "peripherals.h"

// ---------- Machine a etats du mode automatique ----------
// Sequence (temps en NVS, page web Reglages) :
//  1. Repos : presence SIDE -> attendre preOpen secondes.
//  2. Ouverture : up/dn = up, on/off = on pendant open secondes, puis off.
//  3. Fenetre ouverte : attendre waitClose secondes.
//  4. Si TOP inactif : fermeture (up/dn = dn, on/off = on) pendant close
//     secondes, puis on/off = off et up/dn = dn.
//  5. Si TOP actif (avant ou pendant la fermeture) : coupure immediate
//     (on/off = off), attendre TOP inactif puis resume secondes, et finir
//     la fermeture (temps de course restant).
// NB : le capteur TOP n'interrompt que la fermeture.

enum AwPhase : uint8_t {
  AW_IDLE = 0,    // repos (fenetre fermee)
  AW_PRE_OPEN,    // SIDE detecte : attente avant ouverture
  AW_OPENING,     // course d'ouverture
  AW_OPEN_HOLD,   // fenetre ouverte : attente avant controle de fermeture
  AW_CLOSING,     // course de fermeture
  AW_TOP_WAIT,    // securite : TOP actif, verin coupe
  AW_MANUAL,      // pilotage manuel (web)
};

extern const char* const AW_PHASES[];   // libelles pour l'affichage web
void automationTick();                  // avance la sequence (loop, non bloquant)
void automationReset();                 // retour au repos (verin coupe)

#endif
