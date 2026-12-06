#include "led/effects/Effects.h"

#include <cstring>

NoiseEffect::NoiseEffect(CRGBPalette16 palette, bool colorLoop)
    : palette_(palette), colorLoop_(colorLoop) {
  reset();
}

void NoiseEffect::reset() {
  memset(noise_, 0, sizeof(noise_));
  x_ = 0;
  y_ = 0;
  z_ = 0;
  ihue_ = 0;
}

void NoiseEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;

  const uint8_t width = matrix.width();
  const uint8_t height = matrix.height();
  const uint8_t maxDim = width > height ? width : height;

  // Скорость: больше = быстрее. Внутренний шаг шума 1..40.
  const uint8_t step = (uint8_t)(1 + (uint16_t)params.speed * 39 / 255);
  uint8_t dataSmoothing = 0;
  if (step < 50) {
    dataSmoothing = (uint8_t)(200 - step * 4);
  }

  for (uint8_t i = 0; i < maxDim; ++i) {
    const uint16_t ioffset = (uint16_t)params.scale * i;
    for (uint8_t j = 0; j < maxDim; ++j) {
      const uint16_t joffset = (uint16_t)params.scale * j;
      uint8_t value = inoise8(x_ + ioffset, y_ + joffset, z_);
      value = qsub8(value, 16);
      value = qadd8(value, scale8(value, 39));
      if (dataSmoothing) {
        const uint8_t oldValue = noise_[i][j];
        const uint8_t newValue =
            scale8(oldValue, dataSmoothing) + scale8(value, (uint8_t)(256 - dataSmoothing));
        value = newValue;
      }
      noise_[i][j] = value;
    }
  }

  z_ += step;
  x_ += step / 8;
  y_ -= step / 16;

  for (uint8_t i = 0; i < width; ++i) {
    for (uint8_t j = 0; j < height; ++j) {
      uint8_t index = noise_[j][i];
      uint8_t brightness = noise_[i][j];
      if (colorLoop_) index += ihue_;
      if (brightness > 127) {
        brightness = 255;
      } else {
        brightness = dim8_raw((uint8_t)(brightness * 2));
      }
      matrix.drawPixel(i, j, ColorFromPalette(palette_, index, brightness));
    }
  }
  ihue_ += 1;
}
