#pragma once
#include <Arduino.h>
#include "Display.h"

class StartupAnimation {
public:
  explicit StartupAnimation(Display& display);
  void begin(uint32_t now);
  bool update(uint32_t now); // true once startup has completed
  bool isComplete() const;

private:
  enum class Scene : uint8_t { BOOT, GLITCH, ONLINE, COMPLETE };
  uint8_t onlineCharacters;
  bool onlineLineShown;
  Display& display;
  Scene scene;
  uint32_t sceneStartedAt;
  uint32_t lastGlitchAt;
  uint8_t glitchFrame;

  void enter(Scene next, uint32_t now);
  void renderGlitch();
};
