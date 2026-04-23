#include "app_state.h"

namespace CameraDriver {

sensor_t* getSensor() {
  return esp_camera_sensor_get();
}

void applyRotationMode() {
  sensor_t* s = getSensor();
  if (!s) return;
  switch (CAM_ROTATE_MODE) {
    case 0: s->set_vflip(s, 0); s->set_hmirror(s, 0); break;
    case 1: s->set_vflip(s, 1); s->set_hmirror(s, 0); break;
    case 2: s->set_vflip(s, 0); s->set_hmirror(s, 1); break;
    case 3: s->set_vflip(s, 1); s->set_hmirror(s, 1); break;
    default: s->set_vflip(s, 0); s->set_hmirror(s, 0); break;
  }
}

void applyCameraParams() {
  sensor_t* s = getSensor();
  if (!s) return;
  int bright = CAM_BRIGHTNESS;
  int cont = CAM_CONTRAST;
  int sat = CAM_SATURATION;
  if (FOCUS_MODE) {
    bright = 1;
    cont = 2;
    sat = -2;
  }
  s->set_brightness(s, constrain(bright, -2, 2));
  s->set_contrast(s, constrain(cont, -2, 2));
  s->set_saturation(s, constrain(sat, -2, 2));
  s->set_ae_level(s, constrain(CAM_AE_LEVEL, -2, 2));
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);
  s->set_exposure_ctrl(s, LOCK_AE ? 0 : 1);
  s->set_gain_ctrl(s, 1);
  applyRotationMode();
}

bool initCamera() {
  bool usePsram = false;
#if defined(BOARD_HAS_PSRAM)
  usePsram = psramFound();
#endif

  auto applyActualFrame = [&](framesize_t fs, int w, int h) {
    FRAME_SIZE = fs;
    FRAME_W = w;
    FRAME_H = h;
    if (!g_livePreviewMode) {
      if (w == 160 && h == 120) CAM_RES_MODE = 0;
      else if (w == 320 && h == 240) CAM_RES_MODE = 1;
      else if (w == 640 && h == 480) CAM_RES_MODE = 2;
      else if (w == 800 && h == 600) CAM_RES_MODE = 3;
    }
  };

  auto tryInit = [&](framesize_t fs, int w, int h) -> bool {
    framesize_t useFs = fs;
    int useW = w;
    int useH = h;
    if (g_livePreviewMode && (useW > PREVIEW_W || useH > PREVIEW_H)) {
      useFs = FRAMESIZE_QVGA;
      useW = PREVIEW_W;
      useH = PREVIEW_H;
    }

    camera_config_t c = {};
    c.ledc_channel = LEDC_CHANNEL_0;
    c.ledc_timer = LEDC_TIMER_0;
    c.pin_d0 = CAM_PIN_Y2; c.pin_d1 = CAM_PIN_Y3; c.pin_d2 = CAM_PIN_Y4; c.pin_d3 = CAM_PIN_Y5;
    c.pin_d4 = CAM_PIN_Y6; c.pin_d5 = CAM_PIN_Y7; c.pin_d6 = CAM_PIN_Y8; c.pin_d7 = CAM_PIN_Y9;
    c.pin_xclk = CAM_PIN_XCLK; c.pin_pclk = CAM_PIN_PCLK; c.pin_vsync = CAM_PIN_VSYNC; c.pin_href = CAM_PIN_HREF;
    c.pin_sccb_sda = CAM_PIN_SIOD; c.pin_sccb_scl = CAM_PIN_SIOC; c.pin_pwdn = CAM_PIN_PWDN; c.pin_reset = CAM_PIN_RESET;
    c.xclk_freq_hz = 20000000;
    c.pixel_format = g_livePreviewMode ? PIXFORMAT_JPEG : PIX_FORMAT;
    c.frame_size = useFs;
    c.jpeg_quality = g_livePreviewMode ? LIVE_JPG_QUALITY : 12;
    c.fb_count = g_livePreviewMode ? (usePsram ? 3 : 2) : (usePsram ? 2 : 1);
    c.fb_location = usePsram ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
    c.grab_mode = CAMERA_GRAB_LATEST;

    esp_err_t err = esp_camera_init(&c);
    g_lastCameraErr = (int)err;
    g_cameraReady = (err == ESP_OK);
    if (err != ESP_OK) {
      Serial.printf("[CAM] init failed fs=%d %dx%d psram=%d err=0x%x\n", (int)useFs, useW, useH, usePsram ? 1 : 0, (unsigned int)err);
      return false;
    }
    applyActualFrame(useFs, useW, useH);
    applyCameraParams();
    Serial.printf("[CAM] init ok fs=%d %dx%d psram=%d live=%d\n", (int)useFs, useW, useH, usePsram ? 1 : 0, g_livePreviewMode ? 1 : 0);
    return true;
  };

  framesize_t reqFs = FRAME_SIZE;
  int reqW = FRAME_W;
  int reqH = FRAME_H;
  if (tryInit(reqFs, reqW, reqH)) return true;
  if (!usePsram && PIX_FORMAT == PIXFORMAT_RGB565) {
    if ((reqW > 320 || reqH > 240) && tryInit(FRAMESIZE_QVGA, 320, 240)) return true;
    if (tryInit(FRAMESIZE_QQVGA, 160, 120)) return true;
  }
  return false;
}

bool reinitCamera() {
  esp_camera_deinit();
  delay(250);
  bool ok = initCamera();
  g_lastCameraRecoverMs = millis();
  return ok;
}

bool setLivePreviewMode(bool enable) {
  if (g_livePreviewMode == enable) return true;
  if (!enable) {
    StateMachine::resModeToFrame(CAM_RES_MODE, FRAME_SIZE, FRAME_W, FRAME_H);
  }
  g_livePreviewMode = enable;
  bool ok = reinitCamera();
  if (!ok) {
    g_livePreviewMode = !enable;
    if (!g_livePreviewMode) {
      StateMachine::resModeToFrame(CAM_RES_MODE, FRAME_SIZE, FRAME_W, FRAME_H);
    }
  }
  return ok;
}

}
