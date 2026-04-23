#pragma once

#include <Arduino.h>

static constexpr char FW_VERSION[] = "ReceiptBot S3 V30.46 Converged Phase62";
static constexpr char AP_SSID[] = "ReceiptBotS3";
static constexpr char AP_PASS[] = "CHANGE_ME";
static constexpr char DEF_STA_SSID[] = "";
static constexpr char DEF_STA_PASS[] = "";
static constexpr char LEGACY_STA_SSID[] = "";
static constexpr char NVS_NS[] = "receipt_s3_v292";

static constexpr uint32_t STA_RETRY_MS = 10000;
static constexpr uint32_t STATUS_SAVE_DEBOUNCE_MS = 5000;
static constexpr uint32_t STREAM_SLICE_MS = 8000;
static constexpr uint32_t STREAM_FRAME_INTERVAL_MS = 15;
static constexpr uint32_t JPG_ACTIVE_MS = 1200;
static constexpr int LIVE_JPG_QUALITY = 60;
static constexpr int PREVIEW_W = 320;
static constexpr int PREVIEW_H = 240;
static constexpr uint32_t PREVIEW_REFRESH_MS = 120;
static constexpr bool ENABLE_RUNTIME_DEBUG_LOG = false;

#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK    15
#define CAM_PIN_SIOD     4
#define CAM_PIN_SIOC     5
#define CAM_PIN_Y9      16
#define CAM_PIN_Y8      17
#define CAM_PIN_Y7      18
#define CAM_PIN_Y6      12
#define CAM_PIN_Y5      10
#define CAM_PIN_Y4       8
#define CAM_PIN_Y3       9
#define CAM_PIN_Y2      11
#define CAM_PIN_VSYNC    6
#define CAM_PIN_HREF     7
#define CAM_PIN_PCLK    13

static constexpr int PIN_OUT_A = 39;
static constexpr int PIN_OUT_B = 40;

static constexpr uint32_t DEF_PRESS_MS = 2000;
static constexpr uint16_t DEF_LOOP_DELAY_MS = 60;
static constexpr uint8_t DEF_HIT_NEED = 2;
static constexpr uint8_t LEARNED_HIT_NEED = 1;
static constexpr uint16_t DEF_COOLDOWN_MS = 3000;
static constexpr uint8_t DEF_RELAY_STRENGTH_PCT_A = 60;
static constexpr uint8_t DEF_RELAY_STRENGTH_PCT_B = 65;
static constexpr uint32_t DEF_RELAY_RISE_MS_A = 1000;
static constexpr uint32_t DEF_RELAY_RISE_MS_B = 500;
static constexpr uint32_t DEF_RELAY_HOLD_MS_A = 0;
static constexpr uint32_t DEF_RELAY_HOLD_MS_B = 200;
static constexpr uint32_t DEF_RELAY_FALL_MS_A = 1000;
static constexpr uint32_t DEF_RELAY_FALL_MS_B = 1000;
static constexpr uint8_t DEF_RELAY_KICK_PCT_A = 0;
static constexpr uint8_t DEF_RELAY_KICK_PCT_B = 0;
static constexpr uint16_t DEF_RELAY_KICK_MS_A = 0;
static constexpr uint16_t DEF_RELAY_KICK_MS_B = 0;
static constexpr uint32_t REC_PRESS_MS = 2000;
static constexpr uint16_t REC_LOOP_DELAY_MS = 60;
static constexpr uint8_t REC_HIT_NEED = 2;
static constexpr uint16_t REC_COOLDOWN_MS = 3000;
static constexpr uint8_t REC_RELAY_STRENGTH_PCT_A = 60;
static constexpr uint8_t REC_RELAY_STRENGTH_PCT_B = 65;
static constexpr uint32_t REC_RELAY_RISE_MS_A = 1000;
static constexpr uint32_t REC_RELAY_RISE_MS_B = 500;
static constexpr uint32_t REC_RELAY_HOLD_MS_A = 0;
static constexpr uint32_t REC_RELAY_HOLD_MS_B = 200;
static constexpr uint32_t REC_RELAY_FALL_MS_A = 1000;
static constexpr uint32_t REC_RELAY_FALL_MS_B = 1000;
static constexpr uint8_t REC_RELAY_KICK_PCT_A = 0;
static constexpr uint8_t REC_RELAY_KICK_PCT_B = 0;
static constexpr uint16_t REC_RELAY_KICK_MS_A = 0;
static constexpr uint16_t REC_RELAY_KICK_MS_B = 0;
static constexpr uint32_t DEF_COUNT_LIMIT = 0;
static constexpr uint32_t DEF_PAIR_TIMEOUT_AB_MS = 8000;
static constexpr uint32_t DEF_PAIR_TIMEOUT_BA_MS = 0;
static constexpr uint32_t DEF_PAIR_RETRY_LIMIT_A = 0;
static constexpr uint32_t DEF_PAIR_RETRY_LIMIT_B = 0;
static constexpr uint32_t REC_PAIR_RETRY_LIMIT_A = 0;
static constexpr uint32_t REC_PAIR_RETRY_LIMIT_B = 0;
static constexpr int DEF_BRIGHTNESS = 1;
static constexpr int DEF_CONTRAST = 2;
static constexpr int DEF_SATURATION = -1;
static constexpr int DEF_AE_LEVEL = 0;
static constexpr int DEF_ROTATE_MODE = 3;
static constexpr int DEF_RES_MODE = 1;

static constexpr uint32_t RELAY_PWM_FREQ = 8000;
static constexpr uint8_t RELAY_PWM_BITS = 10;
static constexpr uint32_t RELAY_PWM_MAX_DUTY = (1u << RELAY_PWM_BITS) - 1u;
static constexpr uint8_t RELAY_PWM_CH_A = 0;
static constexpr uint8_t RELAY_PWM_CH_B = 1;

static constexpr int TMPL_W = 24;
static constexpr int TMPL_H = 12;
static constexpr int TMPL_LEN = 24 * 12;
static constexpr int PAGE_TMPL_W = 28;
static constexpr int PAGE_TMPL_H = 18;
static constexpr int PAGE_TMPL_LEN = PAGE_TMPL_W * PAGE_TMPL_H;

static constexpr char TMPL_TICKET_A_DEFAULT[] =
  "000000000000000000000000"
  "000000000000010011011100"
  "110111111000010011011100"
  "000011110010010011010100"
  "100000110010010001010100"
  "000011110010010001010100"
  "010000000000010001010100"
  "010000000000010001010100"
  "000111111000010000010100"
  "000000000010010000010100"
  "010001000010010000011100"
  "010001001010111000011100";

static constexpr char TMPL_CASH_B_DEFAULT[] =
  "111111110111011100000000"
  "111111110011011100000000"
  "111111000000000000000000"
  "111111110000100000000000"
  "111111110000000000000000"
  "111111110010011010000000"
  "111111110000010000000000"
  "111101010001111100000000"
  "111101010000000000000000"
  "111001011000011000000000"
  "111010001011111110000000"
  "110000000000000000000000";
