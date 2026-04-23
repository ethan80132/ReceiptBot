#include <Arduino.h>
#include <WiFi.h>

#include "app_state.h"

namespace {

struct JpgHttpWriter {
  WiFiClient* client;
  size_t written;
};

uint32_t s_lastJpgRequestMs = 0;
uint8_t* s_previewBuf = nullptr;
size_t s_previewBufLen = 0;
bool s_previewReady = false;
uint32_t s_lastPreviewBuildMs = 0;

bool roiValidLocal(const ROI& r, int fw, int fh) {
  return (r.x >= 0 && r.y >= 0 && r.w > 4 && r.h > 4 &&
          r.x + r.w <= fw && r.y + r.h <= fh);
}

uint16_t rgb565Local(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void drawRectRGB565(camera_fb_t* fb, const ROI& r, uint16_t color, int thick = 2) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return;
  if (!roiValidLocal(r, fb->width, fb->height)) return;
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

bool ensurePreviewBuffer() {
  return s_previewBuf != nullptr && s_previewBufLen > 0;
}

bool ensurePreviewBufferSize(size_t need) {
  if (need == 0) return false;
  if (s_previewBuf && s_previewBufLen == need) return true;
  if (s_previewBuf) {
    free(s_previewBuf);
    s_previewBuf = nullptr;
    s_previewBufLen = 0;
  }
  s_previewBuf = (uint8_t*)malloc(need);
  if (!s_previewBuf) return false;
  s_previewBufLen = need;
  return true;
}

bool updatePreviewBufferInternal(camera_fb_t* fb) {
  if (!fb) return false;

  const uint8_t* srcBuf = nullptr;
  size_t srcLen = 0;
  uint8_t* encoded = nullptr;

  if (fb->format == PIXFORMAT_JPEG && fb->buf && fb->len > 0) {
    srcBuf = fb->buf;
    srcLen = fb->len;
  } else {
    if (!frame2jpg(fb, LIVE_JPG_QUALITY, &encoded, &srcLen) || !encoded || srcLen == 0) {
      if (encoded) free(encoded);
      return false;
    }
    srcBuf = encoded;
  }

  bool ok = ensurePreviewBufferSize(srcLen);
  if (ok && s_previewBuf && srcBuf) {
    memcpy(s_previewBuf, srcBuf, srcLen);
  }

  if (encoded) free(encoded);
  if (!ok) return false;

  s_previewReady = true;
  s_lastPreviewBuildMs = millis();
  return true;
}

void noteJpgTiming(uint32_t elapsedMs) {
  g_lastJpgEncodeMs = elapsedMs;
  if (elapsedMs > g_maxJpgEncodeMs) g_maxJpgEncodeMs = elapsedMs;
  if (g_avgJpgEncodeMs <= 0.0f) g_avgJpgEncodeMs = (float)elapsedMs;
  else g_avgJpgEncodeMs = g_avgJpgEncodeMs * 0.85f + (float)elapsedMs * 0.15f;
}

size_t writeJpgChunk(void* arg, size_t index, const void* data, size_t len) {
  (void)index;
  JpgHttpWriter* writer = (JpgHttpWriter*)arg;
  if (!writer || !writer->client || !writer->client->connected()) return 0;
  size_t out = writer->client->write((const uint8_t*)data, len);
  writer->written += out;
  return out;
}

bool sendJpgBuffer(WebServer& server, const uint8_t* jpgBuf, size_t jpgLen) {
  if (!jpgBuf || jpgLen == 0) return false;
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "0");
  server.setContentLength(jpgLen);
  server.send(200, "image/jpeg", "");

  WiFiClient client = server.client();
  client.setNoDelay(true);
  size_t sent = 0;
  uint8_t idleWrites = 0;
  while (sent < jpgLen && client.connected()) {
    size_t chunk = min((size_t)1024, jpgLen - sent);
    size_t out = client.write(jpgBuf + sent, chunk);
    if (out == 0) {
      if (++idleWrites > 20) break;
      delay(1);
      yield();
      continue;
    }
    idleWrites = 0;
    sent += out;
    yield();
  }
  return sent == jpgLen;
}

}  // namespace

