#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "Config.h"
#include "Display.h"
#include "AnimationController.h"
#include "InputManager.h"
#include "BehaviourFSM.h"
#include "StartupAnimation.h"
#include "BatteryBitmaps.h"
#include <ESP8266WiFi.h>

Display display;
AnimationController animation(display);
InputManager inputManager;
BehaviourFSM behaviour(animation);
StartupAnimation startup(display);
bool behaviourStarted = false;
uint32_t behaviourStartedAt = 0;

// Battery monitor: Wemos D1 mini external A0 divider calibration.
// With the 330k external resistor and onboard 220k/100k divider,
// the nominal battery-to-ADC scale factor is 6.5.
constexpr float BATTERY_ADC_SCALE = 6.126f;
constexpr uint8_t BATTERY_SAMPLE_COUNT = 16;
constexpr uint32_t BATTERY_SAMPLE_INTERVAL_MS = 25UL;
constexpr uint32_t BATTERY_DIAGNOSTIC_INTERVAL_MS = 1000UL;

constexpr float BATTERY_LOW_V = 3.70f;
constexpr float BATTERY_LOW_RECOVERY_V = 3.80f;
constexpr float BATTERY_CRITICAL_V = 3.55f;
constexpr float BATTERY_CRITICAL_RECOVERY_V = 3.65f;
constexpr float BATTERY_EMERGENCY_V = 3.30f;
constexpr uint32_t BATTERY_EMERGENCY_CONFIRM_MS = 30000UL;
constexpr uint32_t BATTERY_CRITICAL_REPEAT_MS = 5UL * 60UL * 1000UL;
constexpr uint32_t BATTERY_LOW_DISPLAY_MS = 3000UL;
constexpr uint32_t BATTERY_CRITICAL_DISPLAY_MS = 5000UL;
constexpr uint32_t BATTERY_FULL_DISPLAY_MS = 3000UL;
constexpr uint32_t BATTERY_FULL_CONFIRM_MS = 3000UL;
constexpr uint32_t BATTERY_EMERGENCY_DISPLAY_MS = 5000UL;

enum BatteryState : uint8_t { BATTERY_NORMAL, BATTERY_LOW, BATTERY_CRITICAL, BATTERY_EMERGENCY };
BatteryState batteryState = BATTERY_NORMAL;

uint16_t batterySamples[BATTERY_SAMPLE_COUNT] = {};
uint8_t batterySampleIndex = 0;
uint8_t batterySamplesCollected = 0;
uint32_t batterySampleSum = 0;
uint32_t lastBatterySampleAt = 0;
uint32_t lastBatteryDiagnosticAt = 0;
float filteredBatteryVoltage = 0.0f;
uint16_t filteredBatteryRaw = 0;

bool lowBatteryNotified = false;
uint32_t lastCriticalReminderAt = 0;
uint32_t emergencyLowSince = 0;
bool emergencyWarningStarted = false;
uint32_t emergencyWarningStartedAt = 0;
bool fullBatteryChecked = false;
uint32_t fullBatteryVoltageSince = 0;

void updateBatterySampling(uint32_t now) {
  if (static_cast<uint32_t>(now - lastBatterySampleAt) < BATTERY_SAMPLE_INTERVAL_MS) return;
  lastBatterySampleAt = now;

  const uint16_t raw = analogRead(A0);
  if (batterySamplesCollected == BATTERY_SAMPLE_COUNT) {
    batterySampleSum -= batterySamples[batterySampleIndex];
  } else {
    ++batterySamplesCollected;
  }
  batterySamples[batterySampleIndex] = raw;
  batterySampleSum += raw;
  batterySampleIndex = (batterySampleIndex + 1) % BATTERY_SAMPLE_COUNT;

  if (batterySamplesCollected == BATTERY_SAMPLE_COUNT) {
    filteredBatteryRaw = static_cast<uint16_t>((batterySampleSum + BATTERY_SAMPLE_COUNT / 2) / BATTERY_SAMPLE_COUNT);
    filteredBatteryVoltage = (static_cast<float>(filteredBatteryRaw) / 1023.0f) * BATTERY_ADC_SCALE;
  }
}

