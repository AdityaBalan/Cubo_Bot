#include "Display.h"
#include "BatteryBitmaps.h"
Display::Display() : u8g2(U8G2_R0, U8X8_PIN_NONE), lastExpression(Expression::HAPPY), batteryReminderActive(false), batteryReminderStartedAt(0), batteryReminderDuration(0), batteryReminderBitmap(nullptr) {}
void Display::begin() { u8g2.begin(); clear(); }
void Display::show(Expression expression) {
  lastExpression = expression;
  if (batteryReminderActive) return;
  const ExpressionAsset& asset = getExpressionAsset(expression);
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, asset.width, asset.height, asset.bitmap);
  u8g2.sendBuffer();
}
void Display::clear() { u8g2.clearBuffer(); u8g2.sendBuffer(); }

void Display::beginBatteryNotification(const uint8_t* bitmap, uint32_t now, uint32_t durationMs) {
  if (bitmap == nullptr) return;
  batteryReminderActive = true;
  batteryReminderStartedAt = now;
  batteryReminderDuration = durationMs;
  batteryReminderBitmap = bitmap;
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, batteryReminderBitmap);
  u8g2.sendBuffer();
}

void Display::updateBatteryNotification(uint32_t now) {
  if (!batteryReminderActive) return;
  const uint32_t elapsed = static_cast<uint32_t>(now - batteryReminderStartedAt);
  if (elapsed >= batteryReminderDuration) {
    batteryReminderActive = false;
    batteryReminderBitmap = nullptr;
    // Restore the latest expression selected by the state machine.
    const ExpressionAsset& asset = getExpressionAsset(lastExpression);
    u8g2.clearBuffer();
    u8g2.drawXBMP(0, 0, asset.width, asset.height, asset.bitmap);
    u8g2.sendBuffer();
  }
}

void Display::showStartupBitmap(const uint8_t* bitmap) {
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, bitmap);
  u8g2.sendBuffer();
}

void Display::showStartupOnlineProgress(const uint8_t* bitmap, uint8_t charactersRevealed, bool showOnline) {
  // Draw the exact supplied frame first. Only the glyph pixels are masked;
  // the surrounding frame/border is never covered by the reveal masks.
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, bitmap);
  u8g2.setDrawColor(0);

  // Tight glyph-only masks. These coordinates deliberately exclude the
  // vertical frame strokes at x=1 and x=126 and all decorative linework.
  u8g2.drawBox(20, 21, 89, 4);  // EXPERIMENT 626: glyph rows only
  u8g2.drawBox(27, 32, 75, 9);  // ONLINE: mask full text span, not just centre

  // Right edge of each successive character in "EXPERIMENT 626:".
  // The colon is included as the fifteenth reveal step.
  static const uint8_t revealEdges[] PROGMEM = {
    26, 33, 39, 45, 51, 55, 62, 68, 75, 80,
    89, 95, 101, 107, 113
  };
  constexpr uint8_t CHARACTER_COUNT = sizeof(revealEdges) / sizeof(revealEdges[0]);
  if (charactersRevealed > CHARACTER_COUNT) charactersRevealed = CHARACTER_COUNT;

  // Restore only original foreground pixels from left to right. This retains
  // the bitmap's exact font and prevents partial glyph fragments at the ends.
  if (charactersRevealed > 0) {
    const uint8_t rightEdge = pgm_read_byte(&revealEdges[charactersRevealed - 1]);
    u8g2.setDrawColor(1);
    for (uint8_t y = 21; y <= 24; ++y) {
      for (uint8_t x = 20; x <= rightEdge; ++x) {
        const uint16_t byteIndex = static_cast<uint16_t>(y) * 16 + (x >> 3);
        const uint8_t bits = pgm_read_byte(bitmap + byteIndex);
        if (bits & (1U << (x & 7))) u8g2.drawPixel(x, y);
      }
    }
  }

  // ONLINE is restored in one operation only after the title and colon finish.
  if (showOnline) {
    u8g2.setDrawColor(1);
    for (uint8_t y = 32; y <= 40; ++y) {
      for (uint8_t x = 28; x <= 100; ++x) {
        const uint16_t byteIndex = static_cast<uint16_t>(y) * 16 + (x >> 3);
        const uint8_t bits = pgm_read_byte(bitmap + byteIndex);
        if (bits & (1U << (x & 7))) u8g2.drawPixel(x, y);
      }
    }
  }

  u8g2.setDrawColor(1);
  u8g2.sendBuffer();
}

void Display::showStartupGlitch(const uint8_t* bitmap, uint8_t mode) {
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, bitmap);

  // Deliberate horizontal sync failures / static bursts.
  if (mode == 0) {
    for (uint8_t i = 0; i < 5; ++i) {
      uint8_t y = random(4, 60);
      u8g2.setDrawColor(0);
      u8g2.drawBox(0, y, 128, random(1, 4));
      u8g2.setDrawColor(1);
      u8g2.drawBox(random(0, 96), y, random(12, 33), 1);
    }
  } else if (mode == 1) {
    for (uint8_t i = 0; i < 9; ++i) {
      uint8_t y = random(5, 59);
      u8g2.setDrawColor(0);
      u8g2.drawBox(0, y, 128, random(1, 3));
    }
    u8g2.setDrawColor(1);
    for (uint8_t i = 0; i < 18; ++i)
      u8g2.drawPixel(random(0, 128), random(0, 64));
  } else {
    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 0, 128, 64);
    u8g2.setDrawColor(1);
    for (uint8_t i = 0; i < 28; ++i) {
      uint8_t y = random(0, 64);
      u8g2.drawBox(random(0, 112), y, random(4, 17), 1);
    }
  }
  u8g2.setDrawColor(1);
  u8g2.sendBuffer();
}
