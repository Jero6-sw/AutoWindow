/*
 * AutoWindow - gestion d'un verin de fenetre sur ESP32
 * Firmware derive du banc de test tensiometre (voir historique Git).
 *
 * Modules :
 *   config.h        brochage, polarites, temps par defaut, watchdog, AP WiFi
 *   peripherals.*   sorties verin (ON/OFF, UP/DN), capteurs AM312, position estimee
 *   settings.*      NVS : temps + mode + position + options + plage + ouverture forcee
 *   automation.*    machine a etats du mode automatique (non bloquante)
 *   history.*       historique horaire 24 h (ouvertures, minutes ouvertes, detections, watchdog)
 *   aw_time.*       heure NTP (SNTP, fuseau AW_TZ) pour la plage sans ouverture
 *   provision.*     NVS : WiFi + IP fixe (AP au 1er demarrage)
 *   web_server.*    serveur web + API REST
 *   www/            interface web dynamique (fenetre animee, historique, compte a rebours)
 */
#include <LittleFS.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <esp_system.h>

#include "src/config.h"
#include "src/peripherals.h"
#include "src/settings.h"
#include "src/automation.h"
#include "src/history.h"
#include "src/aw_time.h"
#include "src/web_server.h"
#include "src/provision.h"

static uint32_t staStartMs = 0;
static bool     fallbackAp = false;
static bool     ipPrinted  = false;

// AP coupe des qu'un reseau est configure ; reactive en secours seulement
// si le reseau sauvegarde reste introuvable apres 60 s.
static void manageNetwork() {
  if (!provHasConfig() || fallbackAp) return;
  if (WiFi.status() != WL_CONNECTED && millis() - staStartMs > 60000UL) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    fallbackAp = true;
    Serial.println("[AW] STA injoignable : AP de configuration reactive (192.168.4.1)");
  }
}

// Affiche une seule fois l'IP affectee par le routeur (mode STA).
static void printStaIp() {
  if (!ipPrinted && WiFi.getMode() & WIFI_STA && WiFi.status() == WL_CONNECTED) {
    Serial.printf("[AW] STA connecte : http://%s\n", WiFi.localIP().toString().c_str());
    ipPrinted = true;
  }
}

// ---------- Watchdog materiel ----------
// Si loop() ne rend plus la main (blocage logiciel), le task watchdog
// declenche un reset materiel au bout de WDT_TIMEOUT_S secondes.
static void setupWatchdog() {
#if defined(ESP_ARDUINO_VERSION_VAL) && (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
  esp_task_wdt_config_t cfg;
  cfg.timeout_ms     = WDT_TIMEOUT_S * 1000;
  cfg.idle_core_mask = 0;        // ne pas surveiller les taches idle
  cfg.trigger_panic   = true;    // panic -> redemarrage
  if (esp_task_wdt_init(&cfg) != ESP_OK) esp_task_wdt_reconfigure(&cfg);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  esp_task_wdt_add(NULL);       // surveille la tache loop()
  Serial.printf("[AW] Watchdog actif : loop() bloque > %d s -> reset\n", WDT_TIMEOUT_S);
}

void setup() {
  Serial.begin(115200);
  timesLoad();                 // variables de temps depuis la NVS
  ignoreLoad();                // options de detection pendant la fermeture
  nightLoad();                 // plage sans ouverture (heures locales)
  forceLoad();                 // ouverture forcee periodique (minutes)
  histInit();                  // historique 24 h depuis la NVS
  awInit();                    // broches + etat de securite (verin coupe, dn)

  // Cause du dernier redemarrage. Reset watchdog : compteur non volatile
  // incremente ET sauvegarde IMMEDIATE de l'historique en NVS.
  esp_reset_reason_t rr = esp_reset_reason();
  if (rr == ESP_RST_TASK_WDT) {
    Serial.println("[AW] Demarrage apres WATCHDOG : loop() etait bloque, le soft a ete resete");
    histCountWdt();            // bucket horaire + compteur total (NVS immediat)
    histSaveNow();             // historique sauvegarde tout de suite
  } else if (rr == ESP_RST_PANIC) {
    Serial.println("[AW] Demarrage apres PANIC (exception logiciel)");
  } else if (rr == ESP_RST_POWERON) {
    Serial.println("[AW] Demarrage initial");
  }

  Serial.printf("[AW] v%s - mode %s\n", FW_VERSION, AW.autoMode ? "AUTO" : "MANUEL");

  // Systeme de fichiers (interface web)
  if (!LittleFS.begin(true)) Serial.println("[AW] LittleFS: formatage/montage");

  // Reseau : avec config NVS -> STA seul (AP coupe) ; sans config -> AP
  staStartMs = millis();
  if (provHasConfig()) {
    WiFi.mode(WIFI_STA);
    provApplySta();
    Serial.printf("[AW] STA auto : %s (AP coupe) - IP affichee des que connecte\n", provSsid().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.printf("[AW] Pas de config NVS : AP %s - IP ", AP_SSID);
    Serial.println(WiFi.softAPIP());   // 192.168.4.1
  }

  timeInit();                  // heure NTP (fuseau AW_TZ) : plage sans ouverture
  setupWatchdog();
  setupServer();
}

void loop() {
  esp_task_wdt_reset();  // le loop tourne : on nourrit le watchdog
  AW_server.handleClient();
  awTick();          // capteurs AM312 + estimation de position
  automationTick();  // sequence du mode auto (jamais de delay/while ici)
  histTick();        // historique 24 h : roulement horaire + sauvegarde NVS (1x/6 h)
  manageNetwork();  // secours : reactiver l'AP si le STA reste injoignable
  printStaIp();     // journal : adresse du serveur web en STA
}
