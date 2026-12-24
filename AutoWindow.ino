/*
 * AutoWindow - gestion d'un verin de fenetre sur ESP32
 * Firmware derive du banc de test tensiometre (voir historique Git).
 *
 * Modules :
 *   config.h        brochage, polarites, temps par defaut, AP WiFi
 *   peripherals.*   sorties verin (ON/OFF, UP/DN), capteurs AM312, position estimee
 *   settings.*      NVS : variables de temps + mode + position
 *   automation.*    machine a etats du mode automatique (non bloquante)
 *   provision.*     NVS : WiFi + IP fixe (AP au 1er demarrage)
 *   web_server.*    serveur web + API REST
 *   www/            interface web dynamique (fenetre animee + compte a rebours)
 */
#include <LittleFS.h>
#include <WiFi.h>

#include "src/config.h"
#include "src/peripherals.h"
#include "src/settings.h"
#include "src/automation.h"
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

void setup() {
  Serial.begin(115200);
  timesLoad();                 // variables de temps depuis la NVS
  awInit();                    // broches + etat de securite (verin coupe, dn)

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

  setupServer();
}

void loop() {
  AW_server.handleClient();
  awTick();          // capteurs AM312 + estimation de position
  automationTick();  // sequence du mode auto (jamais de delay/while ici)
  manageNetwork();   // secours : reactiver l'AP si le STA reste injoignable
  printStaIp();      // journal : adresse du serveur web en STA
}
