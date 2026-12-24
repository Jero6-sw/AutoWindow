#ifndef CONFIG_H
#define CONFIG_H

// ---------- Identification ----------
#define FW_VERSION   "1.3"

// ---------- Brochage (ESP32-WROOM-32, DevKit v1) ----------
//   GPIO23 : ON/OFF    - alimentation du verin (0 = OFF, 1 = ON)
//   GPIO22 : DIRECTION - ouverture/fermeture (0 = ouverture/UP, 1 = fermeture/DN)
// Au repos (verin coupe), les DEUX GPIO sont a 0.
#define PIN_ONOFF     23
#define PIN_UPDN      22

// Capteurs de presence AM312 (sortie HIGH ~2 s a la detection, LOW au repos).
// GPIO36/39 : ENTREE SEULE sur WROOM-32, ideal pour les capteurs.
#define PIN_PIR_TOP   39   // presence TOP : securite (interdit la fermeture)
#define PIN_PIR_SIDE  36   // presence SIDE : declenche l'ouverture

// ---------- Polarite des sorties (logique directe 0/1) ----------
#define ON_LEVEL   HIGH   // GPIO23 : 1 = verin alimente
#define OFF_LEVEL  LOW    // GPIO23 : 0 = verin coupe
#define UP_LEVEL   LOW    // GPIO22 : 0 = ouverture
#define DN_LEVEL   HIGH   // GPIO22 : 1 = fermeture

// ---------- Tension d'alimentation (OPTIONNEL) ----------
// Pont diviseur (ex. 100k/100k) entre l'alim 5 V et une entree ADC
// (GPIO34 convient, entree seule). Mettre -1 si non cable : la page web
// affiche alors « - » pour la tension.
#define PIN_VCC_SENSE   -1   // ex. 34
#define VCC_DIVIDER     2.0f  // Valim = Vgpio * VCC_DIVIDER

// ---------- Watchdog ----------
// loop() bloque plus de WDT_TIMEOUT_S secondes -> reset materiel de l'ESP32.
#define WDT_TIMEOUT_S   12

// ---------- Variables de temps par defaut (secondes) ----------
// Toutes modifiables depuis la page web et persistees en NVS (settings.*).
#define DEF_T_PREOPEN     5    // presence SIDE -> debut d'ouverture
#define DEF_T_OPEN       15    // duree de la course d'ouverture
#define DEF_T_WAITCLOSE  60    // fenetre ouverte -> controle du capteur TOP
#define DEF_T_CLOSE      15    // duree de la course de fermeture
#define DEF_T_RESUME     60    // TOP redevenu inactif -> reprise fermeture

// ---------- Detection des capteurs pendant la fermeture (NVS) ----------
// Cases a cocher de la page web (onglet Reglages), persistees dans l'espace
// "awindow" (settings.*). Defauts ci-dessous, pris au 1er demarrage.
//   ignTop  : TOP ignore pendant toute la fermeture -> la securite
//             anti-ecrasement est DESACTIVEE (a utiliser avec prudence).
//   ignSide : SIDE ignore pendant la fermeture -> une presence vue pendant
//             la course ne redeclenche pas l'ouverture : il faut que SIDE
//             soit revenu inactif, puis une nouvelle detection.
#define DEF_IGN_TOP     0
#define DEF_IGN_SIDE    0

// ---------- Plage sans ouverture (NVS, page web Reglages) ----------
// Fuseau horaire POSIX de l'heure NTP (defaut : Europe/Paris).
#define AW_TZ "CET-1CEST,M3.5.0,M10.5.0/3"
// Pendant la plage locale [DEF_NIGHT_FROM h, DEF_NIGHT_TO h[, le mode auto
// ne declenche PAS d'ouverture (detections SIDE sans effet). Plage a cheval
// sur minuit : from > to (defaut 22 -> 6). Sans heure NTP synchronisee, la
// plage est ignoree. Une fenetre deja ouverte termine normalement son cycle.
#define DEF_NIGHT_ON     0
#define DEF_NIGHT_FROM   22
#define DEF_NIGHT_TO     6

// ---------- Ouverture forcee periodique (NVS, page web Reglages) ----------
// Pendant la periode d'ouverture autorisee (hors plage sans ouverture), le
// mode auto ouvre la fenetre une fois toutes les DEF_FORCE_PERIOD minutes,
// meme sans detection SIDE. Le compte a rebours n'avance que pendant la
// periode autorisee ; il repart a zero apres chaque ouverture.
#define DEF_FORCE_ON      0
#define DEF_FORCE_PERIOD  30    // minutes (1..1440)

// ---------- WiFi (AP de configuration, 1er demarrage uniquement) ----------
// Des qu'un reseau est configure en NVS, l'AP est coupe (mode WIFI_STA).
#define AP_SSID      "AutoWindow"
#define AP_PASSWORD  "AutoWindow!"

#endif
