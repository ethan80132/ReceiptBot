#include <cstring>

#include "app_state.h"

namespace {

static inline uint8_t rgb565_to_gray_local(uint16_t c) {
  uint8_t r = ((c >> 11) & 0x1F) << 3;
  uint8_t g = ((c >> 5) & 0x3F) << 2;
  uint8_t b = (c & 0x1F) << 3;
  return (uint8_t)((r * 38 + g * 75 + b * 15) >> 7);
}

static inline float clamp01_local(float v) {
  if (v < 0.0f) return 0.0f;
  if (v > 1.0f) return 1.0f;
  return v;
}

static inline bool roiValidLocal(const ROI& r, int fw, int fh) {
  return (r.x >= 0 && r.y >= 0 && r.w > 4 && r.h > 4 && r.x + r.w <= fw && r.y + r.h <= fh);
}

static inline ROI topHalfROI_local(const ROI& roi) {
  ROI r = roi;
  r.h = max(6, roi.h / 2);
  return r;
}

static inline ROI bottomHalfROI_local(const ROI& roi) {
  ROI r = roi;
  int half = max(6, roi.h / 2);
  r.y = roi.y + half;
  r.h = max(6, roi.h - half);
  return r;
}

static ROI expandROI_local(const ROI& src, int left, int top, int right, int bottom, int fw, int fh) {
  ROI r = {src.x - left, src.y - top, src.w + left + right, src.h + top + bottom};
  if (r.w < 8) r.w = 8;
  if (r.h < 8) r.h = 8;
  clampROI_Safe(r, fw, fh);
  return r;
}

static ROI unionROI_local(const ROI& a, const ROI& b, int fw, int fh) {
  ROI r = {
    min(a.x, b.x),
    min(a.y, b.y),
    max(a.x + a.w, b.x + b.w) - min(a.x, b.x),
    max(a.y + a.h, b.y + b.h) - min(a.y, b.y)
  };
  clampROI_Safe(r, fw, fh);
  return r;
}

static float getTemplateSimilarityAt_local(const camera_fb_t* fb, const ROI& roi, const char* templ, int tw, int th) {
  if (!fb || fb->format != PIXFORMAT_RGB565 || !templ) return 0.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  if (r.w < tw || r.h < th) return 0.0f;

  const uint16_t* pix = (const uint16_t*)fb->buf;
  float mean = DetectorScene::getMean(fb, r);
  float thresh = mean - 8.0f;
  int same = 0;
  int total = 0;

  for (int ty = 0; ty < th; ++ty) {
    int y0 = r.y + (r.h * ty) / th;
    int y1 = r.y + (r.h * (ty + 1)) / th - 1;
    if (y1 < y0) y1 = y0;
    for (int tx = 0; tx < tw; ++tx) {
      int x0 = r.x + (r.w * tx) / tw;
      int x1 = r.x + (r.w * (tx + 1)) / tw - 1;
      if (x1 < x0) x1 = x0;
      float cell = 0.0f;
      int cnt = 0;
      for (int y = y0; y <= y1; y += 2) {
        for (int x = x0; x <= x1; x += 2) {
          cell += (float)rgb565_to_gray_local(pix[y * fb->width + x]);
          cnt++;
        }
      }
      float avg = (cnt > 0) ? (cell / (float)cnt) : 255.0f;
      char bit = (avg < thresh) ? '1' : '0';
      if (templ[total] == bit) same++;
      total++;
    }
  }

  if (total <= 0) return 0.0f;
  return (float)same / (float)total;
}

static ROI refineAnchoredROI_local(const camera_fb_t* fb, const ROI& seed, float refGray, bool preferTwoLine) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return seed;
  ROI base = seed;
  clampROI_Safe(base, fb->width, fb->height);
  ROI best = base;
  const int rangeX = max(8, base.w / 8);
  const int rangeY = max(6, base.h / 6);
  float bestScore = -999.0f;

  for (int dy = -rangeY; dy <= rangeY; dy += 4) {
    for (int dx = -rangeX; dx <= rangeX; dx += 4) {
      ROI test = {base.x + dx, base.y + dy, base.w, base.h};
      clampROI_Safe(test, fb->width, fb->height);

      float mean = DetectorScene::getMean(fb, test);
      float dark = clamp01_local((refGray - mean) / max(18.0f, refGray));
      float ink = DetectorScene::getInkDensity(fb, test, refGray);
      float shape = DetectorScene::getTextShapeScore(fb, test, refGray);
      float score = shape * 0.65f + ink * 0.20f + dark * 0.10f + DetectorScene::getEdge(fb, test) * 0.05f;

      if (preferTwoLine) {
        float twoLine = DetectorScene::getTwoLineScore(fb, test, refGray);
        score = twoLine * 0.55f + shape * 0.30f + ink * 0.10f + dark * 0.05f;
      }

      score -= (float)(abs(dx) + abs(dy)) * 0.004f;
      if (score > bestScore) {
        bestScore = score;
        best = test;
      }
    }
  }

