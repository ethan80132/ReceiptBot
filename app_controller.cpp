#include <Arduino.h>
#include <cstring>

#include "app_state.h"

bool STA_ENABLED = true;
char STA_SSID[33] = "";
char STA_PASSWD[65] = "";
uint32_t g_lastStaAttemptMs = 0;

bool OUT_ACTIVE_LOW = false;

uint32_t PRESS_MS = DEF_PRESS_MS;
uint16_t LOOP_DELAY_MS = DEF_LOOP_DELAY_MS;
uint8_t HIT_NEED = DEF_HIT_NEED;
uint16_t COOLDOWN_MS = DEF_COOLDOWN_MS;
uint8_t RELAY_STRENGTH_PCT_A = DEF_RELAY_STRENGTH_PCT_A;
uint8_t RELAY_STRENGTH_PCT_B = DEF_RELAY_STRENGTH_PCT_B;
uint32_t RELAY_RISE_MS_A = DEF_RELAY_RISE_MS_A;
uint32_t RELAY_RISE_MS_B = DEF_RELAY_RISE_MS_B;
uint32_t RELAY_HOLD_MS_A = DEF_RELAY_HOLD_MS_A;
uint32_t RELAY_HOLD_MS_B = DEF_RELAY_HOLD_MS_B;
uint32_t RELAY_FALL_MS_A = DEF_RELAY_FALL_MS_A;
uint32_t RELAY_FALL_MS_B = DEF_RELAY_FALL_MS_B;
uint8_t RELAY_KICK_PCT_A = DEF_RELAY_KICK_PCT_A;
uint8_t RELAY_KICK_PCT_B = DEF_RELAY_KICK_PCT_B;
uint16_t RELAY_KICK_MS_A = DEF_RELAY_KICK_MS_A;
uint16_t RELAY_KICK_MS_B = DEF_RELAY_KICK_MS_B;

int CAM_BRIGHTNESS = DEF_BRIGHTNESS;
int CAM_CONTRAST = DEF_CONTRAST;
int CAM_SATURATION = DEF_SATURATION;
int CAM_AE_LEVEL = DEF_AE_LEVEL;
int CAM_ROTATE_MODE = DEF_ROTATE_MODE;
int CAM_RES_MODE = DEF_RES_MODE;
bool FOCUS_MODE = false;
bool LOCK_AE = false;

bool g_enabled = false;
uint32_t g_lastTriggerMs = 0;

framesize_t FRAME_SIZE = FRAMESIZE_QVGA;
int FRAME_W = 320;
int FRAME_H = 240;
pixformat_t PIX_FORMAT = PIXFORMAT_RGB565;
bool g_livePreviewMode = false;

ROI roiA = {109, 73, 81, 29};
ROI roiB = {45, 67, 67, 40};
ROI roiRef = {126, 136, 38, 19};
ROI g_displayBox = {0, 0, 0, 0};
bool g_showOverlay = true;
bool g_pwmOutputsReady = false;

bool g_cameraReady = false;
int g_lastCameraErr = 0;
uint32_t g_lastCameraRecoverMs = 0;
uint32_t g_lastJpgEncodeMs = 0;
uint32_t g_maxJpgEncodeMs = 0;
uint32_t g_jpgFailCount = 0;
float g_avgJpgEncodeMs = 0.0f;
uint32_t g_lastLoopMs = 0;
uint32_t g_maxLoopMs = 0;
float g_avgLoopMs = 0.0f;
float g_fps = 0.0f;

bool g_autoLearnDone = false;
bool g_autoLock = true;
uint32_t g_lastRelockMs = 0;
bool g_forceRelearnROI = false;

RunMode g_mode = MODE_MONITOR;
uint32_t g_lastFrameMs = 0;

uint32_t ticketCount = 0;
uint32_t cashCount = 0;
uint32_t totalCount = 0;
uint32_t COUNT_LIMIT = DEF_COUNT_LIMIT;
uint32_t waitStartMs = 0;
uint32_t PAIR_TIMEOUT_AB_MS = DEF_PAIR_TIMEOUT_AB_MS;
uint32_t PAIR_TIMEOUT_BA_MS = DEF_PAIR_TIMEOUT_BA_MS;
uint32_t PAIR_RETRY_LIMIT_A = DEF_PAIR_RETRY_LIMIT_A;
uint32_t PAIR_RETRY_LIMIT_B = DEF_PAIR_RETRY_LIMIT_B;
int g_pairTimeoutBlockPin = -1;
uint32_t g_pairRetryCount = 0;
int g_pairRetryErrorPin = -1;

