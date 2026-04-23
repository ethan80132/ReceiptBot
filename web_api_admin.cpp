#include <Arduino.h>
#include <Update.h>
#include <string.h>

#include "app_state.h"

namespace {

static const char* otaHtml =
"<!DOCTYPE html><html><head><meta charset='utf-8'><title>ReceiptBot OTA</title></head>"
"<body style='font-family:sans-serif;margin:40px;background:#f5f6f8;color:#333;'>"
"<div style='max-width:500px;margin:auto;background:#fff;padding:20px;border-radius:12px;box-shadow:0 4px 6px rgba(0,0,0,0.1);'>"
"<h2>韌體更新 (OTA)</h2><p style='color:#666;font-size:14px;'>請選擇 Arduino 編譯輸出的 <b>.bin</b> 檔案後上傳，完成後裝置會自動重新啟動。</p>"
"<form method='POST' action='/update' enctype='multipart/form-data'>"
"<input type='file' name='update' style='display:block;margin-bottom:20px;padding:10px;border:1px solid #ccc;width:100%;box-sizing:border-box;'>"
"<input type='submit' value='上傳 Firmware' style='background:#6f42c1;color:white;border:none;padding:12px 20px;border-radius:8px;cursor:pointer;font-weight:bold;width:100%;'>"
"</form></div></body></html>";

class JsonBuilder {
public:
  String s;
  bool first;

  explicit JsonBuilder(size_t reserveSize = 512) : first(true) {
    s.reserve(reserveSize);
    s = "{";
  }

  void add(const char* key, uint32_t value) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += String(value);
  }

  void add(const char* key, const char* value, bool quote = true) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    if (quote) s += "\"";
    s += value;
    if (quote) s += "\"";
  }

  void add(const char* key, bool value) {
    comma();
    s += "\"";
    s += key;
    s += "\":";
    s += (value ? "true" : "false");
  }

  String end() {
    s += "}";
    return s;
  }

private:
  void comma() {
    if (!first) s += ",";
    first = false;
  }
};

}  // namespace