  return best;
}

}

namespace DetectorROI {

bool learnTemplateFromCurrentFrame(const ROI& roi, char* dest, bool& learnedFlag, const char* label) {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;

  bool ok = buildTemplateFromROI(fb, roi, dest, TMPL_W, TMPL_H);
  esp_camera_fb_return(fb);
  if (!ok) return false;

  learnedFlag = true;
  StorageNVS::requestSave(true);
  Serial.println(String("[V29.19] Learned template: ") + label);
  return true;
}

bool findDisplayBox(const camera_fb_t* fb, ROI& box) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return false;
  const uint16_t* pix = (const uint16_t*)fb->buf;
  int minX = fb->width;
  int minY = fb->height;
  int maxX = -1;
  int maxY = -1;

  for (int y = fb->height / 6; y < (fb->height * 5) / 6; y += 2) {
    for (int x = fb->width / 8; x < (fb->width * 7) / 8; x += 2) {
      uint16_t c = pix[y * fb->width + x];
      uint8_t r = ((c >> 11) & 0x1F) << 3;
      uint8_t g = ((c >> 5) & 0x3F) << 2;
      uint8_t b = (c & 0x1F) << 3;
      if (g > 55 && g > r + 12 && g > b + 12) {
        if (x < minX) minX = x;
        if (y < minY) minY = y;
        if (x > maxX) maxX = x;
        if (y > maxY) maxY = y;
      }
    }
  }

  if (maxX <= minX || maxY <= minY) return false;

  ROI found = {minX, minY, maxX - minX + 1, maxY - minY + 1};
  if (found.w < fb->width / 3 || found.h < fb->height / 4) return false;
  box = found;
  clampROI_Safe(box, fb->width, fb->height);
  return true;
}

ROI makeRelativeROI(const ROI& box, int xPct, int yPct, int wPct, int hPct) {
  ROI r = {
    box.x + (box.w * xPct) / 100,
    box.y + (box.h * yPct) / 100,
    max(40, (box.w * wPct) / 100),
    max(28, (box.h * hPct) / 100)
  };
  return r;
}

ROI makeCashSceneAuxROI(int fw, int fh) {
  ROI r = {
    (fw * 61) / 100,
    (fh * 54) / 100,
    max(56, (fw * 28) / 100),
    max(34, (fh * 23) / 100)
  };
  clampROI_Safe(r, fw, fh);
  return r;
}

ROI makeSemanticPageROI(int fw, int fh) {
  ROI cashAux = makeCashSceneAuxROI(fw, fh);
  ROI base = unionROI_local(roiA, roiB, fw, fh);
  base = unionROI_local(base, roiRef, fw, fh);
  base = unionROI_local(base, cashAux, fw, fh);
  return expandROI_local(base, 10, 10, 10, 10, fw, fh);
}

bool buildProfileFromROI(const camera_fb_t* fb, const ROI& roi, uint8_t* out, int tw, int th) {
  if (!fb || fb->format != PIXFORMAT_RGB565 || !out) return false;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  if (r.w < tw || r.h < th) return false;

  const uint16_t* pix = (const uint16_t*)fb->buf;
  float mean = DetectorScene::getMean(fb, r);
  int total = 0;

  for (int ty = 0; ty < th; ++ty) {
    int y0 = r.y + (r.h * ty) / th;
    int y1 = r.y + (r.h * (ty + 1)) / th - 1;
    if (y1 < y0) y1 = y0;
    for (int tx = 0; tx < tw; ++tx) {
      int x0 = r.x + (r.w * tx) / tw;
      int x1 = r.x + (r.w * (tx + 1)) / tw - 1;
      if (x1 < x0) x1 = x0;
      float cell = 0.0f;
      int cnt = 0;
      for (int y = y0; y <= y1; y += 2) {
        for (int x = x0; x <= x1; x += 2) {
          cell += (float)rgb565_to_gray_local(pix[y * fb->width + x]);
          cnt++;
        }
      }
      float avg = (cnt > 0) ? (cell / (float)cnt) : mean;
      float norm = 128.0f + (mean - avg) * 4.2f;
      if (norm < 0.0f) norm = 0.0f;
      if (norm > 255.0f) norm = 255.0f;
      out[total++] = (uint8_t)(norm + 0.5f);
    }
  }

  return total == (tw * th);
}

