#include "led/effects/Effects.h"

void RainbowVerticalEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;
  hue_ += 2;
  for (uint8_t y = 0; y < matrix.height(); ++y) {
    const CHSV color((uint8_t)(hue_ + y * params.scale), 255, 255);
    for (uint8_t x = 0; x < matrix.width(); ++x) {
      matrix.drawPixel(x, y, color);
    }
  }
}

void RainbowHorizontalEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;
  hue_ += 2;
  for (uint8_t x = 0; x < matrix.width(); ++x) {
    const CHSV color((uint8_t)(hue_ + x * params.scale), 255, 255);
    for (uint8_t y = 0; y < matrix.height(); ++y) {
      matrix.drawPixel(x, y, color);
    }
  }
}

void ColorChangeEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)params;
  (void)now;
  hue_ += 1;
  matrix.fill(ColorFromPalette(RainbowColors_p, hue_));
}

void SolidEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;
  matrix.fill(params.color);
}
