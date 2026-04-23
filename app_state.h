#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>

#include "app_config.h"
#include "esp_camera.h"

struct ROI { int x; int y; int w; int h; };
struct PulseJob { bool active; int pin; uint32_t startedAt; };

enum DetectState { WAIT_TICKET, WAIT_CASH, WAIT_A_AFTER_B };
enum ScreenState { ST_UNKNOWN, ST_TICKET, ST_CASH };
enum RunMode { MODE_MONITOR, MODE_DETECT };

bool hasSTAConfig();
void setDefaultSTAConfig();
void clampROI_Safe(ROI& r, int fw, int fh);
void resetTemplatesToDefault();
void resetDefaultsToRuntime();

namespace AppController {
void setupApp();
void runLoop();
}

namespace WebAccess {
bool isSoftApRequest(WebServer& server);
bool rejectIfSoftApRestricted(WebServer& server);
}

namespace WiFiManagerModule {
bool hasSTAConfig();
void setDefaultSTAConfig();
void clearSTAConfig();
void startWiFi();
void maintainWiFi();
void beginWiFiScan();
String getWiFiScanJson();
bool isWiFiScanRunning();
}

namespace StorageNVS {
void requestSave(bool force = false);
void saveToNVS();
void flushSaveIfNeeded(bool force = false);
void loadFromNVS();
void resetNVS();
}

namespace StateMachine {
const char* stateName(ScreenState s);
const char* modeName(RunMode m);
const char* rotateModeName(int m);
const char* resModeName(int m);
void resModeToFrame(int mode, framesize_t& fs, int& w, int& h);
}

namespace DetectorPipeline {
void analyzeFrame(camera_fb_t* fb, uint32_t nowMs, float ref, float meanA, float meanB);
void processCameraFrame(camera_fb_t* fb, uint32_t currentLoopTime);
}

namespace CameraDriver {
sensor_t* getSensor();
void applyRotationMode();
void applyCameraParams();
bool initCamera();
bool reinitCamera();
bool setLivePreviewMode(bool enable);
}

namespace OutputDriver {
void requestSave(bool force = false);
PulseJob* pulseJobForPin(int pin);
bool isPulseBusy(int pin);
bool initPwmOutputs();
uint32_t relayRiseMsForPin(int pin);
uint32_t relayHoldMsForPin(int pin);
uint32_t relayFallMsForPin(int pin);
uint32_t effectivePressMsForPin(int pin);
uint32_t effectivePressMs();
void outWrite(int pin, bool on);
void startPulseOutput(int pin);
void updatePulseOutputs();
void pulseOutput(int pin);
}

namespace DetectorScene {
float getMean(const camera_fb_t* fb, const ROI& roi);
float getEdge(const camera_fb_t* fb, const ROI& roi);
float getInkDensity(const camera_fb_t* fb, const ROI& roi, float refGray);
float getGreenRatio(const camera_fb_t* fb, const ROI& roi, float* outMeanGray = nullptr);
float getTextShapeScore(const camera_fb_t* fb, const ROI& roi, float refGray);
float getTwoLineScore(const camera_fb_t* fb, const ROI& roi, float refGray);
}

namespace DetectorROI {
bool findDisplayBox(const camera_fb_t* fb, ROI& box);
ROI makeRelativeROI(const ROI& box, int xPct, int yPct, int wPct, int hPct);
ROI makeCashSceneAuxROI(int fw, int fh);
ROI makeSemanticPageROI(int fw, int fh);
bool buildTemplateFromROI(const camera_fb_t* fb, const ROI& roi, char* out, int tw, int th);
bool learnTemplateFromCurrentFrame(const ROI& roi, char* dest, bool& learnedFlag, const char* label);
bool buildProfileFromROI(const camera_fb_t* fb, const ROI& roi, uint8_t* out, int tw, int th);
float getProfileSimilarity(const uint8_t* current, const uint8_t* templ, int len);
void blendProfile(uint8_t* dst, const uint8_t* src, int len, int keepWeight);
float getTemplateSimilarity(const camera_fb_t* fb, const ROI& seed, const char* templ, int tw, int th, int rx, int ry);
void setROIsFromDisplayBox(const camera_fb_t* fb, const ROI& box);
void trackROIByLocalSearch(const camera_fb_t* fb, ROI& roi, bool searchBright);
void autoLearnROI(camera_fb_t* fb);
}

namespace DetectorScoring {
struct PipelineSnapshot {
  bool hasLearnedTemplate;
  bool holdSemanticLock;
  bool sceneJustChanged;
  bool hasPageSample;
  uint8_t pageProfile[PAGE_TMPL_LEN];
  float preShapeA;
  float preShapeB;
  float preTicketAux;
  float preCashAux;
  float preCashSceneAux;
  float prePageTicket;
  float prePageCash;
};

PipelineSnapshot buildSnapshot(camera_fb_t* fb, uint32_t nowMs, float ref, float meanA, float meanB);
}

namespace WebMedia {
void handleJpg(WebServer& server);
void handleStream(WebServer& server);
bool shouldRefreshPreview();
void refreshPreviewBuffer(camera_fb_t* fb);
bool isJpgActive();
void resetPreviewState();
}

namespace WebRoutes {
void registerRoutes(WebServer& server);
}

namespace WebUI {
void sendRootPage(WebServer& server);
void sendFullPage(WebServer& server);
void sendMobileHomePage(WebServer& server);
void sendMobileCountPage(WebServer& server);
void sendMobileParamsPage(WebServer& server);
void sendMobileVisionPage(WebServer& server);
}

