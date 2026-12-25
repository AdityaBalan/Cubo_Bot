#include "StartupAnimation.h"
#include "StartupBitmaps.h"

namespace {
constexpr uint32_t BOOT_HOLD_MS = 1500;
constexpr uint32_t GLITCH_DURATION_MS = 1000;
constexpr uint32_t GLITCH_FRAME_MS = 75;
constexpr uint32_t ONLINE_CHAR_INTERVAL_MS = 140;
constexpr uint32_t ONLINE_LINE_PAUSE_MS = 300;
constexpr uint32_t ONLINE_HOLD_MS = 1800;
constexpr uint8_t ONLINE_CHARACTER_COUNT = 15;
}

StartupAnimation::StartupAnimation(Display& d)
  : display(d), scene(Scene::COMPLETE), sceneStartedAt(0),
    lastGlitchAt(0), glitchFrame(0), onlineCharacters(0), onlineLineShown(false) {}

void StartupAnimation::begin(uint32_t now) {
  scene = Scene::BOOT;
  sceneStartedAt = now;
  lastGlitchAt = now;
  glitchFrame = 0;
  display.showStartupBitmap(BOOT_SCREEN_BITMAP);
}

bool StartupAnimation::update(uint32_t now) {
  switch (scene) {
    case Scene::BOOT:
      if (static_cast<uint32_t>(now - sceneStartedAt) >= BOOT_HOLD_MS)
        enter(Scene::GLITCH, now);
      break;

    case Scene::GLITCH:
      if (static_cast<uint32_t>(now - lastGlitchAt) >= GLITCH_FRAME_MS) {
        lastGlitchAt = now;
        renderGlitch();
      }
      if (static_cast<uint32_t>(now - sceneStartedAt) >= GLITCH_DURATION_MS)
        enter(Scene::ONLINE, now);
      break;

    case Scene::ONLINE: {
      const uint32_t elapsed = now - sceneStartedAt;
      const uint32_t titleDuration = ONLINE_CHARACTER_COUNT * ONLINE_CHAR_INTERVAL_MS;
      uint8_t targetCharacters = elapsed / ONLINE_CHAR_INTERVAL_MS;
      if (targetCharacters > ONLINE_CHARACTER_COUNT) targetCharacters = ONLINE_CHARACTER_COUNT;
      const bool revealOnline = elapsed >= titleDuration + ONLINE_LINE_PAUSE_MS;
      if (targetCharacters != onlineCharacters || revealOnline != onlineLineShown) {
        onlineCharacters = targetCharacters;
        onlineLineShown = revealOnline;
        display.showStartupOnlineProgress(ONLINE_SCREEN_BITMAP, onlineCharacters, onlineLineShown);
      }
      if (revealOnline && elapsed >= titleDuration + ONLINE_LINE_PAUSE_MS + ONLINE_HOLD_MS)
        enter(Scene::COMPLETE, now);
      break;
    }

    case Scene::COMPLETE:
      return true;
  }
  return scene == Scene::COMPLETE;
}

bool StartupAnimation::isComplete() const {
  return scene == Scene::COMPLETE;
}

void StartupAnimation::enter(Scene next, uint32_t now) {
  scene = next;
  sceneStartedAt = now;
  lastGlitchAt = now;

  if (scene == Scene::GLITCH) {
    glitchFrame = 0;
    renderGlitch();
  } else if (scene == Scene::ONLINE) {
    onlineCharacters = 0;
    onlineLineShown = false;
    display.showStartupOnlineProgress(ONLINE_SCREEN_BITMAP, 0, false);
  }
}

void StartupAnimation::renderGlitch() {
  display.showStartupGlitch(BOOT_SCREEN_BITMAP, glitchFrame % 3);
  ++glitchFrame;
}
