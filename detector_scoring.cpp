#include <Arduino.h>
#include <math.h>
#include <string.h>

#include "app_state.h"

namespace ImageUtils {
bool roiValid(const ROI& r, int fw, int fh);
ROI makeSceneBoxFromROIs(const ROI& a, const ROI& b, const ROI& ref, int fw, int fh);
}

namespace {

float clamp01(float v) {
  if (v < 0.0f) return 0.0f;
  if (v > 1.0f) return 1.0f;
  return v;
}

}  // namespace

namespace DetectorScoring {

PipelineSnapshot buildSnapshot(camera_fb_t* fb, uint32_t nowMs, float ref, float meanA, float meanB) {
  PipelineSnapshot snapshot = {};

  ROI sceneBox = ImageUtils::roiValid(g_displayBox, fb->width, fb->height)
                   ? g_displayBox
                   : ImageUtils::makeSceneBoxFromROIs(roiA, roiB, roiRef, fb->width, fb->height);
  if (ImageUtils::roiValid(sceneBox, fb->width, fb->height)) clampROI_Safe(sceneBox, fb->width, fb->height);
  g_refGreen = DetectorScene::getGreenRatio(fb, roiRef);
  g_boxGreen = ImageUtils::roiValid(sceneBox, fb->width, fb->height)
                 ? DetectorScene::getGreenRatio(fb, sceneBox)
                 : g_refGreen;
  if (g_prevRef > 0.0f && g_prevMeanA > 0.0f && g_prevMeanB > 0.0f) {
    float dRef = fabsf(ref - g_prevRef) / max(18.0f, g_prevRef);
    float dA = fabsf(meanA - g_prevMeanA) / max(18.0f, g_prevMeanA);
    float dB = fabsf(meanB - g_prevMeanB) / max(18.0f, g_prevMeanB);
    g_sceneDelta = clamp01(dRef * 0.40f + dA * 0.30f + dB * 0.30f);
  } else {
    g_sceneDelta = 0.0f;
  }

  const bool hasLearnedPageProfile = g_hasLearnedTicketPageProfile || g_hasLearnedCashPageProfile;
  snapshot.hasLearnedTemplate = g_hasLearnedTicketTemplate || g_hasLearnedCashTemplate || hasLearnedPageProfile;
  const int trackRangeAx = g_hasLearnedTicketTemplate ? 0 : 10;
  const int trackRangeAy = g_hasLearnedTicketTemplate ? 0 : 8;
  const int trackRangeBx = g_hasLearnedCashTemplate ? 0 : 10;
  const int trackRangeBy = g_hasLearnedCashTemplate ? 0 : 10;

  ROI cashSceneAuxROI = DetectorROI::makeCashSceneAuxROI(fb->width, fb->height);
  ROI semanticPageROI = DetectorROI::makeSemanticPageROI(fb->width, fb->height);
  memset(snapshot.pageProfile, 0, sizeof(snapshot.pageProfile));

  if (g_boxGreen > 0.10f || snapshot.hasLearnedTemplate) {
    snapshot.preTicketAux = DetectorScene::getTextShapeScore(fb, roiA, ref);
    snapshot.preCashAux = DetectorScene::getTextShapeScore(fb, roiB, ref);
    snapshot.preCashSceneAux = DetectorScene::getTwoLineScore(fb, cashSceneAuxROI, ref);
    snapshot.preShapeA = DetectorROI::getTemplateSimilarity(fb, roiA, g_tmplTicketA, TMPL_W, TMPL_H, trackRangeAx, trackRangeAy);
    snapshot.preShapeB = DetectorROI::getTemplateSimilarity(fb, roiB, g_tmplCashB, TMPL_W, TMPL_H, trackRangeBx, trackRangeBy);
    if (DetectorROI::buildProfileFromROI(fb, semanticPageROI, snapshot.pageProfile, PAGE_TMPL_W, PAGE_TMPL_H)) {
      snapshot.hasPageSample = true;
      if (g_hasLearnedTicketPageProfile) snapshot.prePageTicket = DetectorROI::getProfileSimilarity(snapshot.pageProfile, g_pageTicketProfile, PAGE_TMPL_LEN);
      if (g_hasLearnedCashPageProfile) snapshot.prePageCash = DetectorROI::getProfileSimilarity(snapshot.pageProfile, g_pageCashProfile, PAGE_TMPL_LEN);
    }
  }

  g_pageSimTicket = snapshot.prePageTicket;
  g_pageSimCash = snapshot.prePageCash;
  bool greenSceneOk = (g_boxGreen > 0.14f) && ((g_refGreen > 0.09f) || (g_boxGreen > 0.22f));
  bool learnedSceneOk = snapshot.hasLearnedTemplate && (g_boxGreen > 0.10f) &&
                        ((g_hasLearnedTicketTemplate && snapshot.preShapeA > 0.70f) ||
                         (g_hasLearnedCashTemplate && snapshot.preShapeB > 0.70f) ||
                         (g_hasLearnedTicketPageProfile && snapshot.prePageTicket > 0.82f) ||
                         (g_hasLearnedCashPageProfile && snapshot.prePageCash > 0.82f));
  g_sceneValid = greenSceneOk || learnedSceneOk;
  snapshot.holdSemanticLock = g_autoLearnDone && (g_hasLearnedTicketTemplate || g_hasLearnedCashTemplate);

  bool semanticFlip = false;
  if (g_state == ST_TICKET) {
    semanticFlip =
      ((g_hasLearnedCashPageProfile && snapshot.prePageCash > 0.84f) &&
       (!g_hasLearnedTicketPageProfile || (snapshot.prePageCash > snapshot.prePageTicket + 0.03f))) ||
      ((g_hasLearnedCashTemplate && snapshot.preShapeB > 0.84f) &&
       (!g_hasLearnedTicketTemplate || (snapshot.preShapeB > snapshot.preShapeA + 0.05f)));
  } else if (g_state == ST_CASH) {
    semanticFlip =
      ((g_hasLearnedTicketPageProfile && snapshot.prePageTicket > 0.84f) &&
       (!g_hasLearnedCashPageProfile || (snapshot.prePageTicket > snapshot.prePageCash + 0.03f))) ||
      ((g_hasLearnedTicketTemplate && snapshot.preShapeA > 0.84f) &&
       (!g_hasLearnedCashTemplate || (snapshot.preShapeA > snapshot.preShapeB + 0.05f)));
  }

  snapshot.sceneJustChanged = (g_sceneDelta > 0.18f) || (g_sceneValid != g_prevSceneValid) || semanticFlip;
  g_prevRef = ref;
  g_prevMeanA = meanA;
  g_prevMeanB = meanB;
  g_prevSceneValid = g_sceneValid;
  if (g_autoLock && !snapshot.holdSemanticLock && snapshot.sceneJustChanged && g_sceneValid && (uint32_t)(nowMs - g_lastRelockMs) > 600) {
    g_forceRelearnROI = true;
  }

  return snapshot;
}

}  // namespace DetectorScoring
