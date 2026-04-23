#include <Arduino.h>
#include <WiFi.h>
#include <esp_heap_caps.h>

#include "app_state.h"

namespace {

class JsonBuilder {
public:
  String s;
  bool first;

  explicit JsonBuilder(size_t reserveSize = 2048) : first(true) {
    s.reserve(reserveSize);
    s = "{";
  }

  void add(const char* key, const char* value, bool quote = true) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    if (quote) s += "\"";
    s += value;
    if (quote) s += "\"";
  }

  void add(const char* key, const String& value, bool quote = true) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    if (quote) s += "\"";
    s += value;
    if (quote) s += "\"";
  }

  void add(const char* key, int value) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += String(value);
  }

  void add(const char* key, uint32_t value) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += String(value);
  }

  void add(const char* key, float value, int decimals = 3) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += String(value, decimals);
  }

  void add(const char* key, bool value) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += (value ? "true" : "false");
  }

  String end() {
    s += "}";
    return s;
  }

private:
  void comma() {
    if (!first) s += ",";
    first = false;
  }
};

uint32_t cooldownLeftMs() {
  uint32_t dt = millis() - g_lastTriggerMs;
  if (dt < COOLDOWN_MS) return COOLDOWN_MS - dt;
  return 0;
}

bool staConnected() {
  return WiFi.status() == WL_CONNECTED;
}

String activeStaSsid() {
  if (staConnected()) {
    String current = WiFi.SSID();
    if (current.length()) return current;
  }
  return String(STA_SSID);
}

const char* pairWaitDir() {
  if (g_detectState == WAIT_CASH) return "AB";
  if (g_detectState == WAIT_A_AFTER_B) return "BA";
  return "NO";
}

const char* detectStateName() {
  if (g_detectState == WAIT_CASH) return "WAIT_CASH";
  if (g_detectState == WAIT_A_AFTER_B) return "WAIT_A_AFTER_B";
  return "WAIT_TICKET";
}

const char* pairBlockDir() {
  if (g_pairTimeoutBlockPin == PIN_OUT_A) return "A";
  if (g_pairTimeoutBlockPin == PIN_OUT_B) return "B";
  return "NO";
}

const char* pairRetryDir() {
  if (g_pairRetryCount == 0) return "NO";
  if (g_detectState == WAIT_CASH) return "A";
  if (g_detectState == WAIT_A_AFTER_B) return "B";
  return "NO";
}

const char* pairErrorDir() {
  if (g_pairRetryErrorPin == PIN_OUT_A) return "A";
  if (g_pairRetryErrorPin == PIN_OUT_B) return "B";
  return "NO";
}

uint32_t pairRetryLimitLegacy() {
  if (PAIR_RETRY_LIMIT_A == PAIR_RETRY_LIMIT_B) return PAIR_RETRY_LIMIT_A;
  return max(PAIR_RETRY_LIMIT_A, PAIR_RETRY_LIMIT_B);
}

bool pulseBusy() {
  return OutputDriver::isPulseBusy(PIN_OUT_A) || OutputDriver::isPulseBusy(PIN_OUT_B);
}

bool closingAB() {
  return g_detectState == WAIT_CASH && g_stableB && !g_stableA;
}

bool closingBA() {
  return g_detectState == WAIT_A_AFTER_B && g_stableA && !g_stableB;
}

bool zeroPairCounts() {
  return ticketCount == 0 && cashCount == 0;
}

bool latchReleaseByCurrentScreen() {
  return (!g_stableA && !g_stableB) ||
         closingAB() ||
         ((g_detectState == WAIT_TICKET || g_detectState == WAIT_A_AFTER_B) && g_stableA && !g_stableB) ||
         (g_detectState == WAIT_TICKET && g_stableB && !g_stableA && !zeroPairCounts());
}

uint32_t msLeftSince(uint32_t startMs, uint32_t totalMs) {
  if (startMs == 0 || totalMs == 0) return 0;
  uint32_t elapsed = millis() - startMs;
  if (elapsed >= totalMs) return 0;
  return totalMs - elapsed;
}

