#include <Arduino.h>

#include "app_state.h"

namespace DetectorTransition {

void applySnapshot(camera_fb_t* fb, const DetectorScoring::PipelineSnapshot& snapshot) {
  if (!g_sceneValid) {
    g_pageKnown = false;
    g_darkA = 0.0f;
    g_darkB = 0.0f;
    g_inkA = 0.0f;
    g_inkB = 0.0f;
    g_edgeA = 0.0f;
    g_edgeB = 0.0f;
    g_shapeA = 0.0f;
    g_shapeB = 0.0f;
    g_bandB = 0.0f;
    g_scoreA = 0.0f;
    g_scoreB = 0.0f;
    g_smoothA *= 0.45f;
    g_smoothB *= 0.45f;
    g_stableCountA = max(g_stableCountA - 4, 0);
    g_stableCountB = max(g_stableCountB - 4, 0);
    g_stableA = false;
    g_stableB = false;
    g_state = ST_UNKNOWN;
  } else {
    float ref = max(1.0f, DetectorScene::getMean(fb, roiRef));
    float meanA = DetectorScene::getMean(fb, roiA);
    float meanB = DetectorScene::getMean(fb, roiB);
    g_darkA = constrain((ref - meanA) / max(18.0f, ref), 0.0f, 1.0f);
    g_darkB = constrain((ref - meanB) / max(18.0f, ref), 0.0f, 1.0f);
    g_inkA = DetectorScene::getInkDensity(fb, roiA, ref);
    g_inkB = DetectorScene::getInkDensity(fb, roiB, ref);
    g_edgeA = DetectorScene::getEdge(fb, roiA);
    g_edgeB = DetectorScene::getEdge(fb, roiB);

    float ticketShapeAux = snapshot.preTicketAux;
    float cashShapeAux = snapshot.preCashAux;
    g_shapeA = snapshot.preShapeA;
    g_shapeB = snapshot.preShapeB;
    g_bandB = max(cashShapeAux, snapshot.preCashSceneAux);

    const bool expectTicketNow = (g_detectState == WAIT_TICKET) || (g_detectState == WAIT_A_AFTER_B);
    const bool expectCashNow = (g_detectState == WAIT_CASH);
    const bool learnedModeA = g_hasLearnedTicketTemplate || g_hasLearnedTicketPageProfile;
    const bool learnedModeB = g_hasLearnedCashTemplate || g_hasLearnedCashPageProfile;
    const bool haveTicketPage = g_hasLearnedTicketPageProfile;
    const bool haveCashPage = g_hasLearnedCashPageProfile;
    const bool haveBothPages = haveTicketPage && haveCashPage;
    const float ticketPageNeed = expectTicketNow ? 0.83f : 0.85f;
    const float cashPageNeed = expectCashNow ? 0.83f : 0.85f;
    const float ticketPageMargin = expectTicketNow ? 0.012f : 0.020f;
    const float cashPageMargin = expectCashNow ? 0.012f : 0.020f;
    const float pageShapeNeedA = learnedModeA ? 0.58f : 0.76f;
    const float pageShapeNeedB = learnedModeB ? 0.60f : 0.76f;
    const float newShapeNeedA = g_hasLearnedTicketTemplate ? 0.62f : 0.78f;
    const float newShapeNeedB = g_hasLearnedCashTemplate ? 0.62f : 0.78f;
    const float newScoreNeedA = learnedModeA ? 0.70f : 0.80f;
    const float newScoreNeedB = learnedModeB ? 0.70f : 0.80f;
    const float strongShapeNeedA = g_hasLearnedTicketTemplate ? 0.80f : 0.90f;
    const float strongShapeNeedB = g_hasLearnedCashTemplate ? 0.80f : 0.90f;
    const float strongScoreNeedA = learnedModeA ? 0.80f : 0.90f;
    const float strongScoreNeedB = learnedModeB ? 0.80f : 0.90f;
    bool templateTicketState = g_hasLearnedTicketTemplate &&
                               (g_shapeA > pageShapeNeedA) &&
                               (g_shapeA > g_shapeB + 0.04f);
    bool templateCashState = g_hasLearnedCashTemplate &&
                             (g_shapeB > pageShapeNeedB) &&
                             (g_shapeB > g_shapeA + 0.04f);
    bool pageTicketState = haveTicketPage &&
                           (snapshot.prePageTicket > ticketPageNeed) &&
                           (!haveBothPages || (snapshot.prePageTicket > snapshot.prePageCash + ticketPageMargin));
    bool pageCashState = haveCashPage &&
                         (snapshot.prePageCash > cashPageNeed) &&
                         (!haveBothPages || (snapshot.prePageCash > snapshot.prePageTicket + cashPageMargin));
    bool directTicketState = pageTicketState || (templateTicketState && (!haveCashPage || !pageCashState));
    bool directCashState = pageCashState || (templateCashState && (!haveTicketPage || !pageTicketState));
    g_scoreA = g_shapeA * 0.48f + ticketShapeAux * 0.20f + g_inkA * 0.10f + g_edgeA * 0.10f + (pageTicketState ? 0.20f : 0.0f);
    g_scoreB = g_shapeB * 0.46f + g_bandB * 0.24f + g_inkB * 0.08f + g_edgeB * 0.10f + (pageCashState ? 0.18f : 0.0f);
    g_scoreA = constrain(g_scoreA, 0.0f, 1.0f);
    g_scoreB = constrain(g_scoreB, 0.0f, 1.0f);
    const float scoreGap = fabsf(g_scoreA - g_scoreB);
    const float shapeGap = fabsf(g_shapeA - g_shapeB);
    const float bestPageSim = max(snapshot.prePageTicket, snapshot.prePageCash);
    const float bestShape = max(g_shapeA, g_shapeB);
    bool ambiguousSemanticScene = snapshot.hasLearnedTemplate &&
                                  !pageTicketState &&
                                  !pageCashState &&
                                  scoreGap < 0.035f &&
                                  shapeGap < 0.045f &&
                                  bestPageSim < 0.78f &&
                                  bestShape < 0.70f;
    if (ambiguousSemanticScene) {
      directTicketState = false;
      directCashState = false;
    }
    bool learnedTicketHit = learnedModeA &&
                            directTicketState &&
                            (g_shapeA > newShapeNeedA) &&
                            (g_scoreA > newScoreNeedA) &&
                            (!directCashState || (g_scoreA > g_scoreB + 0.02f));
    bool learnedCashHit = learnedModeB &&
                          directCashState &&
                          (g_shapeB > newShapeNeedB) &&
                          (g_scoreB > newScoreNeedB) &&
                          (!directTicketState || (g_scoreB > g_scoreA + 0.02f));
    bool instantTicketHit = expectTicketNow && learnedTicketHit &&
                            (g_shapeA > 0.90f) &&
                            (pageTicketState || (g_scoreA > 0.90f)) &&
                            (!directCashState || (g_scoreA > g_scoreB + 0.04f));
    bool instantCashHit = expectCashNow && learnedCashHit &&
                          (g_shapeB > 0.90f) &&
                          (pageCashState || (g_scoreB > 0.90f)) &&
                          (!directTicketState || (g_scoreB > g_scoreA + 0.04f));
    bool pageKnownTicket = haveTicketPage && (snapshot.prePageTicket > 0.78f) &&
                           (!haveCashPage || (snapshot.prePageTicket > snapshot.prePageCash + 0.02f));
    bool pageKnownCash = haveCashPage && (snapshot.prePageCash > 0.78f) &&
                         (!haveTicketPage || (snapshot.prePageCash > snapshot.prePageTicket + 0.02f));
    bool fallbackPageKnown =
      ((g_shapeA > 0.62f) && (g_shapeA > g_shapeB + 0.03f)) ||
      ((g_shapeB > 0.64f) && (g_shapeB > g_shapeA + 0.03f));
    g_pageKnown = !ambiguousSemanticScene &&
                  (pageKnownTicket || pageKnownCash || directTicketState || directCashState || fallbackPageKnown);
    bool expectedTicketFastPath = expectTicketNow &&
                                  (directTicketState || instantTicketHit ||
                                   (pageKnownTicket && g_scoreA > 0.72f));
    bool expectedCashFastPath = expectCashNow &&
                                (directCashState || instantCashHit ||
                                 (pageKnownCash && g_scoreB > 0.76f));
    bool newA = learnedTicketHit || directTicketState ||
                (pageKnownTicket && (g_shapeA > 0.56f) && (g_scoreA > 0.68f));
    bool newB = learnedCashHit || directCashState ||
                (pageKnownCash && (g_shapeB > 0.58f) && (g_scoreB > 0.72f));
    bool strongTicket = false;
    if (haveTicketPage) {
      strongTicket = (g_scoreA > strongScoreNeedA) &&
                     (!haveCashPage || (g_scoreA > g_scoreB + 0.03f));
    } else {
      strongTicket = (g_shapeA > strongShapeNeedA) &&
                     (g_scoreA > strongScoreNeedA) &&
                     (g_shapeA > g_shapeB + (g_hasLearnedTicketTemplate ? 0.05f : 0.08f));
    }
    bool strongCash = false;
    if (haveCashPage) {
      strongCash = (g_scoreB > strongScoreNeedB) &&
                   (!haveTicketPage || (g_scoreB > g_scoreA + 0.03f));
    } else {
      strongCash = (g_shapeB > strongShapeNeedB) &&
                   (g_scoreB > strongScoreNeedB) &&
                   (g_shapeB > g_shapeA + (g_hasLearnedCashTemplate ? 0.05f : 0.08f));
    }
    if (instantTicketHit) strongTicket = true;
    if (instantCashHit) strongCash = true;
    if (learnedTicketHit && g_scoreA > 0.74f) strongTicket = true;
    if (learnedCashHit && g_scoreB > 0.79f) strongCash = true;
    bool fastTicket = snapshot.sceneJustChanged && strongTicket;
    bool fastCash = snapshot.sceneJustChanged && strongCash;

    bool captureTicketPage = snapshot.hasPageSample &&
                             (instantTicketHit || directTicketState ||
                              ((g_shapeA > 0.72f) && (ticketShapeAux > 0.48f) && (g_shapeA > g_shapeB + 0.04f)));
    bool captureCashPage = snapshot.hasPageSample &&
                           (instantCashHit || directCashState ||
                            ((g_shapeB > 0.74f) && (snapshot.preCashSceneAux > 0.28f) && (g_shapeB > g_shapeA + 0.04f)));
    if (!g_hasLearnedTicketPageProfile && captureTicketPage) {
      memcpy(g_pageTicketProfile, snapshot.pageProfile, PAGE_TMPL_LEN);
      g_hasLearnedTicketPageProfile = true;
      StorageNVS::requestSave(true);
    } else if (g_hasLearnedTicketPageProfile && strongTicket && snapshot.hasPageSample) {
      DetectorROI::blendProfile(g_pageTicketProfile, snapshot.pageProfile, PAGE_TMPL_LEN, 15);
    }
    if (!g_hasLearnedCashPageProfile && captureCashPage) {
      memcpy(g_pageCashProfile, snapshot.pageProfile, PAGE_TMPL_LEN);
      g_hasLearnedCashPageProfile = true;
      StorageNVS::requestSave(true);
    } else if (g_hasLearnedCashPageProfile && strongCash && snapshot.hasPageSample) {
      DetectorROI::blendProfile(g_pageCashProfile, snapshot.pageProfile, PAGE_TMPL_LEN, 15);
    }

    if (!g_pageKnown) {
      newA = false;
      newB = false;
      strongTicket = false;
      strongCash = false;
      fastTicket = false;
      fastCash = false;
    }

    if (fastTicket || strongTicket) {
      newA = true;
      newB = false;
    } else if (fastCash || strongCash) {
      newA = false;
      newB = true;
    }

    bool releaseTicketNow =
      ((g_state == ST_TICKET) || (g_prevState == ST_TICKET) || (g_detectState == WAIT_CASH)) &&
      (directCashState || instantCashHit || learnedCashHit ||
       ((haveCashPage && snapshot.prePageCash > 0.84f) &&
        (!haveTicketPage || (snapshot.prePageCash > snapshot.prePageTicket + 0.025f))) ||
       ((g_scoreB > 0.82f) && (g_scoreB > g_scoreA + 0.06f)));
    bool releaseCashNow =
      ((g_state == ST_CASH) || (g_prevState == ST_CASH) || (g_detectState == WAIT_TICKET) || (g_detectState == WAIT_A_AFTER_B)) &&
      (directTicketState || instantTicketHit || learnedTicketHit ||
       ((haveTicketPage && snapshot.prePageTicket > 0.84f) &&
        (!haveCashPage || (snapshot.prePageTicket > snapshot.prePageCash + 0.025f))) ||
       ((g_scoreA > 0.82f) && (g_scoreA > g_scoreB + 0.06f)));
    if (releaseTicketNow) {
      g_smoothA = 0.0f;
      g_stableCountA = 0;
    }
    if (releaseCashNow) {
      g_smoothB = 0.0f;
      g_stableCountB = 0;
    }

    if (newA) g_smoothA = g_smoothA * 0.68f + 0.32f;
    else g_smoothA *= 0.70f;

    if (newB) g_smoothB = g_smoothB * 0.68f + 0.32f;
    else g_smoothB *= 0.68f;

    if (strongTicket) g_smoothB *= 0.42f;
    if (strongCash) g_smoothA *= 0.42f;
    if (snapshot.sceneJustChanged && snapshot.hasLearnedTemplate) {
      g_smoothA *= 0.08f;
      g_smoothB *= 0.08f;
      g_stableCountA = 0;
      g_stableCountB = 0;
    }
    if (learnedTicketHit) {
      g_smoothA = max(g_smoothA, 0.93f);
      g_smoothB *= 0.20f;
      g_stableCountA = max(g_stableCountA, (int)LEARNED_HIT_NEED);
      g_stableCountB = 0;
    }
    if (learnedCashHit) {
      g_smoothB = max(g_smoothB, 0.93f);
      g_smoothA *= 0.20f;
      g_stableCountB = max(g_stableCountB, (int)LEARNED_HIT_NEED);
      g_stableCountA = 0;
    }

    if (fastTicket) {
      g_smoothA = max(g_smoothA, 0.92f);
      g_smoothB *= 0.18f;
    }
    if (fastCash) {
      g_smoothB = max(g_smoothB, 0.92f);
      g_smoothA *= 0.18f;
    }
    if (instantTicketHit) {
      g_smoothA = max(g_smoothA, 0.97f);
      g_smoothB *= 0.12f;
      g_stableCountA = max(g_stableCountA, (int)LEARNED_HIT_NEED);
      g_stableCountB = 0;
    }
    if (instantCashHit) {
      g_smoothB = max(g_smoothB, 0.97f);
      g_smoothA *= 0.12f;
      g_stableCountB = max(g_stableCountB, (int)LEARNED_HIT_NEED);
      g_stableCountA = 0;
    }

    if (snapshot.sceneJustChanged && !snapshot.hasLearnedTemplate) {
      if (g_detectState == WAIT_CASH) {
        g_smoothA *= 0.08f;
        g_stableCountA = 0;
      } else {
        g_smoothB *= 0.08f;
        g_stableCountB = 0;
      }
    }

    bool resA = (g_smoothA > (learnedModeA ? 0.46f : (((g_detectState == WAIT_TICKET) || (g_detectState == WAIT_A_AFTER_B)) ? 0.46f : 0.54f)));
    bool resB = (g_smoothB > (learnedModeB ? 0.50f : ((g_detectState == WAIT_CASH) ? 0.50f : 0.58f)));
    const int hitNeedA = g_hasLearnedTicketTemplate ? min((int)HIT_NEED, (int)LEARNED_HIT_NEED) : (int)HIT_NEED;
    const int hitNeedB = g_hasLearnedCashTemplate ? min((int)HIT_NEED, (int)LEARNED_HIT_NEED) : (int)HIT_NEED;
    if (expectedTicketFastPath) {
      g_smoothA = 1.0f;
      g_smoothB = 0.0f;
      g_stableCountA = max(g_stableCountA, hitNeedA);
      g_stableCountB = 0;
    }
    if (expectedCashFastPath) {
      g_smoothB = 1.0f;
      g_smoothA = 0.0f;
      g_stableCountB = max(g_stableCountB, hitNeedB);
      g_stableCountA = 0;
    }

    if (resA) g_stableCountA = min(g_stableCountA + 1, 12);
    else g_stableCountA = max(g_stableCountA - 2, 0);

    if (resB) g_stableCountB = min(g_stableCountB + 1, 12);
    else g_stableCountB = max(g_stableCountB - 2, 0);

    if (strongTicket) g_stableCountB = 0;
    if (strongCash) g_stableCountA = 0;
    if (fastTicket) {
      g_stableCountA = max(g_stableCountA, hitNeedA);
      g_stableCountB = 0;
    }
    if (fastCash) {
      g_stableCountB = max(g_stableCountB, hitNeedB);
      g_stableCountA = 0;
    }
    if (!g_pageKnown) {
      g_smoothA *= 0.32f;
      g_smoothB *= 0.32f;
      g_stableCountA = max(g_stableCountA - 4, 0);
      g_stableCountB = max(g_stableCountB - 4, 0);
    }

    g_stableA = directTicketState || instantTicketHit || learnedTicketHit || (g_stableCountA >= hitNeedA);
    g_stableB = directCashState || instantCashHit || learnedCashHit || (g_stableCountB >= hitNeedB);
    if (directTicketState && !directCashState) {
      g_smoothA = max(g_smoothA, 0.99f);
      g_smoothB = 0.0f;
      g_stableCountA = max(g_stableCountA, hitNeedA);
      g_stableCountB = 0;
      g_stableA = true;
      g_stableB = false;
    } else if (directCashState && !directTicketState) {
      g_smoothB = max(g_smoothB, 0.99f);
      g_smoothA = 0.0f;
      g_stableCountB = max(g_stableCountB, hitNeedB);
      g_stableCountA = 0;
      g_stableA = false;
      g_stableB = true;
    }
    if (g_stableA && !g_stableB) g_state = ST_TICKET;
    else if (g_stableB && !g_stableA) g_state = ST_CASH;
    else g_state = ST_UNKNOWN;
    if (g_state != g_prevState) {
      g_lastStateChangeMs = millis();
      Serial.printf("STATE,%lu,%s,%.3f,%.3f,%.3f,%.3f\n",
                    (unsigned long)g_lastStateChangeMs,
                    StateMachine::stateName(g_state),
                    g_shapeA,
                    g_shapeB,
                    g_scoreA,
                    g_scoreB);
      if (g_lastSwitchMarkMs > 0 && g_lastStateChangeMs >= g_lastSwitchMarkMs) {
        g_lastDecisionLatencyMs = g_lastStateChangeMs - g_lastSwitchMarkMs;
      }
      if (g_benchPending && g_benchTargetState != ST_UNKNOWN && g_state == g_benchTargetState && g_benchMarkMs > 0 && g_lastStateChangeMs >= g_benchMarkMs) {
        uint32_t lat = g_lastStateChangeMs - g_benchMarkMs;
        g_benchResolved++;
        if (lat <= 500) {
          g_benchPass500++;
          if (g_benchTargetState == ST_TICKET) g_benchTicketPass500++;
          if (g_benchTargetState == ST_CASH) g_benchCashPass500++;
        }
        g_benchPending = false;
      }
      g_prevState = g_state;
    }
  }

  static uint32_t lastV29_2Log = 0;
  if (ENABLE_RUNTIME_DEBUG_LOG && millis() - lastV29_2Log > 2000) {
    Serial.println("[V29.25] T: ok=" + String(g_sceneValid) + " shape=" + String(g_shapeA, 3) + " ink=" + String(g_inkA, 3) + " sc=" + String(g_scoreA, 3) + " sm=" + String(g_smoothA, 3) + " st=" + String(g_stableA));
    Serial.println("[V29.25] C: ok=" + String(g_sceneValid) + " shape=" + String(g_shapeB, 3) + " 2line=" + String(g_bandB, 3) + " sc=" + String(g_scoreB, 3) + " sm=" + String(g_smoothB, 3) + " st=" + String(g_stableB));
    lastV29_2Log = millis();
  }
}

}  // namespace DetectorTransition

