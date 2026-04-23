#include <Arduino.h>

#include "app_state.h"

namespace DetectorTransition {
void applySnapshot(camera_fb_t* fb, const DetectorScoring::PipelineSnapshot& snapshot);
}

namespace ImageUtils {

bool roiValid(const ROI& r, int fw, int fh) {
  return (r.x >= 0 && r.y >= 0 && r.w > 4 && r.h > 4 && r.x + r.w <= fw && r.y + r.h <= fh);
}

ROI makeSceneBoxFromROIs(const ROI& a, const ROI& b, const ROI& ref, int fw, int fh) {
  ROI box = {0, 0, 0, 0};
  if (!roiValid(a, fw, fh) || !roiValid(b, fw, fh) || !roiValid(ref, fw, fh)) return box;
  int minX = min(a.x, min(b.x, ref.x));
  int minY = min(a.y, min(b.y, ref.y));
  int maxX = max(a.x + a.w, max(b.x + b.w, ref.x + ref.w));
  int maxY = max(a.y + a.h, max(b.y + b.h, ref.y + ref.h));
  box.x = max(0, minX - 18);
  box.y = max(0, minY - 18);
  box.w = min(fw - box.x, (maxX - minX) + 36);
  box.h = min(fh - box.y, (maxY - minY) + 36);
  clampROI_Safe(box, fw, fh);
  return box;
}

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint8_t rgb565_to_gray(uint16_t c) {
  uint8_t r = ((c >> 11) & 0x1F) << 3;
  uint8_t g = ((c >> 5) & 0x3F) << 2;
  uint8_t b = (c & 0x1F) << 3;
  return (uint8_t)((r * 38 + g * 75 + b * 15) >> 7);
}

void drawRectRGB565(camera_fb_t* fb, const ROI& r, uint16_t color, int thick) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return;
  if (!roiValid(r, fb->width, fb->height)) return;
  uint16_t* pix = (uint16_t*)fb->buf;
  int x0 = r.x;
  int y0 = r.y;
  int x1 = r.x + r.w - 1;
  int y1 = r.y + r.h - 1;
  for (int t = 0; t < thick; t++) {
    int xx0 = constrain(x0 + t, 0, fb->width - 1);
    int yy0 = constrain(y0 + t, 0, fb->height - 1);
    int xx1 = constrain(x1 - t, 0, fb->width - 1);
    int yy1 = constrain(y1 - t, 0, fb->height - 1);
    for (int x = xx0; x <= xx1; x++) {
      pix[yy0 * fb->width + x] = color;
      pix[yy1 * fb->width + x] = color;
    }
    for (int y = yy0; y <= yy1; y++) {
      pix[y * fb->width + xx0] = color;
      pix[y * fb->width + xx1] = color;
    }
  }
}

}  // namespace ImageUtils

namespace {

uint32_t g_lastTrackMs = 0;

void checkLimitAndStopIfNeeded() {
  if (COUNT_LIMIT > 0 && totalCount >= COUNT_LIMIT) {
    g_enabled = false;
    g_mode = MODE_MONITOR;
    g_triggerLatched = false;
    StorageNVS::requestSave();
  }
}

void processAutoTrigger(uint32_t nowMs) {
  bool pulseBusy = OutputDriver::isPulseBusy(PIN_OUT_A) || OutputDriver::isPulseBusy(PIN_OUT_B);
  bool closingAB = (g_detectState == WAIT_CASH && g_stableB && !g_stableA);
  bool closingBA = (g_detectState == WAIT_A_AFTER_B && g_stableA && !g_stableB);
  bool zeroPairCounts = (ticketCount == 0 && cashCount == 0);
  bool cooldownReady = ((uint32_t)(nowMs - g_lastTriggerMs) > COOLDOWN_MS);
  bool canTrigger = !pulseBusy && (cooldownReady || closingAB || closingBA);

  if (g_pairTimeoutBlockPin == PIN_OUT_A && !g_stableA) g_pairTimeoutBlockPin = -1;
  if (g_pairTimeoutBlockPin == PIN_OUT_B && !g_stableB) g_pairTimeoutBlockPin = -1;

  static int triggerGuard = 0;
  if (triggerGuard > 0) {
    triggerGuard--;
    return;
  }

  if (!(g_enabled && g_mode == MODE_DETECT && canTrigger)) return;

  if ((!g_stableA && !g_stableB) ||
      (g_detectState == WAIT_CASH && g_stableB && !g_stableA) ||
      ((g_detectState == WAIT_TICKET || g_detectState == WAIT_A_AFTER_B) && g_stableA && !g_stableB) ||
      (g_detectState == WAIT_TICKET && g_stableB && !g_stableA && !zeroPairCounts)) {
    g_triggerLatched = false;
  }

  if (g_triggerLatched) return;

  bool didTrigger = false;
  if (g_detectState == WAIT_TICKET && g_stableA && !g_stableB && g_pairTimeoutBlockPin != PIN_OUT_A) {
    OutputDriver::startPulseOutput(PIN_OUT_A);
    g_detectState = WAIT_CASH;
    waitStartMs = nowMs;
    g_lastTriggerMs = nowMs;
    g_pairRetryCount = 0;
    g_pairRetryErrorPin = -1;
    ticketCount++;
    g_triggerLatched = true;
    Serial.println(">>> V29.2 TRIGGER A (TICKET)");
    didTrigger = true;
  } else if (g_detectState == WAIT_TICKET && g_stableB && !g_stableA &&
             g_pairTimeoutBlockPin != PIN_OUT_B && !zeroPairCounts) {
    OutputDriver::startPulseOutput(PIN_OUT_B);
    g_detectState = WAIT_A_AFTER_B;
    waitStartMs = nowMs;
    g_lastTriggerMs = nowMs;
    g_pairRetryCount = 0;
    g_pairRetryErrorPin = -1;
    cashCount++;
    g_triggerLatched = true;
    Serial.println(">>> V30.23 TRIGGER B (CASH-FIRST)");
    didTrigger = true;
  } else if (g_detectState == WAIT_CASH && g_stableB && !g_stableA) {
    OutputDriver::startPulseOutput(PIN_OUT_B);
    g_detectState = WAIT_TICKET;
    waitStartMs = 0;
    g_lastTriggerMs = nowMs;
    g_pairRetryCount = 0;
    g_pairRetryErrorPin = -1;
    cashCount++;
    totalCount++;
    g_triggerLatched = true;
    Serial.println(">>> V29.2 TRIGGER B (CASH)");
    didTrigger = true;
  } else if (g_detectState == WAIT_A_AFTER_B && g_stableA && !g_stableB && g_pairTimeoutBlockPin != PIN_OUT_A) {
    OutputDriver::startPulseOutput(PIN_OUT_A);
    g_detectState = WAIT_TICKET;
    waitStartMs = 0;
    g_lastTriggerMs = nowMs;
    g_pairRetryCount = 0;
    g_pairRetryErrorPin = -1;
    ticketCount++;
    totalCount++;
    g_triggerLatched = true;
    Serial.println(">>> V30.23 TRIGGER A (TICKET-AFTER-B)");
    didTrigger = true;
  }

  if (didTrigger) {
    triggerGuard = 5;
    checkLimitAndStopIfNeeded();
  }
}

}  // namespace

