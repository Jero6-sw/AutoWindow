#ifndef CONFIG_H
#define CONFIG_H

// ---------- Identification ----------
#define FW_VERSION   "2.0.0"

// ---------- Brochage ----------
// Sorties verin (via relais / driver) :
//   PIN_ONOFF : alimentation du verin (ON/OFF)
//   PIN_UPDN  : direction (UP = ouvrir, DN = fermer)
// ATTENTION : sur ESP32-WROOM-32, GPIO34-39 sont en ENTREE SEULE.
// Ces broches fonctionnent en sortie sur ESP32-S3 ; sur WROOM-32, remplacer
// par deux sorties libres (ex. 25 et 26).
#define PIN_ONOFF     36
#define PIN_UPDN      39

// Capteurs de presence AM312 (sortie HIGH ~2 s a la detection, LOW au repos).
// NB WROOM-32 : GPIO12 = broche de strapping MTDI : l'AM312 est LOW au boot,
// ce qui est compatible.
#define PIN_PIR_TOP   12   // presence TOP : securite (interdit la fermeture)
#define PIN_PIR_SIDE  22   // presence SIDE : declenche l'ouverture

// Polarite des sorties (relais actif bas : inverser ON/OFF ici)
#define ON_LEVEL   HIGH
#define OFF_LEVEL  LOW
#define UP_LEVEL   HIGH
#define DN_LEVEL   LOW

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
