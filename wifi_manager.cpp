#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include "app_config.h"
#include "app_state.h"

namespace {

bool g_scanRunning = false;
uint32_t g_scanStartedMs = 0;
uint32_t g_scanUpdatedMs = 0;
uint32_t g_lastApEnsureMs = 0;
String g_scanJson = "{\"status\":\"idle\",\"ssids\":[]}";

bool matchesConfiguredAlias(const char* ssid, const char* alias) {
  return ssid && ssid[0] != '\0' && alias && alias[0] != '\0' && strcmp(ssid, alias) == 0;
}

bool isLegacyAliasSsid(const char* ssid) {
  if (!ssid || ssid[0] == '\0') return false;
  return matchesConfiguredAlias(ssid, DEF_STA_SSID) || matchesConfiguredAlias(ssid, LEGACY_STA_SSID);
}

const char* alternateLegacySsid(const char* ssid) {
  if (matchesConfiguredAlias(ssid, DEF_STA_SSID)) return LEGACY_STA_SSID;
  if (matchesConfiguredAlias(ssid, LEGACY_STA_SSID)) return DEF_STA_SSID;
  return "";
}

const char* selectStaAttemptSsid(bool rotateAttempt) {
  static bool tryAlternate = false;
  if (!isLegacyAliasSsid(STA_SSID)) return STA_SSID;
  if (!rotateAttempt) {
    tryAlternate = false;
    return STA_SSID;
  }
  tryAlternate = !tryAlternate;
  return tryAlternate ? alternateLegacySsid(STA_SSID) : STA_SSID;
}

String buildScanJson(const char* status, int foundCount = 0) {
  String json;
  json.reserve(768);
  json += "{\"status\":\"";
  json += status;
  json += "\",\"ssids\":[";
  bool first = true;
  if (foundCount > 0) {
    for (int i = 0; i < foundCount; ++i) {
      String ssid = WiFi.SSID(i);
      if (!ssid.length()) continue;
      if (!first) json += ",";
      json += "\"";
      for (size_t k = 0; k < ssid.length(); ++k) {
        char c = ssid[k];
        if (c == '\\' || c == '"') json += '\\';
        json += c;
      }
      json += "\"";
      first = false;
    }
  }
  json += "]}";
  return json;
}

void pollWiFiScan() {
  if (!g_scanRunning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (n < 0) {
    g_scanRunning = false;
    g_scanJson = buildScanJson("failed");
    g_scanUpdatedMs = millis();
    WiFi.scanDelete();
    return;
  }
  g_scanRunning = false;
  g_scanJson = buildScanJson("done", n);
  g_scanUpdatedMs = millis();
  WiFi.scanDelete();
}

void ensureSoftApRunning(bool useSTA, bool force) {
  uint32_t now = millis();
  if (!force && (uint32_t)(now - g_lastApEnsureMs) < 15000) return;

  wifi_mode_t mode = WIFI_MODE_NULL;
  esp_wifi_get_mode(&mode);
  bool hasApMode = (mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA);
  if (!hasApMode) {
    WiFi.mode(useSTA ? WIFI_AP_STA : WIFI_AP);
  }

  String currentApSsid = WiFi.softAPSSID();
  if (force || !currentApSsid.length() || currentApSsid != AP_SSID) {
    bool ok = WiFi.softAP(AP_SSID, AP_PASS);
    Serial.println(String("[WIFI] softAP ensure: ") + (ok ? "OK " : "FAIL ") + AP_SSID);
  }
  g_lastApEnsureMs = now;
}

void syncConnectedStaToAlias() {
  String currentSsid = WiFi.SSID();
  if (currentSsid.length() && strcmp(STA_SSID, currentSsid.c_str()) != 0 && isLegacyAliasSsid(STA_SSID)) {
    currentSsid.toCharArray(STA_SSID, sizeof(STA_SSID));
    StorageNVS::requestSave(true);
    Serial.println(String("[WIFI] STA alias synced: ") + STA_SSID);
  }
}

}  // namespace

namespace WiFiManagerModule {

bool hasSTAConfig() {
  return STA_SSID[0] != '\0';
}

void setDefaultSTAConfig() {
  STA_ENABLED = true;
  snprintf(STA_SSID, sizeof(STA_SSID), "%s", DEF_STA_SSID);
  snprintf(STA_PASSWD, sizeof(STA_PASSWD), "%s", DEF_STA_PASS);
}

void clearSTAConfig() {
  STA_ENABLED = false;
  STA_SSID[0] = '\0';
  STA_PASSWD[0] = '\0';
}

void startWiFi() {
  bool useSTA = STA_ENABLED && hasSTAConfig();
  WiFi.persistent(false);
  WiFi.setSleep(false);
  WiFi.mode(useSTA ? WIFI_AP_STA : WIFI_AP);
  ensureSoftApRunning(useSTA, true);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  if (useSTA) {
    const char* attemptSsid = selectStaAttemptSsid(false);
    WiFi.begin(attemptSsid, STA_PASSWD);
    g_lastStaAttemptMs = millis();
    Serial.println(String("[WIFI] STA connect start: ") + attemptSsid);
  } else {
    Serial.println("[WIFI] STA disabled");
  }
}

void maintainWiFi() {
  pollWiFiScan();
  bool useSTA = STA_ENABLED && hasSTAConfig();
  ensureSoftApRunning(useSTA, false);
  if (!useSTA) return;
  if (WiFi.status() == WL_CONNECTED) {
    syncConnectedStaToAlias();
    return;
  }
  if (isWiFiScanRunning()) return;
  uint32_t now = millis();
  if ((uint32_t)(now - g_lastStaAttemptMs) < STA_RETRY_MS) return;
  WiFi.disconnect();
  delay(50);
  const char* attemptSsid = selectStaAttemptSsid(true);
  WiFi.begin(attemptSsid, STA_PASSWD);
  g_lastStaAttemptMs = now;
  Serial.println(String("[WIFI] STA reconnect: ") + attemptSsid);
}

void beginWiFiScan() {
  if (g_scanRunning) return;
  WiFi.scanDelete();
  g_scanJson = buildScanJson("running");
  g_scanRunning = true;
  g_scanStartedMs = millis();
  g_scanUpdatedMs = g_scanStartedMs;
  int rc = WiFi.scanNetworks(true, false, false, 80);
  if (rc != WIFI_SCAN_RUNNING) {
    g_scanRunning = false;
    g_scanJson = buildScanJson("failed");
    g_scanUpdatedMs = millis();
    ensureSoftApRunning(STA_ENABLED && STA_SSID[0] != '\0', true);
  }
}

String getWiFiScanJson() {
  pollWiFiScan();
  if (!g_scanRunning) ensureSoftApRunning(STA_ENABLED && STA_SSID[0] != '\0', true);
  return g_scanJson;
}

bool isWiFiScanRunning() {
  pollWiFiScan();
  return g_scanRunning;
}

}  // namespace WiFiManagerModule