bool buildTemplateFromROI(const camera_fb_t* fb, const ROI& roi, char* out, int tw, int th) {
  if (!fb || fb->format != PIXFORMAT_RGB565 || !out) return false;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  if (r.w < tw || r.h < th) return false;

  const uint16_t* pix = (const uint16_t*)fb->buf;
  float mean = DetectorScene::getMean(fb, r);
  float thresh = mean - 8.0f;
  int total = 0;

  for (int ty = 0; ty < th; ++ty) {
    int y0 = r.y + (r.h * ty) / th;
    int y1 = r.y + (r.h * (ty + 1)) / th - 1;
    if (y1 < y0) y1 = y0;
    for (int tx = 0; tx < tw; ++tx) {
      int x0 = r.x + (r.w * tx) / tw;
      int x1 = r.x + (r.w * (tx + 1)) / tw - 1;
      if (x1 < x0) x1 = x0;
      float cell = 0.0f;
      int cnt = 0;
      for (int y = y0; y <= y1; y += 2) {
        for (int x = x0; x <= x1; x += 2) {
          cell += (float)rgb565_to_gray_local(pix[y * fb->width + x]);
          cnt++;
        }
      }
      float avg = (cnt > 0) ? (cell / (float)cnt) : 255.0f;
      out[total++] = (avg < thresh) ? '1' : '0';
    }
  }

  out[total] = '\0';
  return total == (tw * th);
}

float getProfileSimilarity(const uint8_t* current, const uint8_t* templ, int len) {
  if (!current || !templ || len <= 0) return 0.0f;
  uint32_t diff = 0;
  for (int i = 0; i < len; ++i) diff += abs((int)current[i] - (int)templ[i]);
  float sim = 1.0f - ((float)diff / (255.0f * (float)len));
  return clamp01_local(sim);
}

void blendProfile(uint8_t* dst, const uint8_t* src, int len, int keepWeight) {
  if (!dst || !src || len <= 0) return;
  if (keepWeight < 1) keepWeight = 1;
  for (int i = 0; i < len; ++i) {
    dst[i] = (uint8_t)((dst[i] * keepWeight + src[i] + (keepWeight / 2)) / (keepWeight + 1));
  }
}

float getTemplateSimilarity(const camera_fb_t* fb, const ROI& seed, const char* templ, int tw, int th, int rx, int ry) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 0.0f;
  ROI base = seed;
  clampROI_Safe(base, fb->width, fb->height);
  ROI best = base;
  float bestScore = -1.0f;

  for (int dy = -ry; dy <= ry; dy += 2) {
    for (int dx = -rx; dx <= rx; dx += 2) {
      ROI test = {base.x + dx, base.y + dy, base.w, base.h};
      clampROI_Safe(test, fb->width, fb->height);
      float score = getTemplateSimilarityAt_local(fb, test, templ, tw, th);
      score -= (float)(abs(dx) + abs(dy)) * 0.0025f;
      if (score > bestScore) {
        bestScore = score;
        best = test;
      }
    }
  }

  (void)best;
  return clamp01_local(bestScore);
}

void setROIsFromDisplayBox(const camera_fb_t* fb, const ROI& box) {
  ROI ref = makeRelativeROI(box, 36, 60, 16, 12);
  clampROI_Safe(ref, fb->width, fb->height);

  ROI ticketSeed = makeRelativeROI(box, 29, 21, 34, 18);
  ROI cashSeed = makeRelativeROI(box, 2, 17, 28, 25);
  clampROI_Safe(ticketSeed, fb->width, fb->height);
  clampROI_Safe(cashSeed, fb->width, fb->height);

  roiA = ticketSeed;
  roiB = cashSeed;
  roiRef = ref;
}

void trackROIByLocalSearch(const camera_fb_t* fb, ROI& roi, bool searchBright) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return;
  if (!roiValidLocal(roi, fb->width, fb->height)) return;
  const int searchStep = 4;
  const int range = 12;
  ROI best = roi;
  int bestScore = searchBright ? -999999 : 999999;
  for (int dy = -range; dy <= range; dy += searchStep) {
    for (int dx = -range; dx <= range; dx += searchStep) {
      ROI test = {roi.x + dx, roi.y + dy, roi.w, roi.h};
      if (!roiValidLocal(test, fb->width, fb->height)) continue;
      int v = DetectorScene::getMean(fb, test);
      if (searchBright) {
        if (v > bestScore) {
          bestScore = v;
          best = test;
        }
      } else {
        if (v < bestScore) {
          bestScore = v;
          best = test;
        }
      }
    }
  }
  roi = best;
  clampROI_Safe(roi, fb->width, fb->height);
}

void autoLearnROI(camera_fb_t* fb) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return;

  ROI displayBox = {0, 0, 0, 0};
  if (!findDisplayBox(fb, displayBox)) {
    g_autoLearnDone = false;
    return;
  }

  setROIsFromDisplayBox(fb, displayBox);
  g_displayBox = displayBox;
  g_autoLearnDone = true;
  g_lastRelockMs = millis();
  Serial.println("[V29.9] DISPLAY LOCKED @ (" + String(displayBox.x) + "," + String(displayBox.y) + ") " + String(displayBox.w) + "x" + String(displayBox.h) +
                 " A=(" + String(roiA.x) + "," + String(roiA.y) + "," + String(roiA.w) + "," + String(roiA.h) + ")" +
                 " B=(" + String(roiB.x) + "," + String(roiB.y) + "," + String(roiB.w) + "," + String(roiB.h) + ")");
}

}
