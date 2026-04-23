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

}

namespace DetectorScene {

float getMean(const camera_fb_t* fb, const ROI& roi) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 1.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  int sum = 0;
  int cnt = 0;
  const uint16_t* pix = (const uint16_t*)fb->buf;
  for (int y = r.y; y < r.y + r.h; y++) {
    for (int x = r.x; x < r.x + r.w; x++) {
      sum += rgb565_to_gray_local(pix[y * fb->width + x]);
      cnt++;
    }
  }
  return cnt > 0 ? (float)sum / cnt : 1.0f;
}

float getEdge(const camera_fb_t* fb, const ROI& roi) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 0.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  int edge = 0;
  int cnt = 0;
  float mean = getMean(fb, r);
  float th = mean * 0.05f;
  const uint16_t* pix = (const uint16_t*)fb->buf;

  for (int y = r.y; y < r.y + r.h - 1; y++) {
    for (int x = r.x; x < r.x + r.w - 1; x++) {
      int i = y * fb->width + x;
      uint8_t p = rgb565_to_gray_local(pix[i]);
      uint8_t px = rgb565_to_gray_local(pix[i + 1]);
      uint8_t py = rgb565_to_gray_local(pix[i + fb->width]);

      if (abs(p - px) > th || abs(p - py) > th) edge++;
      cnt++;
    }
  }
  return cnt > 0 ? (float)edge / cnt : 0.0f;
}

float getInkDensity(const camera_fb_t* fb, const ROI& roi, float refGray) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 0.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  const uint16_t* pix = (const uint16_t*)fb->buf;
  float darkThreshold = refGray - max(14.0f, refGray * 0.18f);
  int dark = 0;
  int total = 0;

  for (int y = r.y; y < r.y + r.h; y += 2) {
    for (int x = r.x; x < r.x + r.w; x += 2) {
      float g = (float)rgb565_to_gray_local(pix[y * fb->width + x]);
      if (g <= darkThreshold) dark++;
      total++;
    }
  }

  if (total <= 0) return 0.0f;
  return clamp01_local((float)dark / (float)total);
}

float getGreenRatio(const camera_fb_t* fb, const ROI& roi, float* outMeanGray) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 0.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  if (r.w < 8 || r.h < 8) return 0.0f;

  const uint16_t* pix = (const uint16_t*)fb->buf;
  int total = 0;
  int green = 0;
  float graySum = 0.0f;

  for (int y = r.y; y < r.y + r.h; y += 4) {
    for (int x = r.x; x < r.x + r.w; x += 4) {
      uint16_t c = pix[y * fb->width + x];
      uint8_t red = ((c >> 11) & 0x1F) << 3;
      uint8_t grn = ((c >> 5) & 0x3F) << 2;
      uint8_t blu = (c & 0x1F) << 3;
      graySum += (float)rgb565_to_gray_local(c);
      if (grn > red + 8 && grn > blu + 8) green++;
      total++;
    }
  }

  if (outMeanGray) *outMeanGray = (total > 0) ? (graySum / (float)total) : 0.0f;
  if (total <= 0) return 0.0f;
  return clamp01_local((float)green / (float)total);
}

float getTextShapeScore(const camera_fb_t* fb, const ROI& roi, float refGray) {
  if (!fb || fb->format != PIXFORMAT_RGB565) return 0.0f;
  ROI r = roi;
  clampROI_Safe(r, fb->width, fb->height);
  if (r.w < 8 || r.h < 8) return 0.0f;

  const uint16_t* pix = (const uint16_t*)fb->buf;
  const int step = 2;
  const float darkThreshold = refGray - max(18.0f, refGray * 0.18f);
  const int sampleCols = max(1, r.w / step);
  const int sampleRows = max(1, r.h / step);
  const int rowNeed = max(2, sampleCols / 10);
  const int colNeed = max(2, sampleRows / 8);
  int activeRows = 0;
  int activeCols = 0;
  int rows = 0;
  int cols = 0;

  for (int y = r.y; y < r.y + r.h; y += step) {
    int darkCount = 0;
    for (int x = r.x; x < r.x + r.w; x += step) {
      float g = (float)rgb565_to_gray_local(pix[y * fb->width + x]);
      if (g <= darkThreshold) darkCount++;
    }
    if (darkCount >= rowNeed) activeRows++;
    rows++;
  }

  for (int x = r.x; x < r.x + r.w; x += step) {
    int darkCount = 0;
    for (int y = r.y; y < r.y + r.h; y += step) {
      float g = (float)rgb565_to_gray_local(pix[y * fb->width + x]);
      if (g <= darkThreshold) darkCount++;
    }
    if (darkCount >= colNeed) activeCols++;
    cols++;
  }

  float rowRatio = (rows > 0) ? (float)activeRows / (float)rows : 0.0f;
  float colRatio = (cols > 0) ? (float)activeCols / (float)cols : 0.0f;
  return clamp01_local(rowRatio * 0.55f + colRatio * 0.45f);
}

float getTwoLineScore(const camera_fb_t* fb, const ROI& roi, float refGray) {
  ROI top = topHalfROI_local(roi);
  ROI bottom = bottomHalfROI_local(roi);
  float topShape = getTextShapeScore(fb, top, refGray);
  float bottomShape = getTextShapeScore(fb, bottom, refGray);
  float topInk = getInkDensity(fb, top, refGray);
  float bottomInk = getInkDensity(fb, bottom, refGray);
  return clamp01_local(min(topShape, bottomShape) * 0.70f + min(topInk, bottomInk) * 0.30f);
}

}