namespace WebAPI {

void handleWiFiCfg(WebServer& server) {
  if (server.hasArg("clear") && server.arg("clear") == "1") {
    WiFiManagerModule::clearSTAConfig();
  } else {
    if (server.hasArg("stae")) STA_ENABLED = (server.arg("stae").toInt() != 0);
    if (server.hasArg("ssid")) {
      String v = server.arg("ssid");
      v.trim();
      v.toCharArray(STA_SSID, sizeof(STA_SSID));
    }
    if (server.hasArg("pass")) {
      String v = server.arg("pass");
      v.toCharArray(STA_PASSWD, sizeof(STA_PASSWD));
    }
    if (!WiFiManagerModule::hasSTAConfig()) STA_ENABLED = false;
  }
  WiFiManagerModule::startWiFi();
  StorageNVS::requestSave(true);
  server.send(200, "text/plain", "WIFI_CFG_OK");
}

void handleWiFiScan(WebServer& server) {
  if (server.hasArg("start") && server.arg("start").toInt() != 0) {
    WiFiManagerModule::beginWiFiScan();
  }
  server.send(200, "application/json", WiFiManagerModule::getWiFiScanJson());
}

void handleLearnTicket(WebServer& server) {
  camera_fb_t* fb = esp_camera_fb_get();
  bool ok = false;
  if (fb) {
    uint8_t pageBuf[PAGE_TMPL_LEN];
    ROI pageROI = DetectorROI::makeSemanticPageROI(fb->width, fb->height);
    bool okRoi = DetectorROI::buildTemplateFromROI(fb, roiA, g_tmplTicketA, TMPL_W, TMPL_H);
    bool okPage = DetectorROI::buildProfileFromROI(fb, pageROI, pageBuf, PAGE_TMPL_W, PAGE_TMPL_H);
    if (okRoi) g_hasLearnedTicketTemplate = true;
    if (okPage) {
      memcpy(g_pageTicketProfile, pageBuf, PAGE_TMPL_LEN);
      g_hasLearnedTicketPageProfile = true;
    }
    ok = okRoi && okPage;
    esp_camera_fb_return(fb);
  }
  if (ok) {
    StorageNVS::requestSave(true);
    Serial.println(F("[V29.50] Learned ticket ROI + page fingerprint"));
  }
  server.send(200, "text/plain", ok ? "LEARN_TICKET_OK" : "LEARN_TICKET_FAIL");
}

void handleLearnCash(WebServer& server) {
  camera_fb_t* fb = esp_camera_fb_get();
  bool ok = false;
  if (fb) {
    uint8_t pageBuf[PAGE_TMPL_LEN];
    ROI pageROI = DetectorROI::makeSemanticPageROI(fb->width, fb->height);
    bool okRoi = DetectorROI::buildTemplateFromROI(fb, roiB, g_tmplCashB, TMPL_W, TMPL_H);
    bool okPage = DetectorROI::buildProfileFromROI(fb, pageROI, pageBuf, PAGE_TMPL_W, PAGE_TMPL_H);
    if (okRoi) g_hasLearnedCashTemplate = true;
    if (okPage) {
      memcpy(g_pageCashProfile, pageBuf, PAGE_TMPL_LEN);
      g_hasLearnedCashPageProfile = true;
    }
    ok = okRoi && okPage;
    esp_camera_fb_return(fb);
  }
  if (ok) {
    StorageNVS::requestSave(true);
    Serial.println(F("[V29.50] Learned cash ROI + page fingerprint"));
  }
  server.send(200, "text/plain", ok ? "LEARN_CASH_OK" : "LEARN_CASH_FAIL");
}

void handleClearTemplates(WebServer& server) {
  resetTemplatesToDefault();
  StorageNVS::requestSave(true);
  server.send(200, "text/plain", "CLEAR_TEMPLATES_OK");
}

void handleOTA(WebServer& server) {
  server.send(200, "text/html; charset=utf-8", otaHtml);
}

void handleUpdateComplete(WebServer& server) {
  server.sendHeader("Connection", "close");
  String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'></head><body style='font-family:sans-serif;margin:40px;'><h2>");
  html += Update.hasError() ? F("韌體更新失敗 FAIL") : F("韌體更新成功，裝置即將重啟...");
  html += F("</h2></body></html>");
  server.send(200, "text/html; charset=utf-8", html);
  delay(1000);
  ESP.restart();
}

void handleUpdateUpload(WebServer& server) {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) Update.printError(Serial);
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) Serial.printf("Update Success\n");
  }
}

void handleMarkSwitch(WebServer& server) {
  g_lastSwitchMarkMs = millis();
  g_lastDecisionLatencyMs = 0;
  g_benchMarkMs = g_lastSwitchMarkMs;
  g_benchPending = true;
  String target = server.hasArg("target") ? server.arg("target") : "";
  target.toLowerCase();
  if (target == "ticket") {
    g_benchTargetState = ST_TICKET;
    g_benchTotal++;
    g_benchTicketTotal++;
  } else if (target == "cash") {
    g_benchTargetState = ST_CASH;
    g_benchTotal++;
    g_benchCashTotal++;
  } else {
    g_benchTargetState = ST_UNKNOWN;
  }
  server.send(200, "text/plain", "OK");
}

void handleBenchReset(WebServer& server) {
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
  server.send(200, "text/plain", "OK");
}

void handleBenchStatus(WebServer& server) {
  JsonBuilder j;
  j.add("total", (uint32_t)g_benchTotal);
  j.add("pass500", (uint32_t)g_benchPass500);
  j.add("resolved", (uint32_t)g_benchResolved);
  j.add("timeout", (uint32_t)g_benchTimeout);
  j.add("pending", g_benchPending);
  j.add("target", StateMachine::stateName(g_benchTargetState));
  j.add("lastLatencyMs", (uint32_t)g_lastDecisionLatencyMs);
  j.add("ticketTotal", (uint32_t)g_benchTicketTotal);
  j.add("ticketPass500", (uint32_t)g_benchTicketPass500);
  j.add("cashTotal", (uint32_t)g_benchCashTotal);
  j.add("cashPass500", (uint32_t)g_benchCashPass500);
  server.send(200, "application/json", j.end());
}

}  // namespace WebAPI
