#include <cstring>

#include "app_state.h"

namespace {

bool matchesConfiguredAlias(const char* ssid, const char* alias) {
  return ssid && ssid[0] != '\0' && alias && alias[0] != '\0' && strcmp(ssid, alias) == 0;
}

void saveRuntimeConfig() {
  prefs.putUInt("press", PRESS_MS);
  prefs.putUInt("loop", LOOP_DELAY_MS);
  prefs.putUChar("hit", HIT_NEED);
  prefs.putUInt("cool", COOLDOWN_MS);
  prefs.putUChar("forcepct", RELAY_STRENGTH_PCT_A);
  prefs.putUInt("rise", RELAY_RISE_MS_A);
  prefs.putUInt("hold", RELAY_HOLD_MS_A);
  prefs.putUChar("forcea", RELAY_STRENGTH_PCT_A);
  prefs.putUChar("forceb", RELAY_STRENGTH_PCT_B);
  prefs.putUInt("risea", RELAY_RISE_MS_A);
  prefs.putUInt("riseb", RELAY_RISE_MS_B);
  prefs.putUInt("holda", RELAY_HOLD_MS_A);
  prefs.putUInt("holdb", RELAY_HOLD_MS_B);
  prefs.putUInt("falla", RELAY_FALL_MS_A);
  prefs.putUInt("fallb", RELAY_FALL_MS_B);
  prefs.putUChar("kickpct", 0);
  prefs.putUInt("kickms", 0);
  prefs.putInt("cbr", CAM_BRIGHTNESS);
  prefs.putInt("cct", CAM_CONTRAST);
  prefs.putInt("cst", CAM_SATURATION);
  prefs.putInt("cae", CAM_AE_LEVEL);
  prefs.putInt("crot", CAM_ROTATE_MODE);
  prefs.putInt("cres", CAM_RES_MODE);
  prefs.putBool("focus", FOCUS_MODE);
  prefs.putBool("lockae", LOCK_AE);
  prefs.putBool("relay", OUT_ACTIVE_LOW);
  prefs.putInt("ax", roiA.x); prefs.putInt("ay", roiA.y); prefs.putInt("aw", roiA.w); prefs.putInt("ah", roiA.h);
  prefs.putInt("bx", roiB.x); prefs.putInt("by", roiB.y); prefs.putInt("bw", roiB.w); prefs.putInt("bh", roiB.h);
  prefs.putUInt("ticketCnt", ticketCount);
  prefs.putUInt("cashCnt", cashCount);
  prefs.putUInt("totalCnt", totalCount);
  prefs.putUInt("limit", COUNT_LIMIT);
  prefs.putUInt("ptout", PAIR_TIMEOUT_AB_MS);
  prefs.putUInt("ptoutab", PAIR_TIMEOUT_AB_MS);
  prefs.putUInt("ptoutba", PAIR_TIMEOUT_BA_MS);
  prefs.putUInt("prlimit", PAIR_RETRY_LIMIT_A);
  prefs.putUInt("prlima", PAIR_RETRY_LIMIT_A);
  prefs.putUInt("prlimb", PAIR_RETRY_LIMIT_B);
  prefs.putInt("mode", (int)g_mode);
  prefs.putInt("dstate", (int)g_detectState);
  prefs.putBool("enabled", g_enabled);
  prefs.putBool("waitCash", g_detectState == WAIT_CASH);
  prefs.putUInt("waitStart", (g_detectState == WAIT_TICKET) ? 0 : waitStartMs);
  prefs.putUInt("lastTrig", g_lastTriggerMs);
  prefs.putBool("autoL", g_autoLock);
  prefs.putBool("stae", STA_ENABLED);
  prefs.putString("stas", STA_SSID);
  prefs.putString("stap", STA_PASSWD);
}

void saveLearnedTemplates() {
  prefs.putBool("ltA", g_hasLearnedTicketTemplate);
  prefs.putBool("ltB", g_hasLearnedCashTemplate);
  prefs.putBool("lpT", g_hasLearnedTicketPageProfile);
  prefs.putBool("lpC", g_hasLearnedCashPageProfile);
  if (g_hasLearnedTicketTemplate) prefs.putBytes("tmplA", g_tmplTicketA, TMPL_LEN + 1); else prefs.remove("tmplA");
  if (g_hasLearnedCashTemplate) prefs.putBytes("tmplB", g_tmplCashB, TMPL_LEN + 1); else prefs.remove("tmplB");
  if (g_hasLearnedTicketPageProfile) prefs.putBytes("pgTA", g_pageTicketProfile, PAGE_TMPL_LEN); else prefs.remove("pgTA");
  if (g_hasLearnedCashPageProfile) prefs.putBytes("pgCB", g_pageCashProfile, PAGE_TMPL_LEN); else prefs.remove("pgCB");
}

void loadRuntimeConfig() {
  PRESS_MS = prefs.getUInt("press", PRESS_MS);
  LOOP_DELAY_MS = prefs.getUInt("loop", LOOP_DELAY_MS);
  HIT_NEED = prefs.getUChar("hit", HIT_NEED);
  COOLDOWN_MS = prefs.getUInt("cool", COOLDOWN_MS);
  uint8_t forceShared = prefs.getUChar("forcepct", RELAY_STRENGTH_PCT_A);
  uint32_t riseShared = prefs.getUInt("rise", RELAY_RISE_MS_A);
  uint32_t holdShared = prefs.getUInt("hold", RELAY_HOLD_MS_A);
  RELAY_STRENGTH_PCT_A = prefs.getUChar("forcea", forceShared);
  RELAY_STRENGTH_PCT_B = prefs.getUChar("forceb", forceShared);
  RELAY_RISE_MS_A = prefs.getUInt("risea", riseShared);
  RELAY_RISE_MS_B = prefs.getUInt("riseb", riseShared);
  RELAY_HOLD_MS_A = prefs.getUInt("holda", holdShared);
  RELAY_HOLD_MS_B = prefs.getUInt("holdb", holdShared);
  RELAY_FALL_MS_A = prefs.getUInt("falla", RELAY_FALL_MS_A);
  RELAY_FALL_MS_B = prefs.getUInt("fallb", RELAY_FALL_MS_B);
  RELAY_KICK_PCT_A = 0;
  RELAY_KICK_PCT_B = 0;
  RELAY_KICK_MS_A = 0;
  RELAY_KICK_MS_B = 0;
  RELAY_STRENGTH_PCT_A = constrain(RELAY_STRENGTH_PCT_A, (uint8_t)10, (uint8_t)100);
  RELAY_STRENGTH_PCT_B = constrain(RELAY_STRENGTH_PCT_B, (uint8_t)10, (uint8_t)100);
  RELAY_KICK_PCT_A = 0;
  RELAY_KICK_PCT_B = 0;
  RELAY_KICK_MS_A = 0;
  RELAY_KICK_MS_B = 0;
  CAM_BRIGHTNESS = prefs.getInt("cbr", CAM_BRIGHTNESS);
  CAM_CONTRAST = prefs.getInt("cct", CAM_CONTRAST);
  CAM_SATURATION = prefs.getInt("cst", CAM_SATURATION);
  CAM_AE_LEVEL = prefs.getInt("cae", CAM_AE_LEVEL);
  CAM_ROTATE_MODE = prefs.getInt("crot", CAM_ROTATE_MODE);
  CAM_RES_MODE = prefs.getInt("cres", CAM_RES_MODE);
  FOCUS_MODE = prefs.getBool("focus", FOCUS_MODE);
  LOCK_AE = prefs.getBool("lockae", LOCK_AE);
  StateMachine::resModeToFrame(CAM_RES_MODE, FRAME_SIZE, FRAME_W, FRAME_H);
  OUT_ACTIVE_LOW = prefs.getBool("relay", OUT_ACTIVE_LOW);
  roiA.x = prefs.getInt("ax", roiA.x); roiA.y = prefs.getInt("ay", roiA.y); roiA.w = prefs.getInt("aw", roiA.w); roiA.h = prefs.getInt("ah", roiA.h);
  roiB.x = prefs.getInt("bx", roiB.x); roiB.y = prefs.getInt("by", roiB.y); roiB.w = prefs.getInt("bw", roiB.w); roiB.h = prefs.getInt("bh", roiB.h);
  clampROI_Safe(roiA, FRAME_W, FRAME_H);
  clampROI_Safe(roiB, FRAME_W, FRAME_H);
  ticketCount = prefs.getUInt("ticketCnt", ticketCount);
  cashCount = prefs.getUInt("cashCnt", cashCount);
  totalCount = prefs.getUInt("totalCnt", totalCount);
  COUNT_LIMIT = prefs.getUInt("limit", COUNT_LIMIT);
  uint32_t legacyPairTimeout = prefs.getUInt("ptout", PAIR_TIMEOUT_AB_MS);
  PAIR_TIMEOUT_AB_MS = prefs.getUInt("ptoutab", legacyPairTimeout);
  PAIR_TIMEOUT_BA_MS = prefs.getUInt("ptoutba", PAIR_TIMEOUT_BA_MS);
  uint32_t legacyRetryLimit = prefs.getUInt("prlimit", PAIR_RETRY_LIMIT_A);
  PAIR_RETRY_LIMIT_A = prefs.getUInt("prlima", legacyRetryLimit);
  PAIR_RETRY_LIMIT_B = prefs.getUInt("prlimb", legacyRetryLimit);
  g_mode = (RunMode)prefs.getInt("mode", (int)MODE_MONITOR);
  g_enabled = prefs.getBool("enabled", false);
  int legacyDetectState = prefs.getBool("waitCash", false) ? (int)WAIT_CASH : (int)WAIT_TICKET;
  int storedDetectState = prefs.getInt("dstate", legacyDetectState);
  if (storedDetectState < (int)WAIT_TICKET || storedDetectState > (int)WAIT_A_AFTER_B) storedDetectState = (int)WAIT_TICKET;
  g_detectState = (DetectState)storedDetectState;
  waitStartMs = (g_detectState == WAIT_TICKET) ? 0 : prefs.getUInt("waitStart", 0);
  g_lastTriggerMs = prefs.getUInt("lastTrig", 0);
  g_autoLock = prefs.getBool("autoL", true);
  STA_ENABLED = prefs.getBool("stae", false);
  String staSsid = prefs.getString("stas", "");
  String staPass = prefs.getString("stap", "");
  staSsid.toCharArray(STA_SSID, sizeof(STA_SSID));
  staPass.toCharArray(STA_PASSWD, sizeof(STA_PASSWD));
  if (!STA_ENABLED && (matchesConfiguredAlias(STA_SSID, DEF_STA_SSID) || matchesConfiguredAlias(STA_SSID, LEGACY_STA_SSID))) {
    STA_ENABLED = true;
  }
  if (STA_ENABLED && !hasSTAConfig()) setDefaultSTAConfig();
  if (matchesConfiguredAlias(STA_SSID, LEGACY_STA_SSID)) setDefaultSTAConfig();
}

void loadLearnedTemplates() {
  resetTemplatesToDefault();
  g_hasLearnedTicketTemplate = prefs.getBool("ltA", false);
  g_hasLearnedCashTemplate = prefs.getBool("ltB", false);
  g_hasLearnedTicketPageProfile = prefs.getBool("lpT", false);
  g_hasLearnedCashPageProfile = prefs.getBool("lpC", false);
  if (g_hasLearnedTicketTemplate && prefs.getBytesLength("tmplA") == (TMPL_LEN + 1)) {
    prefs.getBytes("tmplA", g_tmplTicketA, TMPL_LEN + 1);
    g_tmplTicketA[TMPL_LEN] = '\0';
  } else {
    memcpy(g_tmplTicketA, TMPL_TICKET_A_DEFAULT, TMPL_LEN + 1);
    g_hasLearnedTicketTemplate = false;
  }
  if (g_hasLearnedCashTemplate && prefs.getBytesLength("tmplB") == (TMPL_LEN + 1)) {
    prefs.getBytes("tmplB", g_tmplCashB, TMPL_LEN + 1);
    g_tmplCashB[TMPL_LEN] = '\0';
  } else {
    memcpy(g_tmplCashB, TMPL_CASH_B_DEFAULT, TMPL_LEN + 1);
    g_hasLearnedCashTemplate = false;
  }
  if (g_hasLearnedTicketPageProfile && prefs.getBytesLength("pgTA") == PAGE_TMPL_LEN) {
    prefs.getBytes("pgTA", g_pageTicketProfile, PAGE_TMPL_LEN);
  } else {
    memset(g_pageTicketProfile, 0, PAGE_TMPL_LEN);
    g_hasLearnedTicketPageProfile = false;
  }
  if (g_hasLearnedCashPageProfile && prefs.getBytesLength("pgCB") == PAGE_TMPL_LEN) {
    prefs.getBytes("pgCB", g_pageCashProfile, PAGE_TMPL_LEN);
  } else {
    memset(g_pageCashProfile, 0, PAGE_TMPL_LEN);
    g_hasLearnedCashPageProfile = false;
  }
}

}  // namespace

namespace StorageNVS {

void requestSave(bool force) {
  g_savePending = true;
  g_lastSaveRequestMs = millis();
  if (force) g_forceSaveAll = true;
}

void saveToNVS() {
  prefs.begin(NVS_NS, false);
  prefs.putUChar("ver", 1);
  saveRuntimeConfig();
  saveLearnedTemplates();
  prefs.end();
}

void flushSaveIfNeeded(bool force) {
  if (!g_savePending) return;
  uint32_t now = millis();
  if (force || g_forceSaveAll || (uint32_t)(now - g_lastSaveRequestMs) >= STATUS_SAVE_DEBOUNCE_MS) {
    saveToNVS();
    g_savePending = false;
    g_forceSaveAll = false;
  }
}

void loadFromNVS() {
  prefs.begin(NVS_NS, false);
  uint8_t ver = prefs.getUChar("ver", 0);
  if (ver != 1) {
    prefs.clear();
    prefs.end();
    setDefaultSTAConfig();
    return;
  }
  loadRuntimeConfig();
  loadLearnedTemplates();
  prefs.end();
}

void resetNVS() {
  prefs.begin(NVS_NS, false);
  prefs.clear();
  prefs.end();
}

}  // namespace StorageNVS
