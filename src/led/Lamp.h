#pragma once

#include <Arduino.h>

#include "Config.h"
#include "led/Effect.h"
#include "led/TextOverlay.h"

class Settings;

class Lamp {
 public:
  void begin(Settings& settings, LedMatrix& matrix);
  void tick(uint32_t now);

  void setPower(bool on);
  void togglePower();
  void setEffect(uint8_t index);
  void nextEffect();
  void prevEffect();
  bool setEffectByName(const char* name);
  void setBrightness(uint8_t value);
  void setSpeed(uint8_t value);
  void setScale(uint8_t value);
  void setColor(uint8_t r, uint8_t g, uint8_t b);
  void setCurrentLimit(uint16_t milliamps);
  void showIpOverlay(const char* text);
  void startMatrixTest(uint32_t duration = cfg::kMatrixTestMs);
  void onMatrixChanged();

  bool isOn() const { return on_; }
  uint8_t effect() const;
  const char* effectId() const;
  const char* effectName() const;
  EffectParams params() const { return params_; }
  CRGB color() const { return params_.color; }
  uint8_t brightness() const;
  uint16_t currentLimit() const;
  uint8_t effectCount() const;

 private:
  Settings* settings_ = nullptr;
  LedMatrix* matrix_ = nullptr;
  Effect* effect_ = nullptr;
  EffectParams params_{};
  TextOverlay overlay_;
  bool on_ = false;
  bool fading_ = false;
  uint8_t fadeFrom_ = 0;
  uint8_t fadeTo_ = 0;
  uint32_t fadeStart_ = 0;
  uint32_t fadeDuration_ = 0;
  uint32_t lastFrame_ = 0;
  uint32_t testUntil_ = 0;
  int8_t solidIndex_ = -1;

  void applySettingsForEffect(uint8_t index);
  void startFade(uint8_t from, uint8_t to, uint32_t now, uint32_t duration);
  void updateFade(uint32_t now);
  void restoreBrightness();
  void drawTestPattern();
};
