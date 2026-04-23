#include <WiFi.h>

#include "app_state.h"

namespace WebAPI {
void handlePreviewMode(WebServer& server);
void handleStatus(WebServer& server);
void handleLiveStatus(WebServer& server);
void handleState(WebServer& server);
void handleStateFast(WebServer& server);
void handleMarkSwitch(WebServer& server);
void handleBenchReset(WebServer& server);
void handleBenchStatus(WebServer& server);
void handleMode(WebServer& server);
void handleStart(WebServer& server);
void handleStop(WebServer& server);
void handlePulseA(WebServer& server);
void handlePulseB(WebServer& server);
void handleRelayPol(WebServer& server);
void handleCamSet(WebServer& server);
void handleFocusMode(WebServer& server);
void handleLockAE(WebServer& server);
void handleRotate(WebServer& server);
void handleSetRes(WebServer& server);
void handleSet(WebServer& server);
void handleResetCounter(WebServer& server);
void handleClearPairError(WebServer& server);
void handleResetNVS(WebServer& server);
void handleRelearnROI(WebServer& server);
void handleOverlayToggle(WebServer& server);
void handleAutoLockToggle(WebServer& server);
void handleWiFiCfg(WebServer& server);
void handleWiFiScan(WebServer& server);
void handleLearnTicket(WebServer& server);
void handleLearnCash(WebServer& server);
void handleClearTemplates(WebServer& server);
void handleOTA(WebServer& server);
void handleUpdateComplete(WebServer& server);
void handleUpdateUpload(WebServer& server);
}

namespace {

bool isSameIp(const IPAddress& a, const IPAddress& b) {
  for (int i = 0; i < 4; ++i) {
    if (a[i] != b[i]) return false;
  }
  return true;
}

bool isSoftApAllowedPath(const String& uri) {
  return uri == "/" || uri == "/status" || uri == "/wifiCfg" || uri == "/wifiScan";
}

}  // namespace

namespace WebAccess {

bool isSoftApRequest(WebServer& server) {
  String host = server.hostHeader();
  host.trim();
  int colon = host.indexOf(':');
  if (colon >= 0) host.remove(colon);
  String apIp = WiFi.softAPIP().toString();
  if (host.length() == 0) return false;
  return host == apIp;
}

bool rejectIfSoftApRestricted(WebServer& server) {
  if (!isSoftApRequest(server)) return false;
  if (isSoftApAllowedPath(server.uri())) return false;
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "0");
  server.send(403, "application/json", "{\"ok\":false,\"error\":\"AP_WIFI_ONLY\"}");
  return true;
}

}  // namespace WebAccess

namespace WebRoutes {

void registerRoutes(WebServer& httpServer) {
  static const char* headerKeys[] = {"User-Agent"};
  httpServer.collectHeaders(headerKeys, 1);

  auto guarded = [](void (*handler)(WebServer&)) {
    return [handler]() {
      if (WebAccess::rejectIfSoftApRestricted(server)) return;
      handler(server);
    };
  };

  httpServer.on("/", []() { WebUI::sendRootPage(server); });
  httpServer.on("/full", guarded(WebUI::sendFullPage));
  httpServer.on("/m", guarded(WebUI::sendMobileHomePage));
  httpServer.on("/mobile", guarded(WebUI::sendMobileHomePage));
  httpServer.on("/m/count", guarded(WebUI::sendMobileCountPage));
  httpServer.on("/m/params", guarded(WebUI::sendMobileParamsPage));
  httpServer.on("/m/vision", guarded(WebUI::sendMobileVisionPage));
  httpServer.on("/jpg", guarded(WebMedia::handleJpg));
  httpServer.on("/stream", guarded(WebMedia::handleStream));
  httpServer.on("/status", guarded(WebAPI::handleStatus));
  httpServer.on("/liveStatus", guarded(WebAPI::handleLiveStatus));
  httpServer.on("/state", guarded(WebAPI::handleState));
  httpServer.on("/stateFast", guarded(WebAPI::handleStateFast));
  httpServer.on("/previewmode", guarded(WebAPI::handlePreviewMode));
  httpServer.on("/markSwitch", guarded(WebAPI::handleMarkSwitch));
  httpServer.on("/benchReset", guarded(WebAPI::handleBenchReset));
  httpServer.on("/benchStatus", guarded(WebAPI::handleBenchStatus));
  httpServer.on("/mode", guarded(WebAPI::handleMode));
  httpServer.on("/start", guarded(WebAPI::handleStart));
  httpServer.on("/stop", guarded(WebAPI::handleStop));
  httpServer.on("/pulseA", guarded(WebAPI::handlePulseA));
  httpServer.on("/pulseB", guarded(WebAPI::handlePulseB));
  httpServer.on("/relayPol", guarded(WebAPI::handleRelayPol));
  httpServer.on("/camset", guarded(WebAPI::handleCamSet));
  httpServer.on("/focusmode", guarded(WebAPI::handleFocusMode));
  httpServer.on("/lockae", guarded(WebAPI::handleLockAE));
  httpServer.on("/rotate", guarded(WebAPI::handleRotate));
  httpServer.on("/setres", guarded(WebAPI::handleSetRes));
  httpServer.on("/set", guarded(WebAPI::handleSet));
  httpServer.on("/wifiCfg", guarded(WebAPI::handleWiFiCfg));
  httpServer.on("/wifiScan", guarded(WebAPI::handleWiFiScan));
  httpServer.on("/resetCounter", guarded(WebAPI::handleResetCounter));
  httpServer.on("/clearPairError", guarded(WebAPI::handleClearPairError));
  httpServer.on("/resetNVS", guarded(WebAPI::handleResetNVS));
  httpServer.on("/relearnroi", guarded(WebAPI::handleRelearnROI));
  httpServer.on("/overlaytoggle", guarded(WebAPI::handleOverlayToggle));
  httpServer.on("/autolocktoggle", guarded(WebAPI::handleAutoLockToggle));
  httpServer.on("/learnTicket", guarded(WebAPI::handleLearnTicket));
  httpServer.on("/learnCash", guarded(WebAPI::handleLearnCash));
  httpServer.on("/clearTemplates", guarded(WebAPI::handleClearTemplates));
  httpServer.on("/ota", HTTP_GET, guarded(WebAPI::handleOTA));
  httpServer.on("/update", HTTP_POST,
    []() {
      if (WebAccess::rejectIfSoftApRestricted(server)) return;
      WebAPI::handleUpdateComplete(server);
    },
    []() {
      if (WebAccess::rejectIfSoftApRestricted(server)) return;
      WebAPI::handleUpdateUpload(server);
    });
}

}  // namespace WebRoutes