float g_edgeA = 0.0f;
float g_edgeB = 0.0f;
float g_scoreA = 0.0f;
float g_scoreB = 0.0f;
float g_smoothA = 0.0f;
float g_smoothB = 0.0f;
float g_darkA = 0.0f;
float g_darkB = 0.0f;
float g_inkA = 0.0f;
float g_inkB = 0.0f;
float g_shapeA = 0.0f;
float g_shapeB = 0.0f;
float g_bandB = 0.0f;
float g_refGreen = 0.0f;
float g_boxGreen = 0.0f;
float g_sceneDelta = 0.0f;
float g_prevRef = -1.0f;
float g_prevMeanA = -1.0f;
float g_prevMeanB = -1.0f;
bool g_sceneValid = false;
bool g_prevSceneValid = false;
bool g_pageKnown = false;

bool g_stableA = false;
bool g_stableB = false;
int g_stableCountA = 0;
int g_stableCountB = 0;
bool g_triggerLatched = false;
DetectState g_detectState = WAIT_TICKET;
uint8_t* g_prevFrame = nullptr;
size_t g_prevFrameLen = 0;

ScreenState g_state = ST_UNKNOWN;
ScreenState g_prevState = ST_UNKNOWN;
uint32_t g_lastStateChangeMs = 0;
uint32_t g_lastSwitchMarkMs = 0;
uint32_t g_lastDecisionLatencyMs = 0;
bool g_benchPending = false;
ScreenState g_benchTargetState = ST_UNKNOWN;
uint32_t g_benchMarkMs = 0;
uint32_t g_benchTotal = 0;
uint32_t g_benchPass500 = 0;
uint32_t g_benchResolved = 0;
uint32_t g_benchTimeout = 0;
uint32_t g_benchTicketTotal = 0;
uint32_t g_benchTicketPass500 = 0;
uint32_t g_benchCashTotal = 0;
uint32_t g_benchCashPass500 = 0;
uint8_t hitA = 0;
uint8_t hitB = 0;

Preferences prefs;
WebServer server(80);

PulseJob g_pulseA = {false, PIN_OUT_A, 0};
PulseJob g_pulseB = {false, PIN_OUT_B, 0};
bool g_savePending = false;
bool g_forceSaveAll = false;
uint32_t g_lastSaveRequestMs = 0;

char g_tmplTicketA[TMPL_LEN + 1] = "000000000000000000000000"
  "000000000000010011011100"
  "110111111000010011011100"
  "000011110010010011010100"
  "100000110010010001010100"
  "000011110010010001010100"
  "010000000000010001010100"
  "010000000000010001010100"
  "000111111000010000010100"
  "000000000010010000010100"
  "010001000010010000011100"
  "010001001010111000011100";

char g_tmplCashB[TMPL_LEN + 1] = "111111110111011100000000"
  "111111110011011100000000"
  "111111000000000000000000"
  "111111110000100000000000"
  "111111110000000000000000"
  "111111110010011010000000"
  "111111110000010000000000"
  "111101010001111100000000"
  "111101010000000000000000"
  "111001011000011000000000"
  "111010001011111110000000"
  "110000000000000000000000";

bool g_hasLearnedTicketTemplate = false;
bool g_hasLearnedCashTemplate = false;
uint8_t g_pageTicketProfile[PAGE_TMPL_LEN] = {0};
uint8_t g_pageCashProfile[PAGE_TMPL_LEN] = {0};
bool g_hasLearnedTicketPageProfile = false;
bool g_hasLearnedCashPageProfile = false;
float g_pageSimTicket = 0.0f;
float g_pageSimCash = 0.0f;

bool hasSTAConfig() {
  return WiFiManagerModule::hasSTAConfig();
}

void setDefaultSTAConfig() {
  WiFiManagerModule::setDefaultSTAConfig();
}

void clampROI_Safe(ROI& r, int fw, int fh) {
  if (r.x < 0) r.x = 0;
  if (r.y < 0) r.y = 0;
  if (r.x + r.w > fw) r.x = fw - r.w;
  if (r.y + r.h > fh) r.y = fh - r.h;
}

