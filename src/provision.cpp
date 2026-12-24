#include "provision.h"

#include <WiFi.h>
#include <Preferences.h>

static Preferences awNet;   // espace "awnet" : reseau uniquement

bool provHasConfig() {
  awNet.begin("awnet", true);
  bool ok = awNet.isKey("ssid");
  awNet.end();
  return ok;
}

void provSave(const char* ssid, const char* pass,
              const char* ip, const char* gw, const char* mask) {
  awNet.begin("awnet", false);
  awNet.putString("ssid", ssid);
  awNet.putString("pass", pass);
  awNet.putString("ip",   ip);
  awNet.putString("gw",   gw);
  awNet.putString("mask", mask);
  awNet.end();
}

ProvCfg provLoad() {
  ProvCfg c;
  awNet.begin("awnet", true);
  c.ssid = awNet.getString("ssid", "");
  c.pass = awNet.getString("pass", "");
  c.ip   = awNet.getString("ip",   "");
  c.gw   = awNet.getString("gw",   "");
  c.mask = awNet.getString("mask", "255.255.255.0");
  awNet.end();
  return c;
}

void provClear() {
  awNet.begin("awnet", false);
  awNet.clear();
  awNet.end();
}

void provApplySta() {
  ProvCfg c = provLoad();
  if (c.ssid.length() == 0) return;
  if (c.ip.length() > 0) {                       // IP fixe optionnelle
    IPAddress ip, gw, mask;
    ip.fromString(c.ip);
    gw.fromString(c.gw);
    mask.fromString(c.mask);
    WiFi.config(ip, gw, mask);
  }
  WiFi.begin(c.ssid.c_str(), c.pass.c_str());    // reconnexion automatique
}

String provSsid() {
  return provLoad().ssid;
}