uint32_t pairTimeoutLeftMs() {
  if (g_detectState == WAIT_CASH) return msLeftSince(waitStartMs, PAIR_TIMEOUT_AB_MS);
  if (g_detectState == WAIT_A_AFTER_B) return msLeftSince(waitStartMs, PAIR_TIMEOUT_BA_MS);
  return 0;
}

const char* actionNextPin() {
  if (g_detectState == WAIT_TICKET && g_stableA && !g_stableB && g_pairTimeoutBlockPin != PIN_OUT_A) return "A(GPIO39)";
  if (g_detectState == WAIT_TICKET && g_stableB && !g_stableA && g_pairTimeoutBlockPin != PIN_OUT_B && !zeroPairCounts()) return "B(GPIO40)";
  if (g_detectState == WAIT_CASH && g_stableB && !g_stableA) return "B(GPIO40)";
  if (g_detectState == WAIT_A_AFTER_B && g_stableA && !g_stableB && g_pairTimeoutBlockPin != PIN_OUT_A) return "A(GPIO39)";
  return "無";
}

uint32_t actionCountdownMs() {
  uint32_t pairLeft = pairTimeoutLeftMs();
  if (pairLeft > 0) return pairLeft;
  if (!closingAB() && !closingBA()) return cooldownLeftMs();
  return 0;
}

const char* actionCountdownKind() {
  if (pairTimeoutLeftMs() > 0) return "配對 timeout";
  if (actionCountdownMs() > 0) return "冷卻";
  return "無";
}

String actionStatusText() {
  if (g_pairRetryErrorPin == PIN_OUT_A) return "停機：A 重試超限，請清除配對錯誤";
  if (g_pairRetryErrorPin == PIN_OUT_B) return "停機：B 重試超限，請清除配對錯誤";
  if (!g_enabled) return "未啟動：請按開始偵測";
  if (g_mode != MODE_DETECT) return "監控模式：不會自動輸出";
  if (!g_cameraReady) return "等待：相機未就緒";
  if (COUNT_LIMIT > 0 && totalCount >= COUNT_LIMIT) return "停機：已達 COUNT_LIMIT";
  if (pulseBusy()) return "等待：GPIO 輸出波形尚未結束";

  uint32_t cd = cooldownLeftMs();
  if (cd > 0 && !closingAB() && !closingBA()) return "等待：冷卻倒數中";

  if (g_pairTimeoutBlockPin == PIN_OUT_A) return "等待：A timeout 後需先離開 A 畫面";
  if (g_pairTimeoutBlockPin == PIN_OUT_B) return "等待：B timeout 後需先離開 B 畫面";

  if (g_triggerLatched && !latchReleaseByCurrentScreen()) return "等待：防連打鎖，需畫面切換後才會再打";

  if (g_detectState == WAIT_CASH) {
    if (g_stableB && !g_stableA) return "準備：配對完成，下一步輸出 B";
    if (PAIR_TIMEOUT_AB_MS == 0) return "等待：A 已輸出，正在等 B，timeout 關閉";
    return "等待：A 已輸出，正在等 B";
  }
  if (g_detectState == WAIT_A_AFTER_B) {
    if (g_stableA && !g_stableB) return "準備：配對完成，下一步輸出 A";
    if (PAIR_TIMEOUT_BA_MS == 0) return "等待：B 已輸出，正在等 A，timeout 關閉";
    return "等待：B 已輸出，正在等 A";
  }
  if (g_detectState == WAIT_TICKET && g_stableA && !g_stableB) return "準備：看到門票，下一步輸出 A";
  if (g_detectState == WAIT_TICKET && g_stableB && !g_stableA) {
    if (zeroPairCounts()) return "禁止：0/0 起始狀態看到現金，不輸出 B";
    return "準備：看到現金，下一步輸出 B";
  }
  return "等待：尚未穩定辨識到 A 或 B";
}