namespace DetectorPipeline {

void analyzeFrame(camera_fb_t* fb, uint32_t nowMs, float ref, float meanA, float meanB) {
  DetectorScoring::PipelineSnapshot snapshot = DetectorScoring::buildSnapshot(fb, nowMs, ref, meanA, meanB);
  DetectorTransition::applySnapshot(fb, snapshot);
}

void processCameraFrame(camera_fb_t* fb, uint32_t currentLoopTime) {
  if (fb) {
    g_cameraReady = true;
    uint32_t nowMs = millis();
    if (g_lastFrameMs > 0) {
      uint32_t dt = nowMs - g_lastFrameMs;
      if (dt > 0) g_fps = (g_fps <= 0.1f) ? (1000.0f / dt) : (g_fps * 0.8f + (1000.0f / dt) * 0.2f);
    }
    g_lastFrameMs = nowMs;

    clampROI_Safe(roiRef, fb->width, fb->height);

    bool needFreshLock = !g_autoLearnDone || g_forceRelearnROI;
    bool holdSemanticLock = g_autoLearnDone && (g_hasLearnedTicketTemplate || g_hasLearnedCashTemplate);
    if (g_autoLock && (needFreshLock || (!holdSemanticLock && (uint32_t)(nowMs - g_lastRelockMs) > 4000))) {
      DetectorROI::autoLearnROI(fb);
      if (g_autoLearnDone) {
        g_forceRelearnROI = false;
        if (needFreshLock) StorageNVS::requestSave(true);
      }
    }

    if (false && g_autoLock && g_autoLearnDone && (nowMs - g_lastTrackMs > 300)) {
      DetectorROI::trackROIByLocalSearch(fb, roiA, false);
      DetectorROI::trackROIByLocalSearch(fb, roiB, false);
      g_lastTrackMs = nowMs;
    }

    float ref = DetectorScene::getMean(fb, roiRef);
    if (ref < 1.0f) ref = 1.0f;

    float meanA = DetectorScene::getMean(fb, roiA);
    float meanB = DetectorScene::getMean(fb, roiB);

    analyzeFrame(fb, nowMs, ref, meanA, meanB);

    if (g_showOverlay && fb->format == PIXFORMAT_RGB565) {
      ImageUtils::drawRectRGB565(fb, roiA, ImageUtils::rgb565(255, 0, 0), 3);
      ImageUtils::drawRectRGB565(fb, roiB, ImageUtils::rgb565(0, 168, 255), 3);
    }
    if (WebMedia::shouldRefreshPreview()) {
      WebMedia::refreshPreviewBuffer(fb);
    }
    esp_camera_fb_return(fb);

    processAutoTrigger(nowMs);
  } else {
    g_cameraReady = false;
    if ((uint32_t)(currentLoopTime - g_lastCameraRecoverMs) > 1500) {
      Serial.println("[CAM] fb_get failed in loop, try reinit");
      CameraDriver::reinitCamera();
    }
  }
}

}  // namespace DetectorPipeline
