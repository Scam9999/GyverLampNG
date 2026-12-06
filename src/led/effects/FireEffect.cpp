#include "led/effects/Effects.h"

#include <cstring>

namespace {

const uint8_t kValueMask[8][16] PROGMEM = {
  {32 , 0  , 0  , 0  , 0  , 0  , 0  , 32 , 32 , 0  , 0  , 0  , 0  , 0  , 0  , 32 },
  {64 , 0  , 0  , 0  , 0  , 0  , 0  , 64 , 64 , 0  , 0  , 0  , 0  , 0  , 0  , 64 },
  {96 , 32 , 0  , 0  , 0  , 0  , 32 , 96 , 96 , 32 , 0  , 0  , 0  , 0  , 32 , 96 },
  {128, 64 , 32 , 0  , 0  , 32 , 64 , 128, 128, 64 , 32 , 0  , 0  , 32 , 64 , 128},
  {160, 96 , 64 , 32 , 32 , 64 , 96 , 160, 160, 96 , 64 , 32 , 32 , 64 , 96 , 160},
  {192, 128, 96 , 64 , 64 , 96 , 128, 192, 192, 128, 96 , 64 , 64 , 96 , 128, 192},
  {255, 160, 128, 96 , 96 , 128, 160, 255, 255, 160, 128, 96 , 96 , 128, 160, 255},
  {255, 192, 160, 128, 128, 160, 192, 255, 255, 192, 160, 128, 128, 160, 192, 255}
};

const uint8_t kHueMask[8][16] PROGMEM = {
  {1 , 11, 19, 25, 25, 22, 11, 1 , 1 , 11, 19, 25, 25, 22, 11, 1 },
  {1 , 8 , 13, 19, 25, 19, 8 , 1 , 1 , 8 , 13, 19, 25, 19, 8 , 1 },
  {1 , 8 , 13, 16, 19, 16, 8 , 1 , 1 , 8 , 13, 16, 19, 16, 8 , 1 },
  {1 , 5 , 11, 13, 13, 13, 5 , 1 , 1 , 5 , 11, 13, 13, 13, 5 , 1 },
  {1 , 5 , 11, 11, 11, 11, 5 , 1 , 1 , 5 , 11, 11, 11, 11, 5 , 1 },
  {0 , 1 , 5 , 8 , 8 , 5 , 1 , 0 , 0 , 1 , 5 , 8 , 8 , 5 , 1 , 0 },
  {0 , 0 , 1 , 5 , 5 , 1 , 0 , 0 , 0 , 0 , 1 , 5 , 5 , 1 , 0 , 0 },
  {0 , 0 , 0 , 1 , 1 , 0 , 0 , 0 , 0 , 0 , 0 , 1 , 1 , 0 , 0 , 0 }
};

}  // namespace

void FireEffect::reset() {
  memset(map_, 0, sizeof(map_));
  pcnt_ = 0;
  generateLine(cfg::kMaxWidth);
}

void FireEffect::generateLine(uint8_t width) {
  for (uint8_t x = 0; x < width; ++x) {
    line_[x] = (uint8_t)random(64, 255);
  }
}

void FireEffect::shiftUp(uint8_t width) {
  for (uint8_t y = 7; y > 0; --y) {
    for (uint8_t x = 0; x < width; ++x) {
      map_[y][x] = map_[y - 1][x];
    }
  }
  for (uint8_t x = 0; x < width; ++x) {
    map_[0][x] = line_[x];
  }
}

void FireEffect::drawFrame(LedMatrix& matrix, const EffectParams& params) {
  const uint8_t width = matrix.width();
  const uint8_t height = matrix.height();

  for (uint8_t y = 0; y < 8; ++y) {
    for (uint8_t x = 0; x < width; ++x) {
      const uint8_t prev = (y == 0) ? line_[x] : map_[y - 1][x];
      int nextv = ((100 - pcnt_) * map_[y][x] + pcnt_ * prev) / 100;
      nextv -= pgm_read_byte(&kValueMask[y][x]);
      if (nextv < 0) nextv = 0;
      const uint8_t hue = (uint8_t)(params.scale * 2.5f + pgm_read_byte(&kHueMask[y][x]));
      matrix.drawPixel(x, y, CHSV(hue, 255, (uint8_t)nextv));
    }
  }

  for (uint8_t y = 8; y < height; ++y) {
    for (uint8_t x = 0; x < width; ++x) {
      const CRGB above = matrix.getPixel(x, y - 1);
      if (y == 8) {
        if (random8(20) == 0 && above != CRGB::Black) {
          matrix.drawPixel(x, y, above);
        } else {
          matrix.drawPixel(x, y, CRGB::Black);
        }
      } else {
        matrix.drawPixel(x, y, above);
      }
    }
  }
}

void FireEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;
  const uint8_t width = matrix.width();
  if (pcnt_ >= 100) {
    shiftUp(width);
    generateLine(width);
    pcnt_ = 0;
  }
  drawFrame(matrix, params);
  pcnt_ += 30;
}
