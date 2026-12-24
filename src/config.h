#ifndef CONFIG_H
#define CONFIG_H

// ---------- Identification ----------
// Version iterative : 0.1, 0.2, ... (passer en 1.0 quand le projet est stable).
#define FW_VERSION   "0.1"

// ---------- Brochage (ESP32-WROOM-32, DevKit v1) ----------
// Sorties verin (via relais / driver) :
//   PIN_ONOFF : alimentation du verin (ON/OFF)
//   PIN_UPDN  : direction (UP = ouvrir, DN = fermer)
// GPIO22/23 : sorties standard du WROOM-32 (pas de strapping).
#define PIN_ONOFF     22
#define PIN_UPDN      23

// Capteurs de presence AM312 (sortie HIGH ~2 s a la detection, LOW au repos).
// GPIO36/39 : ENTREE SEULE sur WROOM-32, ideal pour les capteurs.
#define PIN_PIR_TOP   36   // presence TOP : securite (interdit la fermeture)
#define PIN_PIR_SIDE  39   // presence SIDE : declenche l'ouverture

// ---------- Polarite des sorties ----------
// UP/DN : le relais de direction est AU REPOS (GPIO23 = 0) pour UP (ouverture)
// et ALIMENTE (GPIO23 = 1) pour DN (fermeture). Le firmware met ce relais
// systematiquement au repos des que le verin est coupe (actuatorSet).
// ON/OFF : adapter si votre relais d'alimentation est actif bas.
#define ON_LEVEL   HIGH
#define OFF_LEVEL  LOW
#define UP_LEVEL   LOW
#define DN_LEVEL   HIGH

// ---------- Variables de temps par defaut (secondes) ----------
// Toutes modifiables depuis la page web et persistees en NVS (settings.*).
#define DEF_T_PREOPEN     5    // presence SIDE -> debut d'ouverture
#define DEF_T_OPEN       15    // duree de la course d'ouverture
#define DEF_T_WAITCLOSE  60    // fenetre ouverte -> controle du capteur TOP
#define DEF_T_CLOSE      15    // duree de la course de fermeture
#define DEF_T_RESUME     60    // TOP redevenu inactif -> reprise fermeture

// ---------- WiFi (AP de configuration, 1er demarrage uniquement) ----------
// Des qu'un reseau est configure en NVS, l'AP est coupe (mode WIFI_STA).
#define AP_SSID      "AutoWindow"
#define AP_PASSWORD  "AutoWindow!"

#endif