namespace StateMachine {

const char* stateName(ScreenState s) {
  switch (s) {
    case ST_TICKET: return "TICKET";
    case ST_CASH: return "CASH";
    default: return "UNKNOWN";
  }
}

const char* modeName(RunMode m) {
  return (m == MODE_DETECT) ? "DETECT" : "MONITOR";
}

const char* rotateModeName(int m) {
  switch (m) {
    case 0: return "NORMAL";
    case 1: return "VFLIP";
    case 2: return "HMIRROR";
    case 3: return "ROTATE_180";
    default: return "NORMAL";
  }
}

const char* resModeName(int m) {
  switch (m) {
    case 0: return "QQVGA 160x120";
    case 1: return "QVGA 320x240";
    case 2: return "VGA 640x480";
    case 3: return "SVGA 800x600";
    default: return "VGA 640x480";
  }
}

void resModeToFrame(int mode, framesize_t& fs, int& w, int& h) {
  switch (mode) {
    case 0: fs = FRAMESIZE_QQVGA; w = 160; h = 120; break;
    case 1: fs = FRAMESIZE_QVGA;  w = 320; h = 240; break;
    case 2: fs = FRAMESIZE_VGA;   w = 640; h = 480; break;
    case 3: fs = FRAMESIZE_SVGA;  w = 800; h = 600; break;
    default: fs = FRAMESIZE_VGA;  w = 640; h = 480; break;
  }
}

}  // namespace StateMachine
