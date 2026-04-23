#include "app_state.h"

#include <esp_arduino_version.h>

namespace OutputDriver {

namespace {

uint8_t pwmChannelForPin(int pin) {
  return (pin == PIN_OUT_B) ? RELAY_PWM_CH_B : RELAY_PWM_CH_A;
}

bool attachPwmForPin(int pin) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcAttachChannel(pin, RELAY_PWM_FREQ, RELAY_PWM_BITS, pwmChannelForPin(pin));
#else
  if (!ledcSetup(pwmChannelForPin(pin), RELAY_PWM_FREQ, RELAY_PWM_BITS)) return false;
  ledcAttachPin(pin, pwmChannelForPin(pin));
  return true;
#endif
}

void writePwmForPin(int pin, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite((uint8_t)pin, duty);
#else
  ledcWrite(pwmChannelForPin(pin), duty);
#endif
}

}

void requestSave(bool force) {
  g_savePending = true;
  g_lastSaveRequestMs = millis();
  if (force) g_forceSaveAll = true;
}

PulseJob* pulseJobForPin(int pin) {
  if (pin == PIN_OUT_A) return &g_pulseA;
  if (pin == PIN_OUT_B) return &g_pulseB;
  return nullptr;
}

bool isPulseBusy(int pin) {
  PulseJob* job = pulseJobForPin(pin);
  return job ? job->active : false;
}

bool initPwmOutputs() {
  bool okA = attachPwmForPin(PIN_OUT_A);
  bool okB = attachPwmForPin(PIN_OUT_B);
  g_pwmOutputsReady = okA && okB;
  return g_pwmOutputsReady;
}

static uint8_t relayStrengthPctForPin(int pin) {
  return (pin == PIN_OUT_B) ? RELAY_STRENGTH_PCT_B : RELAY_STRENGTH_PCT_A;
}

uint32_t relayRiseMsForPin(int pin) {
  return (pin == PIN_OUT_B) ? RELAY_RISE_MS_B : RELAY_RISE_MS_A;
}

uint32_t relayHoldMsForPin(int pin) {
  return (pin == PIN_OUT_B) ? RELAY_HOLD_MS_B : RELAY_HOLD_MS_A;
}

uint32_t relayFallMsForPin(int pin) {
  return (pin == PIN_OUT_B) ? RELAY_FALL_MS_B : RELAY_FALL_MS_A;
}

uint32_t effectivePressMsForPin(int pin) {
  uint32_t total = (uint32_t)relayRiseMsForPin(pin) + (uint32_t)relayHoldMsForPin(pin) + (uint32_t)relayFallMsForPin(pin);
  return total;
}

uint32_t effectivePressMs() {
  return max(effectivePressMsForPin(PIN_OUT_A), effectivePressMsForPin(PIN_OUT_B));
}

static uint32_t pctToDuty(uint8_t loadPct) {
  uint8_t pct = constrain(loadPct, 0, 100);
  uint8_t pinPct = OUT_ACTIVE_LOW ? (uint8_t)(100 - pct) : pct;
  return (uint32_t)(((uint64_t)pinPct * RELAY_PWM_MAX_DUTY + 50u) / 100u);
}

static void writeOutputPct(int pin, uint8_t loadPct) {
  uint32_t duty = pctToDuty(loadPct);
  if (g_pwmOutputsReady) {
    writePwmForPin(pin, duty);
  } else {
    bool on = loadPct > 0;
    bool level = OUT_ACTIVE_LOW ? !on : on;
    digitalWrite(pin, level ? HIGH : LOW);
  }
}

void outWrite(int pin, bool on) {
  writeOutputPct(pin, on ? 100 : 0);
}

void startPulseOutput(int pin) {
  PulseJob* job = pulseJobForPin(pin);
  if (!job || job->active) return;
  uint32_t pulseMs = effectivePressMsForPin(pin);
  if (pulseMs == 0) {
    writeOutputPct(pin, 0);
    return;
  }
  uint32_t riseMs = relayRiseMsForPin(pin);
  uint8_t peakPct = relayStrengthPctForPin(pin);
  writeOutputPct(pin, riseMs == 0 ? peakPct : 0);
  job->active = true;
  job->pin = pin;
  job->startedAt = millis();
}

void updatePulseOutputs() {
  uint32_t now = millis();
  PulseJob* jobs[2] = {&g_pulseA, &g_pulseB};
  for (PulseJob* job : jobs) {
    if (!job->active) continue;
    uint32_t pulseMs = effectivePressMsForPin(job->pin);
    uint32_t elapsed = now - job->startedAt;
    uint8_t peakPct = relayStrengthPctForPin(job->pin);
    uint32_t riseMs = relayRiseMsForPin(job->pin);
    uint32_t holdMs = relayHoldMsForPin(job->pin);
    uint32_t fallMs = relayFallMsForPin(job->pin);
    if (pulseMs == 0 || elapsed >= pulseMs) {
      writeOutputPct(job->pin, 0);
      job->active = false;
      continue;
    }
    uint8_t pct = 0;
    if (riseMs > 0 && elapsed < riseMs) {
      pct = (uint8_t)(((uint32_t)peakPct * elapsed) / riseMs);
    } else if (elapsed < (uint32_t)riseMs + (uint32_t)holdMs) {
      pct = peakPct;
    } else if (fallMs > 0) {
      uint32_t fallElapsed = elapsed - ((uint32_t)riseMs + (uint32_t)holdMs);
      if (fallElapsed < fallMs) {
        pct = (uint8_t)(((uint32_t)peakPct * (fallMs - fallElapsed)) / fallMs);
      } else {
        pct = 0;
      }
    } else {
      pct = 0;
    }
    writeOutputPct(job->pin, pct);
  }
}

void pulseOutput(int pin) {
  startPulseOutput(pin);
}

}
