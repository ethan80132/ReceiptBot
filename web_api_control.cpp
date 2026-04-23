#include <Arduino.h>

#include "app_state.h"

namespace {

bool sameROI(const ROI& a, const ROI& b) {
  return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

uint32_t parseNonNegativeMs(const String& raw) {
  long value = raw.toInt();
  return value > 0 ? (uint32_t)value : 0u;
}

void resetPairRuntimeState() {
  g_detectState = WAIT_TICKET;
  waitStartMs = 0;
  g_triggerLatched = false;
  g_pairTimeoutBlockPin = -1;
  g_pairRetryCount = 0;
  g_pairRetryErrorPin = -1;
}

void clearPairErrorState() {
  resetPairRuntimeState();
  g_enabled = false;
  g_mode = MODE_MONITOR;
}

void invalidateLearnedModels(const char* reason, bool disableAutoLock) {
  resetTemplatesToDefault();
  g_displayBox = {0, 0, 0, 0};
  g_state = ST_UNKNOWN;
  g_prevState = ST_UNKNOWN;
  g_stableA = false;
  g_stableB = false;
  g_stableCountA = 0;
  g_stableCountB = 0;
  g_smoothA = 0.0f;
  g_smoothB = 0.0f;
  g_scoreA = 0.0f;
  g_scoreB = 0.0f;
  g_darkA = 0.0f;
  g_darkB = 0.0f;
  g_inkA = 0.0f;
  g_inkB = 0.0f;
  g_edgeA = 0.0f;
  g_edgeB = 0.0f;
  g_shapeA = 0.0f;
  g_shapeB = 0.0f;
  g_bandB = 0.0f;
  g_refGreen = 0.0f;
  g_boxGreen = 0.0f;
  g_sceneDelta = 0.0f;
  g_sceneValid = false;
  g_prevSceneValid = false;
  g_pageKnown = false;
  g_pageSimTicket = 0.0f;
  g_pageSimCash = 0.0f;
  g_prevRef = -1.0f;
  g_prevMeanA = -1.0f;
  g_prevMeanB = -1.0f;
  resetPairRuntimeState();
  g_lastTriggerMs = 0;
  hitA = 0;
  hitB = 0;
  g_forceRelearnROI = false;
  g_autoLearnDone = false;
  if (disableAutoLock) g_autoLock = false;
  Serial.println(String("[V30.19] invalidate learned models: ") + reason +
                 (disableAutoLock ? " / autoLock=off" : ""));
}

}  // namespace

namespace WebAPI {

void handlePreviewMode(WebServer& server) {
  bool enable = server.hasArg("on") ? (server.arg("on").toInt() != 0) : !g_livePreviewMode;
  bool ok = CameraDriver::setLivePreviewMode(enable);
  if (!ok) {
    server.send(500, "text/plain", "PREVIEW_FAIL");
    return;
  }
  server.send(200, "text/plain", g_livePreviewMode ? "PREVIEW_ON" : "PREVIEW_OFF");
}

void handleMode(WebServer& server) {
  if (server.hasArg("m")) {
    String m = server.arg("m");
    g_mode = (m == "detect") ? MODE_DETECT : MODE_MONITOR;
    if (g_mode != MODE_DETECT) resetPairRuntimeState();
    StorageNVS::requestSave();
  }
  server.send(200, "text/plain", "OK");
}

void handleStart(WebServer& server) {
  resetPairRuntimeState();
  g_mode = MODE_DETECT;
  g_enabled = true;
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleStop(WebServer& server) {
  resetPairRuntimeState();
  g_enabled = false;
  g_mode = MODE_MONITOR;
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handlePulseA(WebServer& server) {
  OutputDriver::pulseOutput(PIN_OUT_A);
  server.send(200, "text/plain", "OK");
}

void handlePulseB(WebServer& server) {
  OutputDriver::pulseOutput(PIN_OUT_B);
  server.send(200, "text/plain", "OK");
}

void handleRelayPol(WebServer& server) {
  OUT_ACTIVE_LOW = !OUT_ACTIVE_LOW;
  OutputDriver::outWrite(PIN_OUT_A, false);
  OutputDriver::outWrite(PIN_OUT_B, false);
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleCamSet(WebServer& server) {
  if (server.hasArg("bright")) CAM_BRIGHTNESS = constrain(server.arg("bright").toInt(), -2, 2);
  if (server.hasArg("contrast")) CAM_CONTRAST = constrain(server.arg("contrast").toInt(), -2, 2);
  if (server.hasArg("sat")) CAM_SATURATION = constrain(server.arg("sat").toInt(), -2, 2);
  if (server.hasArg("ae")) CAM_AE_LEVEL = constrain(server.arg("ae").toInt(), -2, 2);
  CameraDriver::applyCameraParams();
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleFocusMode(WebServer& server) {
  FOCUS_MODE = !FOCUS_MODE;
  CameraDriver::applyCameraParams();
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleLockAE(WebServer& server) {
  LOCK_AE = !LOCK_AE;
  CameraDriver::applyCameraParams();
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleRotate(WebServer& server) {
  if (server.hasArg("mode")) {
    int newMode = constrain(server.arg("mode").toInt(), 0, 3);
    bool changed = (newMode != CAM_ROTATE_MODE);
    CAM_ROTATE_MODE = newMode;
    CameraDriver::applyRotationMode();
    if (changed) invalidateLearnedModels("rotate changed", false);
    StorageNVS::requestSave();
  }
  server.send(200, "text/plain", "OK");
}

void handleSetRes(WebServer& server) {
  if (server.hasArg("mode")) {
    int newMode = constrain(server.arg("mode").toInt(), 0, 3);
    bool changed = (newMode != CAM_RES_MODE);
    CAM_RES_MODE = newMode;
    StateMachine::resModeToFrame(CAM_RES_MODE, FRAME_SIZE, FRAME_W, FRAME_H);
    clampROI_Safe(roiA, FRAME_W, FRAME_H);
    clampROI_Safe(roiB, FRAME_W, FRAME_H);
    bool ok = CameraDriver::reinitCamera();
    if (changed) invalidateLearnedModels("resolution changed", false);
    StorageNVS::requestSave();
    server.send(200, "text/plain", ok ? "OK" : "REINIT_FAIL");
    return;
  }
  server.send(200, "text/plain", "OK");
}

void handleSet(WebServer& server) {
  ROI oldA = roiA;
  ROI oldB = roiB;
  if (server.hasArg("ax")) roiA.x = server.arg("ax").toInt();
  if (server.hasArg("ay")) roiA.y = server.arg("ay").toInt();
  if (server.hasArg("aw")) roiA.w = server.arg("aw").toInt();
  if (server.hasArg("ah")) roiA.h = server.arg("ah").toInt();
  if (server.hasArg("bx")) roiB.x = server.arg("bx").toInt();
  if (server.hasArg("by")) roiB.y = server.arg("by").toInt();
  if (server.hasArg("bw")) roiB.w = server.arg("bw").toInt();
  if (server.hasArg("bh")) roiB.h = server.arg("bh").toInt();
  clampROI_Safe(roiA, FRAME_W, FRAME_H);
  clampROI_Safe(roiB, FRAME_W, FRAME_H);
  bool roiChanged = !sameROI(oldA, roiA) || !sameROI(oldB, roiB);
  if (roiChanged) invalidateLearnedModels("roi changed", true);

  if (server.hasArg("hit")) HIT_NEED = constrain(server.arg("hit").toInt(), 1, 20);
  if (server.hasArg("cool")) COOLDOWN_MS = constrain(server.arg("cool").toInt(), 0, 20000);
  if (server.hasArg("press")) PRESS_MS = parseNonNegativeMs(server.arg("press"));
  if (server.hasArg("loop")) LOOP_DELAY_MS = constrain(server.arg("loop").toInt(), 20, 500);
  if (server.hasArg("forcepct")) {
    uint8_t v = constrain(server.arg("forcepct").toInt(), 10, 100);
    RELAY_STRENGTH_PCT_A = v;
    RELAY_STRENGTH_PCT_B = v;
  }
  if (server.hasArg("rise")) {
    uint32_t v = parseNonNegativeMs(server.arg("rise"));
    RELAY_RISE_MS_A = v;
    RELAY_RISE_MS_B = v;
  }
  if (server.hasArg("hold")) {
    uint32_t v = parseNonNegativeMs(server.arg("hold"));
    RELAY_HOLD_MS_A = v;
    RELAY_HOLD_MS_B = v;
  }
  if (server.hasArg("fall")) {
    uint32_t v = parseNonNegativeMs(server.arg("fall"));
    RELAY_FALL_MS_A = v;
    RELAY_FALL_MS_B = v;
  }
  if (server.hasArg("forcea")) RELAY_STRENGTH_PCT_A = constrain(server.arg("forcea").toInt(), 10, 100);
  if (server.hasArg("forceb")) RELAY_STRENGTH_PCT_B = constrain(server.arg("forceb").toInt(), 10, 100);
  if (server.hasArg("risea")) RELAY_RISE_MS_A = parseNonNegativeMs(server.arg("risea"));
  if (server.hasArg("riseb")) RELAY_RISE_MS_B = parseNonNegativeMs(server.arg("riseb"));
  if (server.hasArg("holda")) RELAY_HOLD_MS_A = parseNonNegativeMs(server.arg("holda"));
  if (server.hasArg("holdb")) RELAY_HOLD_MS_B = parseNonNegativeMs(server.arg("holdb"));
  if (server.hasArg("falla")) RELAY_FALL_MS_A = parseNonNegativeMs(server.arg("falla"));
  if (server.hasArg("fallb")) RELAY_FALL_MS_B = parseNonNegativeMs(server.arg("fallb"));
  RELAY_KICK_PCT_A = 0;
  RELAY_KICK_PCT_B = 0;
  RELAY_KICK_MS_A = 0;
  RELAY_KICK_MS_B = 0;

  if (server.hasArg("limit")) {
    long v = server.arg("limit").toInt();
    if (v < 0) v = 0;
    COUNT_LIMIT = (uint32_t)v;
  }
  if (server.hasArg("tcount")) {
    long v = server.arg("tcount").toInt();
    if (v < 0) v = 0;
    totalCount = (uint32_t)v;
  }
  if (server.hasArg("ptout")) {
    long v = server.arg("ptout").toInt();
    if (v < 1000) v = 1000;
    if (v > 600000) v = 600000;
    PAIR_TIMEOUT_AB_MS = (uint32_t)v;
  }
  if (server.hasArg("ptout_ab")) {
    long v = server.arg("ptout_ab").toInt();
    if (v < 1000) v = 1000;
    if (v > 600000) v = 600000;
    PAIR_TIMEOUT_AB_MS = (uint32_t)v;
  }
  if (server.hasArg("ptout_ba")) {
    long v = server.arg("ptout_ba").toInt();
    if (v < 0) v = 0;
    if (v > 600000) v = 600000;
    PAIR_TIMEOUT_BA_MS = (uint32_t)v;
  }
  if (server.hasArg("prlimit")) {
    long v = server.arg("prlimit").toInt();
    if (v < 0) v = 0;
    if (v > 1000) v = 1000;
    PAIR_RETRY_LIMIT_A = (uint32_t)v;
    PAIR_RETRY_LIMIT_B = (uint32_t)v;
  }
  if (server.hasArg("prlimit_a")) {
    long v = server.arg("prlimit_a").toInt();
    if (v < 0) v = 0;
    if (v > 1000) v = 1000;
    PAIR_RETRY_LIMIT_A = (uint32_t)v;
  }
  if (server.hasArg("prlimit_b")) {
    long v = server.arg("prlimit_b").toInt();
    if (v < 0) v = 0;
    if (v > 1000) v = 1000;
    PAIR_RETRY_LIMIT_B = (uint32_t)v;
  }
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleResetCounter(WebServer& server) {
  ticketCount = 0;
  cashCount = 0;
  totalCount = 0;
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleClearPairError(WebServer& server) {
  clearPairErrorState();
  StorageNVS::requestSave();
  server.send(200, "text/plain", "OK");
}

void handleResetNVS(WebServer& server) {
  g_enabled = false;
  OutputDriver::outWrite(PIN_OUT_A, false);
  OutputDriver::outWrite(PIN_OUT_B, false);
  StorageNVS::resetNVS();
  resetDefaultsToRuntime();
  bool ok = CameraDriver::reinitCamera();
  server.send(200, "text/plain", ok ? "RESET_OK" : "RESET_REINIT_FAIL");
}

void handleRelearnROI(WebServer& server) {
  g_forceRelearnROI = true;
  g_autoLearnDone = false;
  server.send(200, "text/plain", "RELEARN_OK");
}

void handleOverlayToggle(WebServer& server) {
  g_showOverlay = !g_showOverlay;
  server.send(200, "text/plain", g_showOverlay ? "OVERLAY_ON" : "OVERLAY_OFF");
}

void handleAutoLockToggle(WebServer& server) {
  g_autoLock = !g_autoLock;
  if (g_autoLock) g_autoLearnDone = false;
  StorageNVS::requestSave();
  server.send(200, "text/plain", g_autoLock ? "AUTO_LOCK_ON" : "AUTO_LOCK_OFF");
}

}  // namespace WebAPI
