#pragma once

#include <Arduino.h>

#include "led/LedMatrix.h"

class TextOverlay {
 public:
  void show(const char* text, uint32_t now);
  bool active() const { return active_; }
  // true — оверлей изменился с последнего render() (нужен перерендер).
  bool needsRedraw() const { return redraw_; }
  bool tick(uint32_t now, uint8_t matrixWidth);
  void render(LedMatrix& matrix);
  void stop() { active_ = false; }

 private:
  char text_[32] = {0};
  uint16_t offset_ = 0;
  uint32_t lastStep_ = 0;
  bool active_ = false;
  bool redraw_ = false;
};