extern bool STA_ENABLED;
extern char STA_SSID[33];
extern char STA_PASSWD[65];
extern uint32_t g_lastStaAttemptMs;

extern bool OUT_ACTIVE_LOW;

extern uint32_t PRESS_MS;
extern uint16_t LOOP_DELAY_MS;
extern uint8_t HIT_NEED;
extern uint16_t COOLDOWN_MS;
extern uint8_t RELAY_STRENGTH_PCT_A;
extern uint8_t RELAY_STRENGTH_PCT_B;
extern uint32_t RELAY_RISE_MS_A;
extern uint32_t RELAY_RISE_MS_B;
extern uint32_t RELAY_HOLD_MS_A;
extern uint32_t RELAY_HOLD_MS_B;
extern uint32_t RELAY_FALL_MS_A;
extern uint32_t RELAY_FALL_MS_B;
extern uint8_t RELAY_KICK_PCT_A;
extern uint8_t RELAY_KICK_PCT_B;
extern uint16_t RELAY_KICK_MS_A;
extern uint16_t RELAY_KICK_MS_B;
extern int CAM_BRIGHTNESS;
extern int CAM_CONTRAST;
extern int CAM_SATURATION;
extern int CAM_AE_LEVEL;
extern int CAM_ROTATE_MODE;
extern int CAM_RES_MODE;
extern bool FOCUS_MODE;
extern bool LOCK_AE;
extern bool g_enabled;
extern uint32_t g_lastTriggerMs;

extern framesize_t FRAME_SIZE;
extern int FRAME_W;
extern int FRAME_H;
extern pixformat_t PIX_FORMAT;
extern bool g_livePreviewMode;

extern ROI roiA;
extern ROI roiB;
extern ROI roiRef;
extern ROI g_displayBox;
extern bool g_showOverlay;
extern bool g_pwmOutputsReady;

extern bool g_cameraReady;
extern int g_lastCameraErr;
extern uint32_t g_lastCameraRecoverMs;
extern uint32_t g_lastJpgEncodeMs;
extern uint32_t g_maxJpgEncodeMs;
extern uint32_t g_jpgFailCount;
extern float g_avgJpgEncodeMs;
extern uint32_t g_lastLoopMs;
extern uint32_t g_maxLoopMs;
extern float g_avgLoopMs;
extern float g_fps;

extern bool g_autoLearnDone;
extern bool g_autoLock;
extern uint32_t g_lastRelockMs;
extern bool g_forceRelearnROI;

extern RunMode g_mode;
extern uint32_t g_lastFrameMs;

extern uint32_t ticketCount;
extern uint32_t cashCount;
extern uint32_t totalCount;
extern uint32_t COUNT_LIMIT;
extern uint32_t waitStartMs;
extern uint32_t PAIR_TIMEOUT_AB_MS;
extern uint32_t PAIR_TIMEOUT_BA_MS;
extern uint32_t PAIR_RETRY_LIMIT_A;
extern uint32_t PAIR_RETRY_LIMIT_B;
extern int g_pairTimeoutBlockPin;
extern uint32_t g_pairRetryCount;
extern int g_pairRetryErrorPin;

extern float g_edgeA;
extern float g_edgeB;
extern float g_scoreA;
extern float g_scoreB;
extern float g_smoothA;
extern float g_smoothB;
extern float g_darkA;
extern float g_darkB;
extern float g_inkA;
extern float g_inkB;
extern float g_shapeA;
extern float g_shapeB;
extern float g_bandB;
extern float g_refGreen;
extern float g_boxGreen;
extern float g_sceneDelta;
extern float g_prevRef;
extern float g_prevMeanA;
extern float g_prevMeanB;
extern bool g_sceneValid;
extern bool g_prevSceneValid;
extern bool g_pageKnown;

extern bool g_stableA;
extern bool g_stableB;
extern int g_stableCountA;
extern int g_stableCountB;
extern bool g_triggerLatched;
extern DetectState g_detectState;
extern uint8_t* g_prevFrame;
extern size_t g_prevFrameLen;

extern ScreenState g_state;
extern ScreenState g_prevState;
extern uint32_t g_lastStateChangeMs;
extern uint32_t g_lastSwitchMarkMs;
extern uint32_t g_lastDecisionLatencyMs;
extern bool g_benchPending;
extern ScreenState g_benchTargetState;
extern uint32_t g_benchMarkMs;
extern uint32_t g_benchTotal;
extern uint32_t g_benchPass500;
extern uint32_t g_benchResolved;
extern uint32_t g_benchTimeout;
extern uint32_t g_benchTicketTotal;
extern uint32_t g_benchTicketPass500;
extern uint32_t g_benchCashTotal;
extern uint32_t g_benchCashPass500;
extern uint8_t hitA;
extern uint8_t hitB;

extern Preferences prefs;
extern WebServer server;

extern PulseJob g_pulseA;
extern PulseJob g_pulseB;
extern bool g_savePending;
extern bool g_forceSaveAll;
extern uint32_t g_lastSaveRequestMs;

extern char g_tmplTicketA[];
extern char g_tmplCashB[];
extern bool g_hasLearnedTicketTemplate;
extern bool g_hasLearnedCashTemplate;
extern uint8_t g_pageTicketProfile[];
extern uint8_t g_pageCashProfile[];
extern bool g_hasLearnedTicketPageProfile;
extern bool g_hasLearnedCashPageProfile;
extern float g_pageSimTicket;
extern float g_pageSimCash;
