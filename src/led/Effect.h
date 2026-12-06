#pragma once

#include <Arduino.h>
#include <FastLED.h>

#include "led/LedMatrix.h"

struct EffectParams {
  uint8_t speed;
  uint8_t scale;
  CRGB color;
};

class Effect {
 public:
  virtual ~Effect() = default;

  virtual const char* id() const = 0;
  virtual const char* name() const = 0;

  virtual void reset() {}
  virtual uint16_t frameInterval(const EffectParams& params) const {
    // Скорость: больше = быстрее. 255 -> ~5 мс, 0 -> 255 мс.
    const uint16_t interval = (uint16_t)(255 - params.speed);
    return interval < 5 ? 5 : interval;
  }
  virtual void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) = 0;
  virtual bool usesColor() const { return false; }
};