void resetTemplatesToDefault() {
  memcpy(g_tmplTicketA, TMPL_TICKET_A_DEFAULT, TMPL_LEN + 1);
  memcpy(g_tmplCashB, TMPL_CASH_B_DEFAULT, TMPL_LEN + 1);
  g_hasLearnedTicketTemplate = false;
  g_hasLearnedCashTemplate = false;
  memset(g_pageTicketProfile, 0, PAGE_TMPL_LEN);
  memset(g_pageCashProfile, 0, PAGE_TMPL_LEN);
  g_hasLearnedTicketPageProfile = false;
  g_hasLearnedCashPageProfile = false;
  g_pageSimTicket = 0.0f;
  g_pageSimCash = 0.0f;
}

void resetDefaultsToRuntime() {
  PRESS_MS = DEF_PRESS_MS;
  LOOP_DELAY_MS = DEF_LOOP_DELAY_MS;
  HIT_NEED = DEF_HIT_NEED;
  COOLDOWN_MS = DEF_COOLDOWN_MS;
  RELAY_STRENGTH_PCT_A = DEF_RELAY_STRENGTH_PCT_A;
  RELAY_STRENGTH_PCT_B = DEF_RELAY_STRENGTH_PCT_B;
  RELAY_RISE_MS_A = DEF_RELAY_RISE_MS_A;
  RELAY_RISE_MS_B = DEF_RELAY_RISE_MS_B;
  RELAY_HOLD_MS_A = DEF_RELAY_HOLD_MS_A;
  RELAY_HOLD_MS_B = DEF_RELAY_HOLD_MS_B;
  RELAY_FALL_MS_A = DEF_RELAY_FALL_MS_A;
  RELAY_FALL_MS_B = DEF_RELAY_FALL_MS_B;
  RELAY_KICK_PCT_A = DEF_RELAY_KICK_PCT_A;
  RELAY_KICK_PCT_B = DEF_RELAY_KICK_PCT_B;
  RELAY_KICK_MS_A = DEF_RELAY_KICK_MS_A;
  RELAY_KICK_MS_B = DEF_RELAY_KICK_MS_B;

  CAM_BRIGHTNESS = DEF_BRIGHTNESS;
  CAM_CONTRAST = DEF_CONTRAST;
  CAM_SATURATION = DEF_SATURATION;
  CAM_AE_LEVEL = DEF_AE_LEVEL;
  CAM_ROTATE_MODE = DEF_ROTATE_MODE;
  CAM_RES_MODE = DEF_RES_MODE;
  FOCUS_MODE = false;
  LOCK_AE = false;
  StateMachine::resModeToFrame(CAM_RES_MODE, FRAME_SIZE, FRAME_W, FRAME_H);
  OUT_ACTIVE_LOW = false;

  roiA = {109, 73, 81, 29};
  roiB = {45, 67, 67, 40};
  roiRef = {126, 136, 38, 19};
  g_displayBox = {0, 0, 0, 0};

  g_enabled = false;
  g_lastTriggerMs = 0;
  g_state = ST_UNKNOWN;
  hitA = 0;
  hitB = 0;
  ticketCount = 0;
  cashCount = 0;
  totalCount = 0;
  COUNT_LIMIT = DEF_COUNT_LIMIT;
  waitStartMs = 0;
  PAIR_TIMEOUT_AB_MS = DEF_PAIR_TIMEOUT_AB_MS;
  PAIR_TIMEOUT_BA_MS = DEF_PAIR_TIMEOUT_BA_MS;
  PAIR_RETRY_LIMIT_A = DEF_PAIR_RETRY_LIMIT_A;
  PAIR_RETRY_LIMIT_B = DEF_PAIR_RETRY_LIMIT_B;
  g_pairTimeoutBlockPin = -1;
  g_pairRetryCount = 0;
  g_pairRetryErrorPin = -1;

  g_prevState = ST_UNKNOWN;
  g_lastStateChangeMs = 0;
  g_lastSwitchMarkMs = 0;
  g_lastDecisionLatencyMs = 0;
  g_benchPending = false;
  g_benchTargetState = ST_UNKNOWN;
  g_benchMarkMs = 0;
  g_benchTotal = 0;
  g_benchPass500 = 0;
  g_benchResolved = 0;
  g_benchTimeout = 0;
  g_benchTicketTotal = 0;
  g_benchTicketPass500 = 0;
  g_benchCashTotal = 0;
  g_benchCashPass500 = 0;

  g_fps = 0.0f;
  g_lastFrameMs = 0;
  g_mode = MODE_MONITOR;
  g_pulseA = {false, PIN_OUT_A, 0};
  g_pulseB = {false, PIN_OUT_B, 0};
  g_savePending = false;
  g_forceSaveAll = false;
  g_lastSaveRequestMs = 0;

  g_smoothA = 0.0f;
  g_smoothB = 0.0f;
  g_stableA = false;
  g_stableCountA = 0;
  g_stableB = false;
  g_stableCountB = 0;
  g_triggerLatched = false;
  g_detectState = WAIT_TICKET;

  g_forceRelearnROI = false;
  g_autoLearnDone = false;
  g_autoLock = true;
  g_lastRelockMs = 0;
  g_edgeA = 0.0f;
  g_edgeB = 0.0f;
  g_scoreA = 0.0f;
  g_scoreB = 0.0f;
  g_darkA = 0.0f;
  g_darkB = 0.0f;
  g_inkA = 0.0f;
  g_inkB = 0.0f;
  g_shapeA = 0.0f;
  g_shapeB = 0.0f;
  g_bandB = 0.0f;
  g_refGreen = 0.0f;
  g_boxGreen = 0.0f;
  g_sceneDelta = 0.0f;
  g_prevRef = -1.0f;
  g_prevMeanA = -1.0f;
  g_prevMeanB = -1.0f;
  g_sceneValid = false;
  g_prevSceneValid = false;
  g_pageKnown = false;
  g_lastJpgEncodeMs = 0;
  g_maxJpgEncodeMs = 0;
  g_jpgFailCount = 0;
  g_avgJpgEncodeMs = 0.0f;
  g_lastLoopMs = 0;
  g_maxLoopMs = 0;
  g_avgLoopMs = 0.0f;

  setDefaultSTAConfig();
  g_lastStaAttemptMs = 0;
  resetTemplatesToDefault();

  if (g_prevFrame) {
    free(g_prevFrame);
    g_prevFrame = nullptr;
    g_prevFrameLen = 0;
  }
  WebMedia::resetPreviewState();
  OutputDriver::outWrite(PIN_OUT_A, false);
  OutputDriver::outWrite(PIN_OUT_B, false);
}

