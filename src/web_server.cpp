#include "web_server.h"
#include "config.h"
#include "peripherals.h"
#include "settings.h"
#include "automation.h"
#include "history.h"
#include "provision.h"
#include "aw_time.h"

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

WebServer AW_server(80);   // definition ; declaree dans web_server.h

// ---------- GET /api/status : statut temps reel (poll 1 s) ----------
void sendJson() {
  StaticJsonDocument<1024> d;
  d["version"] = FW_VERSION;
  d["mode"] = AW.autoMode ? "auto" : "manual";
  d["phase"] = AW.phase;
  d["phaseName"] = AW_PHASES[AW.phase];
  d["pirTop"] = AW.pirTop;
  d["pirSide"] = AW.pirSide;
  d["on"] = AW.on;
  d["up"] = AW.up;
  d["pos"] = AW.pos;
  d["remain"] = AW.remain;
  d["ignTop"]  = AW_ignore.top;   // options de detection pendant la fermeture
  d["ignSide"] = AW_ignore.side;
  d["nightOn"]  = AW_night.on;    // plage sans ouverture
  d["nightBlk"] = nightBlocked(); // ouvertures interdites en ce moment
  d["hour"]     = timeHour();     // heure locale (255 = NTP pas encore synchro)
  d["forceOn"]   = AW_force.on;      // ouverture forcee periodique
  d["forceLeft"] = forceCountdown(); // minutes restantes (0 = due maintenant)
  JsonObject t = d.createNestedObject("times");
  t["preOpen"] = AW_times.preOpen;
  t["open"] = AW_times.open;
  t["waitClose"] = AW_times.waitClose;
  t["close"] = AW_times.close;
  t["resume"] = AW_times.resume;
  d["uptime"] = (uint32_t)(millis() / 1000);
  d["rssi"] = WiFi.RSSI();
  d["chipTemp"] = AW.chipTempC;
  d["vccmV"] = AW.vccmV;              // 0 = surveillance non cablee
  String o;
  serializeJson(d, o);
  AW_server.send(200, "application/json", o);
}

// ---------- GET /api/history : historique horaire 24 h ----------
// Cinq series de 24 valeurs, de la plus ancienne a l'heure courante,
// plus les totaux 24 h et le compteur watchdog non volatile.
void handleHistory() {
  StaticJsonDocument<3072> d;
  JsonArray o = d.createNestedArray("open");
  JsonArray s = d.createNestedArray("side");
  JsonArray t = d.createNestedArray("top");
  JsonArray w = d.createNestedArray("wdt");
  JsonArray pm = d.createNestedArray("opm");
  uint32_t to = 0, ts = 0, tt = 0, tw = 0, tp = 0;
  for (int j = 0; j < 24; j++) {
    uint8_t b = (AW_hist.idx + 1 + j) % 24;   // oldest first, courant en dernier
    o.add(AW_hist.open[b]); to += AW_hist.open[b];
    s.add(AW_hist.side[b]); ts += AW_hist.side[b];
    t.add(AW_hist.top[b]);  tt += AW_hist.top[b];
    w.add(AW_hist.wdt[b]);  tw += AW_hist.wdt[b];
    pm.add(AW_hist.opm[b]); tp += AW_hist.opm[b];
  }
  d["openT"] = to;
  d["sideT"] = ts;
  d["topT"] = tt;
  d["wdtT"] = tw;
  d["opmT"] = tp;
  d["wdtCount"] = wdtCountGet();     // compteur total (resettable /api/wdtreset)
  String out;
  serializeJson(d, out);
  AW_server.send(200, "application/json", out);
}

// ---------- POST /api/mode : bascule AUTO / MANUEL (persistee en NVS) ----------
void handleMode() {
  StaticJsonDocument<64> d;
  deserializeJson(d, AW_server.arg("plain"));
  bool autoMode = d["auto"] | true;
  AW.autoMode = autoMode;
  modeSave(autoMode);
  automationReset();               // securite : GPIO au repos, sequence arretee
  AW_server.send(200, "application/json", "{}");
}

// ---------- POST /api/actuator : mode TEST ----------
// {key:"on"|"up", value:0/1} - ecriture DIRECTE des GPIO, uniquement en mode
// manuel (409 sinon). Aucun autre mecanisme : les deux sorties sont
// independantes.
void handleActuator() {
  if (AW.autoMode) {
    AW_server.send(409, "application/json", "{\"error\":\"auto\"}");
    return;
  }
  StaticJsonDocument<64> d;
  deserializeJson(d, AW_server.arg("plain"));
  const char* k = d["key"] | "";
  bool v = (d["value"] | 0) != 0;
  if      (!strcmp(k, "on")) gpioSet(v, AW.up);
  else if (!strcmp(k, "up")) gpioSet(AW.on, v);
  AW_server.send(200, "application/json", "{}");
}

// ---------- POST /api/wdtreset : RAZ du compteur watchdog (Reglages) ----------
void handleWdtReset() {
  wdtCountReset();
  AW_server.send(200, "application/json", "{}");
}

// ---------- GET / POST /api/settings : variables de temps (NVS) ----------
static uint16_t clampU16(long v, long lo, long hi) {
  return (uint16_t)(v < lo ? lo : (v > hi ? hi : v));
}