void updateBatteryMonitor(uint32_t now) {
  if (batterySamplesCollected < BATTERY_SAMPLE_COUNT) return;

  if (static_cast<uint32_t>(now - lastBatteryDiagnosticAt) >= BATTERY_DIAGNOSTIC_INTERVAL_MS) {
    lastBatteryDiagnosticAt = now;
    Serial.print(F("Battery ADC raw(avg)="));
    Serial.print(filteredBatteryRaw);
    Serial.print(F(" | estimated voltage="));
    Serial.print(filteredBatteryVoltage, 3);
    Serial.println(F(" V"));
    if (filteredBatteryRaw < 350 || filteredBatteryRaw > 750) {
      Serial.println(F("WARNING: A0 reading outside expected range; battery actions inhibited."));
    }
  }

  // Reject implausible ADC values. This prevents an open/shorted A0 input or
  // an incorrectly scaled board ADC from being interpreted as an empty cell.
  // Expected raw readings for the configured divider are roughly 519-661
  // over the 3.3-4.2 V operating range.
  if ((filteredBatteryRaw < 350 || filteredBatteryRaw > 750) && batteryState != BATTERY_EMERGENCY) return;

  if (!behaviourStarted) return;

  // Battery Full is a startup-only, voltage-based indication (not TP4056
  // charge-complete detection). Require the voltage to remain >= 4.15 V.
  if (!fullBatteryChecked && batteryState == BATTERY_NORMAL) {
    if (filteredBatteryVoltage >= 4.15f) {
      if (fullBatteryVoltageSince == 0) fullBatteryVoltageSince = now;
      if (static_cast<uint32_t>(now - fullBatteryVoltageSince) >= BATTERY_FULL_CONFIRM_MS) {
        display.beginBatteryNotification(BATTERY_FULL, now, BATTERY_FULL_DISPLAY_MS);
        fullBatteryChecked = true;
      }
    } else {
      fullBatteryVoltageSince = 0;
      // Only assess the full indication during the initial startup window.
      if (static_cast<uint32_t>(now - lastBatterySampleAt) > 0) {
        // The flag is finalized below after the first startup assessment period.
      }
    }
    if (static_cast<uint32_t>(now - behaviourStartedAt) >= 10000UL) fullBatteryChecked = true;
  }

  if (filteredBatteryVoltage <= BATTERY_EMERGENCY_V) {
    if (emergencyLowSince == 0) emergencyLowSince = now;
    if (!emergencyWarningStarted &&
        static_cast<uint32_t>(now - emergencyLowSince) >= BATTERY_EMERGENCY_CONFIRM_MS) {
      batteryState = BATTERY_EMERGENCY;
      display.beginBatteryNotification(BATTERY_1, now, BATTERY_EMERGENCY_DISPLAY_MS);
      emergencyWarningStarted = true;
      emergencyWarningStartedAt = now;
      Serial.println(F("BATTERY EMERGENCY: final warning; entering indefinite deep sleep."));
    }
  } else {
    emergencyLowSince = 0;
  }

  if (batteryState == BATTERY_EMERGENCY) {
    if (emergencyWarningStarted &&
        static_cast<uint32_t>(now - emergencyWarningStartedAt) >= BATTERY_EMERGENCY_DISPLAY_MS) {
      Serial.println(F("Battery emergency shutdown: ESP8266 deep sleep (manual power cycle required)."));
      Serial.flush();
      ESP.deepSleep(0, WAKE_RF_DISABLED);
      while (true) delay(1000);
    }
    return;
  }

  if (batteryState == BATTERY_CRITICAL) {
    if (filteredBatteryVoltage >= BATTERY_CRITICAL_RECOVERY_V) {
      batteryState = BATTERY_LOW;
      Serial.println(F("Battery recovered from CRITICAL to LOW."));
    } else if (static_cast<uint32_t>(now - lastCriticalReminderAt) >= BATTERY_CRITICAL_REPEAT_MS) {
      display.beginBatteryNotification(BATTERY_1, now, BATTERY_CRITICAL_DISPLAY_MS);
      lastCriticalReminderAt = now;
    }
  }

  if (batteryState == BATTERY_LOW && filteredBatteryVoltage >= BATTERY_LOW_RECOVERY_V) {
    batteryState = BATTERY_NORMAL;
    lowBatteryNotified = false;
    Serial.println(F("Battery recovered to NORMAL."));
  }

  if (batteryState == BATTERY_NORMAL && filteredBatteryVoltage <= BATTERY_CRITICAL_V) {
    batteryState = BATTERY_CRITICAL;
    display.beginBatteryNotification(BATTERY_1, now, BATTERY_CRITICAL_DISPLAY_MS);
    lastCriticalReminderAt = now;
    Serial.println(F("Battery state: CRITICAL."));
  } else if (batteryState == BATTERY_NORMAL && filteredBatteryVoltage <= BATTERY_LOW_V) {
    batteryState = BATTERY_LOW;
    if (!lowBatteryNotified) {
      display.beginBatteryNotification(BATTERY_2, now, BATTERY_LOW_DISPLAY_MS);
      lowBatteryNotified = true;
    }
    Serial.println(F("Battery state: LOW."));
  } else if (batteryState == BATTERY_LOW && filteredBatteryVoltage <= BATTERY_CRITICAL_V) {
    batteryState = BATTERY_CRITICAL;
    display.beginBatteryNotification(BATTERY_1, now, BATTERY_CRITICAL_DISPLAY_MS);
    lastCriticalReminderAt = now;
    Serial.println(F("Battery state: CRITICAL."));
  }
}

void setup() {
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();
  delay(1);
  Serial.begin(SERIAL_BAUD);
  display.begin();
  inputManager.begin();
  randomSeed(analogRead(A0));
  startup.begin(millis());

  Serial.println(F("Cubo Bot - ADXL345 knockout/recovery firmware ready"));
  Serial.println(F("Commands: t=touch/wake, l=left wink, r=right wink"));
  Serial.println(F("OLED preview (awake only): k=knocked out, 1=recovery 1, 2=recovery 2, h=happy"));
  Serial.println(F("Awake idle: 30s | Blink interval: 4-7s"));
  Serial.println(F("Sleep auto-wake: 40s | Post-wake grace: 10s"));
  Serial.println(F("Battery ADC monitoring enabled; nominal scale factor = 6.5."));
  Serial.println(F("Verify estimated battery voltage against a multimeter before relying on thresholds."));
  if (inputManager.accelerometerReady()) {
    Serial.println(F("ADXL345 displacement detection: ENABLED"));
  } else {
    Serial.println(F("ADXL345 displacement detection: DISABLED"));
  }
}

void loop() {
  const uint32_t now = millis();
  updateBatterySampling(now);

  // Startup owns the OLED until its one-shot boot sequence finishes.
  if (!behaviourStarted) {
    if (startup.update(now)) {
      behaviour.begin(now);
      behaviourStarted = true;
      behaviourStartedAt = now;
    }
    updateBatteryMonitor(now);
    return;
  }

  InputEvent event;
  while (inputManager.poll(event)) behaviour.handleEvent(event, now);
  behaviour.update(now);
  animation.update(now);

  updateBatteryMonitor(now);
  display.updateBatteryNotification(now);
}