namespace WebMedia {

bool shouldRefreshPreview() {
  return ((uint32_t)(millis() - s_lastJpgRequestMs) < JPG_ACTIVE_MS) &&
         ((uint32_t)(millis() - s_lastPreviewBuildMs) > PREVIEW_REFRESH_MS);
}

void refreshPreviewBuffer(camera_fb_t* fb) {
  updatePreviewBufferInternal(fb);
}

bool isJpgActive() {
  return ((uint32_t)(millis() - s_lastJpgRequestMs) < JPG_ACTIVE_MS);
}

void resetPreviewState() {
  s_lastJpgRequestMs = 0;
  s_previewReady = false;
  s_lastPreviewBuildMs = 0;
  if (s_previewBuf) {
    free(s_previewBuf);
    s_previewBuf = nullptr;
    s_previewBufLen = 0;
  }
}

void handleJpg(WebServer& server) {
  s_lastJpgRequestMs = millis();
  uint32_t t0 = millis();
  bool forceFresh = server.hasArg("fresh");
  if (forceFresh) {
    bool restorePreviewMode = false;
    if (!g_livePreviewMode && CameraDriver::setLivePreviewMode(true)) {
      restorePreviewMode = true;
      delay(25);
      yield();
    }
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("[CAM] fb_get failed on /jpg?live, try reinit");
      if (CameraDriver::reinitCamera()) fb = esp_camera_fb_get();
    }
    if (!fb) {
      g_cameraReady = false;
      g_jpgFailCount++;
      if (restorePreviewMode) CameraDriver::setLivePreviewMode(false);
      server.send(500, "text/plain", "camera fail");
      return;
    }
    g_cameraReady = true;
    if (g_showOverlay && fb->format == PIXFORMAT_RGB565) {
      drawRectRGB565(fb, roiA, rgb565Local(255, 0, 0), 3);
      drawRectRGB565(fb, roiB, rgb565Local(0, 168, 255), 3);
    }
    uint8_t* jpgBuf = nullptr;
    size_t jpgLen = 0;
    bool jpgOk = false;
    bool wasJpeg = (fb->format == PIXFORMAT_JPEG);
    if (wasJpeg) {
      jpgBuf = fb->buf;
      jpgLen = fb->len;
      jpgOk = jpgLen > 0;
    } else {
      jpgOk = frame2jpg(fb, g_livePreviewMode ? LIVE_JPG_QUALITY : 35, &jpgBuf, &jpgLen);
    }
    if (jpgOk && jpgBuf && jpgLen > 0) {
      jpgOk = sendJpgBuffer(server, jpgBuf, jpgLen);
    } else {
      server.send(500, "text/plain", "jpg encode fail");
    }
    esp_camera_fb_return(fb);
    if (!wasJpeg && jpgBuf) {
      free(jpgBuf);
    }
    if (restorePreviewMode) {
      CameraDriver::setLivePreviewMode(false);
    }
    uint32_t elapsedFresh = millis() - t0;
    noteJpgTiming(elapsedFresh);
    if (!jpgOk) {
      g_jpgFailCount++;
      Serial.println("[CAM] fresh jpg encode failed");
    }
    return;
  }

  bool ok = s_previewReady && ensurePreviewBuffer();
  if (!ok) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("[CAM] fb_get failed on /jpg, try reinit");
      if (CameraDriver::reinitCamera()) fb = esp_camera_fb_get();
    }
    if (!fb) {
      g_cameraReady = false;
      g_jpgFailCount++;
      server.send(500, "text/plain", "camera fail");
      return;
    }
    g_cameraReady = true;
    if (g_showOverlay && fb->format == PIXFORMAT_RGB565) {
      drawRectRGB565(fb, roiA, rgb565Local(255, 0, 0), 3);
      drawRectRGB565(fb, roiB, rgb565Local(0, 168, 255), 3);
    }
    ok = updatePreviewBufferInternal(fb);
    esp_camera_fb_return(fb);
  }
  if (ok && s_previewBuf && s_previewBufLen > 54) {
    ok = sendJpgBuffer(server, s_previewBuf, s_previewBufLen);
  }
  uint32_t elapsed = millis() - t0;
  noteJpgTiming(elapsed);
  if (!ok) {
    g_cameraReady = false;
    g_jpgFailCount++;
    Serial.println("[CAM] preview cache build failed on /jpg");
  }
}

void handleStream(WebServer& server) {
  if (!g_livePreviewMode) {
    if (!CameraDriver::setLivePreviewMode(true)) {
      server.send(500, "text/plain", "PREVIEW_FAIL");
      return;
    }
    delay(25);
    yield();
  }

  WiFiClient client = server.client();
  client.setTimeout(2);
  client.setNoDelay(true);
  client.print("HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\nCache-Control: no-cache, no-store, must-revalidate\r\nPragma: no-cache\r\nExpires: 0\r\nAccess-Control-Allow-Origin: *\r\n\r\n");
  uint32_t sessionStart = millis();
  uint32_t lastFrameSent = 0;
  while (client.connected()) {
    uint32_t now = millis();
    if ((uint32_t)(now - sessionStart) >= STREAM_SLICE_MS) break;
    if ((uint32_t)(now - lastFrameSent) < STREAM_FRAME_INTERVAL_MS) {
      delay(1);
      yield();
      continue;
    }
    uint32_t frameStartMs = millis();
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      g_jpgFailCount++;
      delay(5);
      yield();
      continue;
    }
    bool jpgOk = false;
    const uint8_t* jpgBuf = nullptr;
    size_t jpgLen = 0;
    bool freeJpgBuf = false;
    if (fb->format == PIXFORMAT_JPEG && fb->buf && fb->len > 0) {
      jpgBuf = fb->buf;
      jpgLen = fb->len;
      jpgOk = true;
    } else {
      uint8_t* encoded = nullptr;
      jpgOk = frame2jpg(fb, LIVE_JPG_QUALITY, &encoded, &jpgLen);
      jpgBuf = encoded;
      freeJpgBuf = jpgOk && encoded != nullptr;
    }
    size_t written = 0;
    if (jpgOk && jpgBuf && jpgLen > 0) {
      client.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", (unsigned int)jpgLen);
      written = client.write(jpgBuf, jpgLen);
      client.print("\r\n");
      jpgOk = (written == jpgLen);
    }
    esp_camera_fb_return(fb);
    if (freeJpgBuf && jpgBuf) {
      free((void*)jpgBuf);
    }
    if (!jpgOk || written == 0) {
      g_jpgFailCount++;
      delay(5);
      yield();
      continue;
    }
    noteJpgTiming(millis() - frameStartMs);
    lastFrameSent = now;
    if (!client.connected()) break;
    yield();
  }
}

}  // namespace WebMedia