namespace {

void initializeApp() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_OUT_A, OUTPUT);
  pinMode(PIN_OUT_B, OUTPUT);
  g_pwmOutputsReady = OutputDriver::initPwmOutputs();
  OutputDriver::outWrite(PIN_OUT_A, false);
  OutputDriver::outWrite(PIN_OUT_B, false);
  Serial.printf("[PWM] outputs ready=%d freq=%lu bits=%u\n",
                g_pwmOutputsReady ? 1 : 0,
                (unsigned long)RELAY_PWM_FREQ,
                (unsigned int)RELAY_PWM_BITS);

  setDefaultSTAConfig();
  StorageNVS::loadFromNVS();
  if (!CameraDriver::initCamera()) Serial.println("Camera init failed");
  else Serial.println("Camera init OK");
  StorageNVS::requestSave();

  WiFiManagerModule::startWiFi();

  WebRoutes::registerRoutes(server);

  server.begin();
  Serial.println(FW_VERSION);
}

void handlePairTimeout(uint32_t currentLoopTime) {
  if (waitStartMs == 0) return;

  if (OutputDriver::isPulseBusy(PIN_OUT_A) || OutputDriver::isPulseBusy(PIN_OUT_B)) {
    waitStartMs = currentLoopTime;
    return;
  }

  if (g_detectState == WAIT_CASH) {
    if (PAIR_TIMEOUT_AB_MS == 0) return;
    if ((uint32_t)(currentLoopTime - waitStartMs) <= PAIR_TIMEOUT_AB_MS) return;
    if (PAIR_RETRY_LIMIT_A > 0 && g_pairRetryCount >= PAIR_RETRY_LIMIT_A) {
      g_detectState = WAIT_TICKET;
      waitStartMs = 0;
      g_enabled = false;
      g_mode = MODE_MONITOR;
      g_triggerLatched = false;
      g_pairTimeoutBlockPin = -1;
      g_pairRetryErrorPin = PIN_OUT_A;
      StorageNVS::requestSave();
      Serial.println("[V30.29] Pair timeout A->B exceeded retry limit. Enter error state.");
      return;
    }
    OutputDriver::startPulseOutput(PIN_OUT_A);
    waitStartMs = currentLoopTime;
    g_lastTriggerMs = currentLoopTime;
    g_pairTimeoutBlockPin = -1;
    g_triggerLatched = true;
    g_pairRetryErrorPin = -1;
    g_pairRetryCount++;
    Serial.println("[V30.28] Pair timeout A->B. Retry A and keep WAIT_CASH.");
    return;
  }

  if (g_detectState == WAIT_A_AFTER_B) {
    if (PAIR_TIMEOUT_BA_MS == 0) return;
    if ((uint32_t)(currentLoopTime - waitStartMs) <= PAIR_TIMEOUT_BA_MS) return;
    if (PAIR_RETRY_LIMIT_B > 0 && g_pairRetryCount >= PAIR_RETRY_LIMIT_B) {
      g_detectState = WAIT_TICKET;
      waitStartMs = 0;
      g_enabled = false;
      g_mode = MODE_MONITOR;
      g_triggerLatched = false;
      g_pairTimeoutBlockPin = -1;
      g_pairRetryErrorPin = PIN_OUT_B;
      StorageNVS::requestSave();
      Serial.println("[V30.29] Pair timeout B->A exceeded retry limit. Enter error state.");
      return;
    }
    OutputDriver::startPulseOutput(PIN_OUT_B);
    waitStartMs = currentLoopTime;
    g_lastTriggerMs = currentLoopTime;
    g_pairTimeoutBlockPin = -1;
    g_triggerLatched = true;
    g_pairRetryErrorPin = -1;
    g_pairRetryCount++;
    Serial.println("[V30.28] Pair timeout B->A. Retry B and keep WAIT_A_AFTER_B.");
  }
}

