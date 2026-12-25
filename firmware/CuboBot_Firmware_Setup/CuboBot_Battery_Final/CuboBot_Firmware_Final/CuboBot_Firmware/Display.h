#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "Expressions.h"

class Display {
public:
  Display();
  void begin();
  void show(Expression expression);
  void clear();
  void beginBatteryNotification(const uint8_t* bitmap, uint32_t now, uint32_t durationMs);
  void updateBatteryNotification(uint32_t now);
  void showStartupBitmap(const uint8_t* bitmap);
  void showStartupOnlineProgress(const uint8_t* bitmap, uint8_t charactersRevealed, bool showOnline);
  void showStartupGlitch(const uint8_t* bitmap, uint8_t mode);
private:
  U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;
  Expression lastExpression;
  bool batteryReminderActive;
  uint32_t batteryReminderStartedAt;
  uint32_t batteryReminderDuration;
  const uint8_t* batteryReminderBitmap;
};
