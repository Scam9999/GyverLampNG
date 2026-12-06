#include "led/LedMatrix.h"

void LedMatrix::begin() {
  // Резервируем максимальную ленту: активная часть задаётся runtime-конфигом.
  controller_ = &FastLED.addLeds<WS2812B, cfg::kLedPin, GRB>(leds_, cfg::kMaxLeds);
  buildOrder();
  // В FastLED отдаём только активные LED: кадр короче и меньше страдает от Wi-Fi.
  controller_->setLeds(leds_, count());
  FastLED.setBrightness(0);
  clear();
  show();
}

void LedMatrix::applyConfig(uint8_t width, uint8_t height, uint8_t type, uint8_t angle,
                            uint8_t direction) {
  if (width < 1 || width > cfg::kMaxWidth || height < 1 || height > cfg::kMaxHeight) return;
  if ((uint16_t)width * height > cfg::kMaxLeds) return;
  if (type > 1 || angle > 3 || direction > 3) return;

  width_ = width;
  height_ = height;
  type_ = type;
  angle_ = angle;
  direction_ = direction;
  buildOrder();
  // Длина контроллера должна соответствовать новой матрице.
  if (controller_) controller_->setLeds(leds_, count());
  clear();
  show();
}

void LedMatrix::show() {
  if (!dirty_) return;
  FastLED.show();
  dirty_ = false;
}

void LedMatrix::clear() {
  fill_solid(leds_, cfg::kMaxLeds, CRGB::Black);
  dirty_ = true;
}

void LedMatrix::fill(const CRGB& color) {
  fill_solid(leds_, count(), color);
  dirty_ = true;
}

void LedMatrix::drawPixel(uint8_t x, uint8_t y, const CRGB& color) {
  if (x >= width_ || y >= height_) return;
  leds_[index(x, y)] = color;
  dirty_ = true;
}

CRGB LedMatrix::getPixel(uint8_t x, uint8_t y) const {
  if (x >= width_ || y >= height_) return CRGB::Black;
  return leds_[index(x, y)];
}

void LedMatrix::fade(uint8_t step) {
  bool changed = false;
  for (uint16_t i = 0; i < count(); ++i) {
    CRGB& p = leds_[i];
    if (p.r >= 30 || p.g >= 30 || p.b >= 30) {
      p.fadeToBlackBy(step);
      changed = true;
    } else if (p.r || p.g || p.b) {
      p = CRGB::Black;
      changed = true;
    }
  }
  if (changed) dirty_ = true;
}

void LedMatrix::setBrightness(uint8_t value) {
  if (value == FastLED.getBrightness()) return;
  FastLED.setBrightness(value);
  dirty_ = true;
}

uint8_t LedMatrix::brightness() const {
  return FastLED.getBrightness();
}

void LedMatrix::setPowerLimit(uint16_t milliamps) {
  if (milliamps == 0) {
    FastLED.setMaxPowerInMilliWatts(0xFFFFFFFFUL);
  } else {
    FastLED.setMaxPowerInVoltsAndMilliamps(5, milliamps);
  }
  dirty_ = true;
}

void LedMatrix::buildOrder() {
  // Логические координаты: (0,0) — левый верхний угол, x вправо, y вниз.
  // angle — угол подключения ленты: 0 левый нижний, 1 левый верхний,
  //         2 правый верхний, 3 правый нижний.
  // direction — направление ленты: 0 вправо, 1 вверх, 2 влево, 3 вниз.
  //
  // Физически возможны 8 пар (лента выходит из угла вдоль ребра), они дают
  // все 8 ориентаций группы D4 (повороты/отражения). Остальные 8 пар
  // трактуем так же: direction задаёт ось ленты (1/3 — вертикальная, значит
  // оси меняются местами), angle — отражения по этой оси. Так каждая из 16
  // комбинаций даёт осмысленный трансформ, а не случайный identity.
  const bool swap = (direction_ == 1 || direction_ == 3);
  const bool angleFlipX = (angle_ & 0x02) != 0;                        // углы 2, 3
  const bool angleFlipY = ((angle_ & 0x01) != 0) != ((angle_ & 0x02) != 0);  // углы 1, 2
  const bool flipX = swap ? angleFlipY : angleFlipX;
  const bool flipY = swap ? angleFlipX : angleFlipY;

  // rows/rowLen — размеры сетки после возможной транспозиции.
  const uint8_t rows = swap ? width_ : height_;
  const uint8_t rowLen = swap ? height_ : width_;

  for (uint8_t y = 0; y < height_; ++y) {
    for (uint8_t x = 0; x < width_; ++x) {
      uint8_t tx = swap ? y : x;
      uint8_t ty = swap ? x : y;
      if (flipX) tx = (uint8_t)(rowLen - tx - 1);
      if (flipY) ty = (uint8_t)(rows - ty - 1);

      // Зигзаг: нечётные ряды идут в обратную сторону. Параллельная лента —
      // всегда прямой проход (аналог MATRIX_TYPE из старого utility.ino).
      const uint16_t led = (type_ == 0 && (ty & 0x01))
                               ? (uint16_t)ty * rowLen + rowLen - tx - 1
                               : (uint16_t)ty * rowLen + tx;
      order_[(uint16_t)y * width_ + x] = led;
    }
  }
}