void addActionFields(JsonBuilder& j) {
  j.add("actionStatus", actionStatusText());
  j.add("actionNext", actionNextPin());
  j.add("actionCountdownMs", actionCountdownMs());
  j.add("actionCountdownKind", actionCountdownKind());
  j.add("pairTimeoutLeftMs", pairTimeoutLeftMs());
  j.add("pulseBusy", pulseBusy());
}

void sendWifiOnlyStatus(WebServer& server) {
  JsonBuilder j(320);
  bool staOk = staConnected();
  j.add("version", FW_VERSION);
  j.add("apModeRestricted", true);
  j.add("apSsid", AP_SSID);
  j.add("apIp", WiFi.softAPIP().toString());
  j.add("staConfigured", WiFiManagerModule::hasSTAConfig());
  j.add("staEnabled", STA_ENABLED);
  j.add("staConnected", staOk);
  j.add("staSsid", activeStaSsid());
  j.add("staIp", staOk ? WiFi.localIP().toString() : String("-"));
  server.send(200, "application/json", j.end());
}

}  // namespace

namespace WebAPI {

void handleStatus(WebServer& server) {
  if (WebAccess::isSoftApRequest(server)) {
    sendWifiOnlyStatus(server);
    return;
  }
  JsonBuilder j(3000);
  bool staOk = staConnected();

  j.add("version", FW_VERSION);
  j.add("mode", StateMachine::modeName(g_mode));
  j.add("enabled", g_enabled);
  j.add("state", StateMachine::stateName(g_state));
  j.add("relay", OUT_ACTIVE_LOW ? "active-low" : "active-high");
  j.add("apSsid", AP_SSID);
  j.add("apIp", WiFi.softAPIP().toString());
  j.add("staEnabled", STA_ENABLED);
  j.add("staConnected", staOk);
  j.add("staSsid", activeStaSsid());
  j.add("staIp", staOk ? WiFi.localIP().toString() : String("-"));

  j.add("ax", roiA.x); j.add("ay", roiA.y); j.add("aw", roiA.w); j.add("ah", roiA.h);
  j.add("bx", roiB.x); j.add("by", roiB.y); j.add("bw", roiB.w); j.add("bh", roiB.h);
  j.add("rx", roiRef.x); j.add("ry", roiRef.y); j.add("rw", roiRef.w); j.add("rh", roiRef.h);

  j.add("v17ShowOverlay", g_showOverlay);
  j.add("stableA", g_stableA);
  j.add("stableB", g_stableB);
  j.add("latched", g_triggerLatched);

  j.add("edgeA", g_edgeA, 3);
  j.add("edgeB", g_edgeB, 3);
  j.add("darkA", g_darkA, 3);
  j.add("darkB", g_darkB, 3);
  j.add("inkA", g_inkA, 3);
  j.add("inkB", g_inkB, 3);
  j.add("shapeA", g_shapeA, 3);
  j.add("shapeB", g_shapeB, 3);
  j.add("bandB", g_bandB, 3);
  j.add("pageSimTicket", g_pageSimTicket, 3);
  j.add("pageSimCash", g_pageSimCash, 3);
  j.add("refGreen", g_refGreen, 3);
  j.add("boxGreen", g_boxGreen, 3);
  j.add("sceneDelta", g_sceneDelta, 3);
  j.add("sceneValid", g_sceneValid);
  j.add("pageKnown", g_pageKnown);
  j.add("cameraReady", g_cameraReady);
  j.add("cameraErr", g_lastCameraErr);
  j.add("heapFree", (uint32_t)ESP.getFreeHeap());
  j.add("heapMin", (uint32_t)ESP.getMinFreeHeap());
  j.add("heapLargest", (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  j.add("psramFree", (uint32_t)ESP.getFreePsram());
  j.add("psramSize", (uint32_t)ESP.getPsramSize());
  j.add("lastJpgMs", (uint32_t)g_lastJpgEncodeMs);
  j.add("avgJpgMs", g_avgJpgEncodeMs, 1);
  j.add("maxJpgMs", (uint32_t)g_maxJpgEncodeMs);
  j.add("jpgFailCount", (uint32_t)g_jpgFailCount);
  j.add("lastLoopMs", (uint32_t)g_lastLoopMs);
  j.add("avgLoopMs", g_avgLoopMs, 1);
  j.add("maxLoopMs", (uint32_t)g_maxLoopMs);
  j.add("learnedTicket", g_hasLearnedTicketTemplate);
  j.add("learnedCash", g_hasLearnedCashTemplate);
  j.add("learnedTicketPage", g_hasLearnedTicketPageProfile);
  j.add("learnedCashPage", g_hasLearnedCashPageProfile);
  j.add("scoreA", g_scoreA, 3);
  j.add("scoreB", g_scoreB, 3);
  j.add("smoothA", g_smoothA, 3);
  j.add("smoothB", g_smoothB, 3);

  j.add("autoLock", g_autoLock);
  j.add("isLocked", g_autoLearnDone);

  j.add("CAM_BRIGHTNESS", CAM_BRIGHTNESS);
  j.add("CAM_CONTRAST", CAM_CONTRAST);
  j.add("CAM_SATURATION", CAM_SATURATION);
  j.add("CAM_AE_LEVEL", CAM_AE_LEVEL);
  j.add("ROTATE_MODE", CAM_ROTATE_MODE);
  j.add("ROTATE_NAME", StateMachine::rotateModeName(CAM_ROTATE_MODE));
  j.add("RES_MODE", CAM_RES_MODE);
  j.add("RES_NAME", StateMachine::resModeName(CAM_RES_MODE));
  j.add("FRAME_W", FRAME_W);
  j.add("FRAME_H", FRAME_H);
  j.add("FOCUS_MODE", FOCUS_MODE);
  j.add("LOCK_AE", LOCK_AE);

  j.add("HIT_NEED", (int)HIT_NEED);
  j.add("COOLDOWN_MS", (int)COOLDOWN_MS);
  j.add("cooldownLeft", cooldownLeftMs());
  j.add("PRESS_MS", OutputDriver::effectivePressMs());
  j.add("RELAY_RISE_MS", RELAY_RISE_MS_A);
  j.add("RELAY_STRENGTH_PCT_A", (int)RELAY_STRENGTH_PCT_A);
  j.add("RELAY_STRENGTH_PCT_B", (int)RELAY_STRENGTH_PCT_B);
  j.add("RELAY_RISE_MS_A", RELAY_RISE_MS_A);
  j.add("RELAY_RISE_MS_B", RELAY_RISE_MS_B);
  j.add("RELAY_HOLD_MS_A", RELAY_HOLD_MS_A);
  j.add("RELAY_HOLD_MS_B", RELAY_HOLD_MS_B);
  j.add("RELAY_FALL_MS_A", RELAY_FALL_MS_A);
  j.add("RELAY_FALL_MS_B", RELAY_FALL_MS_B);
  j.add("RELAY_KICK_PCT", 0);
  j.add("RELAY_KICK_MS", 0);
  j.add("EFFECTIVE_PRESS_MS", OutputDriver::effectivePressMs());
  j.add("RELAY_STRENGTH_PCT", (int)RELAY_STRENGTH_PCT_A);
  j.add("LOOP_DELAY_MS", (int)LOOP_DELAY_MS);
  j.add("ticketCount", (uint32_t)ticketCount);
  j.add("cashCount", (uint32_t)cashCount);
  j.add("totalCount", (uint32_t)totalCount);
  j.add("COUNT_LIMIT", (uint32_t)COUNT_LIMIT);
  j.add("PAIR_TIMEOUT_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_AB_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_BA_MS", (uint32_t)PAIR_TIMEOUT_BA_MS);
  j.add("PAIR_RETRY_LIMIT", pairRetryLimitLegacy());
  j.add("PAIR_RETRY_LIMIT_A", (uint32_t)PAIR_RETRY_LIMIT_A);
  j.add("PAIR_RETRY_LIMIT_B", (uint32_t)PAIR_RETRY_LIMIT_B);
  j.add("detectState", detectStateName());

  j.add("waitingCash", g_detectState == WAIT_CASH);
  j.add("waitingTicketBA", g_detectState == WAIT_A_AFTER_B);
  j.add("pairWaitDir", pairWaitDir());
  j.add("pairBlockDir", pairBlockDir());
  j.add("pairRetryDir", pairRetryDir());
  j.add("pairRetryCount", (uint32_t)g_pairRetryCount);
  j.add("pairErrorDir", pairErrorDir());
  j.add("pairErrorActive", g_pairRetryErrorPin != -1);
  addActionFields(j);
  j.add("lastStateChangeMs", (uint32_t)g_lastStateChangeMs);
  j.add("lastSwitchMarkMs", (uint32_t)g_lastSwitchMarkMs);
  j.add("decisionLatencyMs", (uint32_t)g_lastDecisionLatencyMs);
  j.add("FPS", g_fps, 1);
  server.send(200, "application/json", j.end());
}

void handleLiveStatus(WebServer& server) {
  JsonBuilder j(1800);
  bool staOk = staConnected();

  j.add("version", FW_VERSION);
  j.add("mode", StateMachine::modeName(g_mode));
  j.add("enabled", g_enabled);
  j.add("state", StateMachine::stateName(g_state));
  j.add("ROTATE_NAME", StateMachine::rotateModeName(CAM_ROTATE_MODE));
  j.add("FPS", g_fps, 1);
  j.add("cooldownLeft", cooldownLeftMs());
  j.add("rx", roiRef.x); j.add("ry", roiRef.y); j.add("rw", roiRef.w); j.add("rh", roiRef.h);
  j.add("refGreen", g_refGreen, 3);
  j.add("boxGreen", g_boxGreen, 3);
  j.add("sceneDelta", g_sceneDelta, 3);
  j.add("apSsid", AP_SSID);
  j.add("apIp", WiFi.softAPIP().toString());
  j.add("staConnected", staOk);
  j.add("staIp", staOk ? WiFi.localIP().toString() : String("-"));
  j.add("staEnabled", STA_ENABLED);
  j.add("staSsid", activeStaSsid());
  j.add("cameraReady", g_cameraReady);
  j.add("latched", g_triggerLatched);
  j.add("isLocked", g_autoLearnDone);
  j.add("sceneValid", g_sceneValid);
  j.add("pageKnown", g_pageKnown);
  j.add("learnedTicket", g_hasLearnedTicketTemplate);
  j.add("learnedCash", g_hasLearnedCashTemplate);
  j.add("stableA", g_stableA);
  j.add("stableB", g_stableB);
  j.add("shapeA", g_shapeA, 3);
  j.add("inkA", g_inkA, 3);
  j.add("scoreA", g_scoreA, 3);
  j.add("shapeB", g_shapeB, 3);
  j.add("bandB", g_bandB, 3);
  j.add("scoreB", g_scoreB, 3);
  j.add("autoLock", g_autoLock);
  j.add("ticketCount", (uint32_t)ticketCount);
  j.add("cashCount", (uint32_t)cashCount);
  j.add("totalCount", (uint32_t)totalCount);
  j.add("RELAY_RISE_MS", RELAY_RISE_MS_A);
  j.add("RELAY_STRENGTH_PCT_A", (int)RELAY_STRENGTH_PCT_A);
  j.add("RELAY_STRENGTH_PCT_B", (int)RELAY_STRENGTH_PCT_B);
  j.add("RELAY_RISE_MS_A", RELAY_RISE_MS_A);
  j.add("RELAY_RISE_MS_B", RELAY_RISE_MS_B);
  j.add("RELAY_HOLD_MS_A", RELAY_HOLD_MS_A);
  j.add("RELAY_HOLD_MS_B", RELAY_HOLD_MS_B);
  j.add("RELAY_FALL_MS_A", RELAY_FALL_MS_A);
  j.add("RELAY_FALL_MS_B", RELAY_FALL_MS_B);
  j.add("RELAY_KICK_PCT", 0);
  j.add("RELAY_KICK_MS", 0);
  j.add("PRESS_MS", OutputDriver::effectivePressMs());
  j.add("EFFECTIVE_PRESS_MS_A", OutputDriver::effectivePressMsForPin(PIN_OUT_A));
  j.add("EFFECTIVE_PRESS_MS_B", OutputDriver::effectivePressMsForPin(PIN_OUT_B));
  j.add("EFFECTIVE_PRESS_MS", OutputDriver::effectivePressMs());
  j.add("RELAY_STRENGTH_PCT", (int)RELAY_STRENGTH_PCT_A);
  j.add("waitingCash", g_detectState == WAIT_CASH);
  j.add("waitingTicketBA", g_detectState == WAIT_A_AFTER_B);
  j.add("pairWaitDir", pairWaitDir());
  j.add("pairBlockDir", pairBlockDir());
  j.add("pairRetryDir", pairRetryDir());
  j.add("pairRetryCount", (uint32_t)g_pairRetryCount);
  j.add("PAIR_TIMEOUT_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_AB_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_BA_MS", (uint32_t)PAIR_TIMEOUT_BA_MS);
  j.add("PAIR_RETRY_LIMIT", pairRetryLimitLegacy());
  j.add("PAIR_RETRY_LIMIT_A", (uint32_t)PAIR_RETRY_LIMIT_A);
  j.add("PAIR_RETRY_LIMIT_B", (uint32_t)PAIR_RETRY_LIMIT_B);
  j.add("pairErrorDir", pairErrorDir());
  j.add("pairErrorActive", g_pairRetryErrorPin != -1);
  j.add("detectState", detectStateName());
  addActionFields(j);
  j.add("lastStateChangeMs", (uint32_t)g_lastStateChangeMs);
  j.add("lastSwitchMarkMs", (uint32_t)g_lastSwitchMarkMs);
  j.add("decisionLatencyMs", (uint32_t)g_lastDecisionLatencyMs);
  j.add("FOCUS_MODE", FOCUS_MODE);
  j.add("LOCK_AE", LOCK_AE);
  server.send(200, "application/json", j.end());
}

void handleState(WebServer& server) {
  server.send(200, "text/plain", StateMachine::stateName(g_state));
}

void handleStateFast(WebServer& server) {
  JsonBuilder j(1800);
  bool staOk = staConnected();
  bool limitReached = (COUNT_LIMIT > 0 && totalCount >= COUNT_LIMIT);

  j.add("version", FW_VERSION);
  j.add("state", StateMachine::stateName(g_state));
  j.add("cooldownLeft", cooldownLeftMs());
  j.add("lastStateChangeMs", (uint32_t)g_lastStateChangeMs);
  j.add("ticketCount", (uint32_t)ticketCount);
  j.add("cashCount", (uint32_t)cashCount);
  j.add("totalCount", (uint32_t)totalCount);
  j.add("waitingCash", g_detectState == WAIT_CASH);
  j.add("waitingTicketBA", g_detectState == WAIT_A_AFTER_B);
  j.add("pairWaitDir", pairWaitDir());
  j.add("pairBlockDir", pairBlockDir());
  j.add("pairRetryDir", pairRetryDir());
  j.add("pairRetryCount", (uint32_t)g_pairRetryCount);
  j.add("pairErrorDir", pairErrorDir());
  j.add("pairErrorActive", g_pairRetryErrorPin != -1);
  addActionFields(j);
  j.add("resMode", CAM_RES_MODE);
  j.add("rotateMode", CAM_ROTATE_MODE);
  j.add("focusMode", FOCUS_MODE);
  j.add("lockAE", LOCK_AE);
  j.add("autoLock", g_autoLock);
  j.add("enabled", g_enabled);
  j.add("mode", StateMachine::modeName(g_mode));
  j.add("countLimit", (uint32_t)COUNT_LIMIT);
  j.add("limitReached", limitReached);
  j.add("previewMode", g_livePreviewMode);
  j.add("FPS", g_fps, 1);
  j.add("HIT_NEED", (int)HIT_NEED);
  j.add("COOLDOWN_MS", (int)COOLDOWN_MS);
  j.add("PRESS_MS", OutputDriver::effectivePressMs());
  j.add("RELAY_RISE_MS", RELAY_RISE_MS_A);
  j.add("RELAY_STRENGTH_PCT_A", (int)RELAY_STRENGTH_PCT_A);
  j.add("RELAY_STRENGTH_PCT_B", (int)RELAY_STRENGTH_PCT_B);
  j.add("RELAY_RISE_MS_A", RELAY_RISE_MS_A);
  j.add("RELAY_RISE_MS_B", RELAY_RISE_MS_B);
  j.add("RELAY_HOLD_MS_A", RELAY_HOLD_MS_A);
  j.add("RELAY_HOLD_MS_B", RELAY_HOLD_MS_B);
  j.add("RELAY_FALL_MS_A", RELAY_FALL_MS_A);
  j.add("RELAY_FALL_MS_B", RELAY_FALL_MS_B);
  j.add("RELAY_KICK_PCT", 0);
  j.add("RELAY_KICK_MS", 0);
  j.add("EFFECTIVE_PRESS_MS_A", OutputDriver::effectivePressMsForPin(PIN_OUT_A));
  j.add("EFFECTIVE_PRESS_MS_B", OutputDriver::effectivePressMsForPin(PIN_OUT_B));
  j.add("EFFECTIVE_PRESS_MS", OutputDriver::effectivePressMs());
  j.add("RELAY_STRENGTH_PCT", (int)RELAY_STRENGTH_PCT_A);
  j.add("LOOP_DELAY_MS", (int)LOOP_DELAY_MS);
  j.add("COUNT_LIMIT", (uint32_t)COUNT_LIMIT);
  j.add("PAIR_TIMEOUT_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_AB_MS", (uint32_t)PAIR_TIMEOUT_AB_MS);
  j.add("PAIR_TIMEOUT_BA_MS", (uint32_t)PAIR_TIMEOUT_BA_MS);
  j.add("PAIR_RETRY_LIMIT", pairRetryLimitLegacy());
  j.add("PAIR_RETRY_LIMIT_A", (uint32_t)PAIR_RETRY_LIMIT_A);
  j.add("PAIR_RETRY_LIMIT_B", (uint32_t)PAIR_RETRY_LIMIT_B);
  j.add("detectState", detectStateName());
  j.add("apSsid", AP_SSID);
  j.add("apIp", WiFi.softAPIP().toString());
  j.add("staEnabled", STA_ENABLED);
  j.add("staConnected", staOk);
  j.add("staSsid", activeStaSsid());
  j.add("staIp", staOk ? WiFi.localIP().toString() : String("-"));
  j.add("refGreen", g_refGreen, 3);
  j.add("boxGreen", g_boxGreen, 3);
  j.add("sceneDelta", g_sceneDelta, 3);
  j.add("cameraReady", g_cameraReady);
  j.add("latched", g_triggerLatched);
  j.add("isLocked", g_autoLearnDone);
  j.add("sceneValid", g_sceneValid);
  j.add("pageKnown", g_pageKnown);
  j.add("learnedTicket", g_hasLearnedTicketTemplate);
  j.add("learnedCash", g_hasLearnedCashTemplate);
  j.add("stableA", g_stableA);
  j.add("stableB", g_stableB);
  j.add("shapeA", g_shapeA, 3);
  j.add("inkA", g_inkA, 3);
  j.add("scoreA", g_scoreA, 3);
  j.add("shapeB", g_shapeB, 3);
  j.add("bandB", g_bandB, 3);
  j.add("scoreB", g_scoreB, 3);
  server.send(200, "application/json", j.end());
}

}  // namespace WebAPI
