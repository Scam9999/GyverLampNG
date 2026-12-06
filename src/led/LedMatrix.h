#pragma once

#include <FastLED.h>

#include "Config.h"

class LedMatrix {
 public:
  void begin();
  void applyConfig(uint8_t width, uint8_t height, uint8_t type, uint8_t angle,
                   uint8_t direction);

  void show();
  void clear();
  void fill(const CRGB& color);
  void drawPixel(uint8_t x, uint8_t y, const CRGB& color);
  CRGB getPixel(uint8_t x, uint8_t y) const;
  void fade(uint8_t step);
  void setBrightness(uint8_t value);
  uint8_t brightness() const;
  void setPowerLimit(uint16_t milliamps);
  // Пометить буфер изменённым для show() при прямой записи через at().
  void markDirty() { dirty_ = true; }

  uint8_t width() const { return width_; }
  uint8_t height() const { return height_; }
  uint16_t count() const { return (uint16_t)width_ * height_; }
  uint8_t type() const { return type_; }
  uint8_t angle() const { return angle_; }
  uint8_t direction() const { return direction_; }

  CRGB& at(uint16_t index) { return leds_[index]; }
  uint16_t index(uint8_t x, uint8_t y) const {
    return order_[(uint16_t)y * width_ + x];
  }

 private:
  CRGB leds_[cfg::kMaxLeds];
  // Предвычисленный маппинг (x, y) -> физический номер LED.
  // Строится в begin()/applyConfig(), чтобы эффекты не пересчитывали его каждый кадр.
  uint16_t order_[cfg::kMaxLeds] = {0};
  // Контроллер FastLED: его длина равна числу активных LED, а не kMaxLeds,
  // чтобы show() не тратил время на неиспользуемые пиксели.
  CLEDController* controller_ = nullptr;
  uint8_t width_ = cfg::kDefaultWidth;
  uint8_t height_ = cfg::kDefaultHeight;
  uint8_t type_ = cfg::kDefaultMatrixType;
  uint8_t angle_ = cfg::kDefaultMatrixAngle;
  uint8_t direction_ = cfg::kDefaultMatrixDirection;
  // true — буфер/яркость менялись с последнего show().
  bool dirty_ = true;

  void buildOrder();
};
