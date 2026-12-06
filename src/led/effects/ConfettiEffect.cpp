#include "led/effects/Effects.h"

void ConfettiEffect::update(LedMatrix& matrix, const EffectParams& params, uint32_t now) {
  (void)now;
  for (uint8_t i = 0; i < params.scale; ++i) {
    uint8_t x = random8(matrix.width());
    uint8_t y = random8(matrix.height());
    if (matrix.getPixel(x, y) == CRGB::Black) {
      matrix.drawPixel(x, y, CHSV(random8(), 255, 255));
    }
  }
  matrix.fade(70);
}