void handleSettingsGet() {
  StaticJsonDocument<384> d;
  d["preOpen"] = AW_times.preOpen;
  d["open"] = AW_times.open;
  d["waitClose"] = AW_times.waitClose;
  d["close"] = AW_times.close;
  d["resume"] = AW_times.resume;
  d["ignTop"]  = AW_ignore.top;   // options de detection pendant la fermeture
  d["ignSide"] = AW_ignore.side;
  d["nightOn"]   = AW_night.on;
  d["nightFrom"] = AW_night.from;
  d["nightTo"]   = AW_night.to;
  d["forceOn"]     = AW_force.on;
  d["forcePeriod"] = AW_force.period;
  String o;
  serializeJson(d, o);
  AW_server.send(200, "application/json", o);
}

void handleSettingsPost() {
  StaticJsonDocument<384> d;
  deserializeJson(d, AW_server.arg("plain"));
  AW_times.preOpen   = clampU16(d["preOpen"]   | (long)AW_times.preOpen,    1, 3600);
  AW_times.open      = clampU16(d["open"]      | (long)AW_times.open,      1, 600);
  AW_times.waitClose = clampU16(d["waitClose"] | (long)AW_times.waitClose, 1, 7200);
  AW_times.close     = clampU16(d["close"]     | (long)AW_times.close,     1, 600);
  AW_times.resume    = clampU16(d["resume"]    | (long)AW_times.resume,    1, 7200);
  timesSave();
  // Cases a cocher de detection pendant la fermeture : absentes = inchangees.
  if (!d["ignTop"].isNull() || !d["ignSide"].isNull()) {
    AW_ignore.top  = (d["ignTop"]  | (int)AW_ignore.top)  != 0;
    AW_ignore.side = (d["ignSide"] | (int)AW_ignore.side) != 0;
    ignoreSave();
  }
  // Plage sans ouverture (nuits) : absente = inchangee.
  if (!d["nightOn"].isNull() || !d["nightFrom"].isNull() || !d["nightTo"].isNull()) {
    AW_night.on   = (d["nightOn"]   | (int)AW_night.on)              != 0;
    AW_night.from = clampU16(d["nightFrom"] | (long)AW_night.from, 0, 23);
    AW_night.to   = clampU16(d["nightTo"]   | (long)AW_night.to,   0, 23);
    nightSave();
  }
  // Ouverture forcee periodique : absente = inchangee.
  if (!d["forceOn"].isNull() || !d["forcePeriod"].isNull()) {
    AW_force.on     = (d["forceOn"]     | (int)AW_force.on)               != 0;
    AW_force.period = clampU16(d["forcePeriod"] | (long)AW_force.period, 1, 1440);
    forceSave();
  }
  AW_server.send(200, "application/json", "{}");
}

// ---------- POST /api/wifi : configuration reseau -> NVS, puis redemarrage ----------
void handleWifiConfig() {
  StaticJsonDocument<384> d;
  deserializeJson(d, AW_server.arg("plain"));
  provSave(d["ssid"] | "", d["pass"] | "", d["ip"] | "",
           d["gw"] | "", d["mask"] | "255.255.255.0");
  StaticJsonDocument<64> r;
  r["saved"] = true;
  r["reboot"] = true;
  String o;
  serializeJson(r, o);
  AW_server.send(200, "application/json", o);
  delay(500);
  ESP.restart();
}

// ---------- GET /api/config : configuration NVS en cours (sans secrets) ----------
void handleGetConfig() {
  StaticJsonDocument<384> d;
  d["configured"] = provHasConfig();
  ProvCfg c = provLoad();
  if (provHasConfig()) {
    d["ssid"] = c.ssid;
    d["ip"] = c.ip;
    d["gw"] = c.gw;
    d["mask"] = c.mask;
  }
  String o;
  serializeJson(d, o);
  AW_server.send(200, "application/json", o);
}

// ---------- POST /api/reset : efface la NVS reseau et redemarre en mode AP ----------
void handleResetConfig() {
  provClear();
  AW_server.send(200, "application/json", "{\"cleared\":true,\"reboot\":true}");
  delay(500);
  ESP.restart();
}

void setupServer() {
  AW_server.on("/api/status",   HTTP_GET,  sendJson);
  AW_server.on("/api/history",  HTTP_GET,  handleHistory);
  AW_server.on("/api/mode",    HTTP_POST, handleMode);
  AW_server.on("/api/actuator", HTTP_POST, handleActuator);
  AW_server.on("/api/wdtreset", HTTP_POST, handleWdtReset);
  AW_server.on("/api/settings", HTTP_GET,  handleSettingsGet);
  AW_server.on("/api/settings", HTTP_POST, handleSettingsPost);
  AW_server.on("/api/wifi",    HTTP_POST, handleWifiConfig);
  AW_server.on("/api/config",  HTTP_GET,  handleGetConfig);
  AW_server.on("/api/reset",   HTTP_POST, handleResetConfig);
  // Racine explicite (serveStatic ne sert que index.htm par defaut) + diagnostic
  // clair si la partition LittleFS n'a pas ete flashee.
  AW_server.on("/", HTTP_GET, []() {
    const char* candidates[] = { "/www/index.html", "/index.html" };
    for (const char* path : candidates) {
      if (LittleFS.exists(path)) {
        File f = LittleFS.open(path, "r");
        AW_server.sendHeader("Cache-Control", "no-store");
        AW_server.streamFile(f, "text/html");
        f.close();
        return;
      }
    }
    AW_server.send(500, "text/plain",
      "Interface web absente : flasher data/www/ dans la partition LittleFS "
      "(Arduino IDE : outil ESP32 Sketch Data Upload ; PlatformIO : pio run -t uploadfs)");
  });
  AW_server.serveStatic("/www/", LittleFS, "/www/");
  AW_server.begin();
}