void handleBenchTimeout(uint32_t currentLoopTime) {
  if (g_benchPending && g_benchMarkMs > 0 && ((uint32_t)(currentLoopTime - g_benchMarkMs) > 2500)) {
    g_benchPending = false;
    g_benchResolved++;
    g_benchTimeout++;
  }
}

bool handleLivePreviewLoop(uint32_t currentLoopTime) {
  if (!g_livePreviewMode) return false;

  g_state = ST_UNKNOWN;
  g_pageKnown = false;
  g_sceneValid = false;
  g_stableA = false;
  g_stableB = false;
  g_stableCountA = 0;
  g_stableCountB = 0;
  StorageNVS::flushSaveIfNeeded();
  server.handleClient();
  uint32_t loopSpentMs = millis() - currentLoopTime;
  g_lastLoopMs = loopSpentMs;
  if (loopSpentMs > g_maxLoopMs) g_maxLoopMs = loopSpentMs;
  if (g_avgLoopMs <= 0.0f) g_avgLoopMs = (float)loopSpentMs;
  else g_avgLoopMs = g_avgLoopMs * 0.90f + (float)loopSpentMs * 0.10f;
  delay(4);
  return true;
}

void finalizeLoop(uint32_t currentLoopTime) {
  StorageNVS::flushSaveIfNeeded();
  server.handleClient();
  uint32_t loopSpentMs = millis() - currentLoopTime;
  g_lastLoopMs = loopSpentMs;
  if (loopSpentMs > g_maxLoopMs) g_maxLoopMs = loopSpentMs;
  if (g_avgLoopMs <= 0.0f) g_avgLoopMs = (float)loopSpentMs;
  else g_avgLoopMs = g_avgLoopMs * 0.90f + (float)loopSpentMs * 0.10f;
  uint16_t loopDelayNow = LOOP_DELAY_MS;
  const bool jpgActive = WebMedia::isJpgActive();
  if (g_cameraReady && (g_sceneValid || g_enabled || g_hasLearnedTicketTemplate || g_hasLearnedCashTemplate || jpgActive)) {
    loopDelayNow = min(loopDelayNow, (uint16_t)8);
  }
  if (OutputDriver::isPulseBusy(PIN_OUT_A) || OutputDriver::isPulseBusy(PIN_OUT_B)) {
    loopDelayNow = min(loopDelayNow, (uint16_t)4);
  }
  delay(loopDelayNow);
}

}  // namespace

namespace AppController {

void setupApp() {
  initializeApp();
}

void runLoop() {
  uint32_t currentLoopTime = millis();
  OutputDriver::updatePulseOutputs();
  WiFiManagerModule::maintainWiFi();
  server.handleClient();

  handlePairTimeout(currentLoopTime);
  handleBenchTimeout(currentLoopTime);
  if (handleLivePreviewLoop(currentLoopTime)) return;

  camera_fb_t* fb = esp_camera_fb_get();
  DetectorPipeline::processCameraFrame(fb, currentLoopTime);

  finalizeLoop(currentLoopTime);
}

}  // namespace AppController
