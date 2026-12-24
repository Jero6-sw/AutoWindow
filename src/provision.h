#ifndef PROVISION_H
#define PROVISION_H

#include <Arduino.h>

// ---------- Provisioning reseau en NVS (Preferences) ----------
// 1er demarrage : aucun reseau configure -> AutoWindow monte son AP
// (AutoWindow, 192.168.4.1) et l'interface web permet de saisir SSID,
// mot de passe et IP fixe -> NVS (espace "awnet"). Demarrages suivants :
// reconnexion STA automatique, AP COUPE des qu'un reseau est configure
// (reactive en secours seulement si le reseau reste introuvable > 60 s).
// Effacement NVS (bouton de l'interface) = retour au mode AP.

struct ProvCfg { String ssid, pass, ip, gw, mask; };

bool    provHasConfig();
void    provSave(const char* ssid, const char* pass,
                 const char* ip, const char* gw, const char* mask);
ProvCfg provLoad();
void    provClear();
void    provApplySta();
String  provSsid();

#endif
