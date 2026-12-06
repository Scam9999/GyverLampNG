#include "led/Lamp.h"

#include "core/Settings.h"
#include "led/EffectRegistry.h"

void Lamp::begin(Settings& settings, LedMatrix& matrix) {
  settings_ = &settings;
  matrix_ = &matrix;

  matrix_->setPowerLimit(settings_->data.currentLimit);
  matrix_->setBrightness(0);
  solidIndex_ = EffectRegistry::findById("solid");

  uint8_t index = settings_->data.effect;
  if (index >= EffectRegistry::count()) index = 0;
  applySettingsForEffect(index);

  on_ = settings_->data.power != 0;
  lastFrame_ = millis();
  if (on_) {
    startFade(0, settings_->data.brightness[index], lastFrame_, cfg::kPowerFadeMs);
  } else {
    matrix_->setBrightness(0);
    matrix_->clear();
    matrix_->show();
  }
}

void Lamp::applySettingsForEffect(uint8_t index) {
  settings_->data.effect = index;
  effect_ = EffectRegistry::at(index);
  params_.speed = settings_->data.speed[index];
  params_.scale = settings_->data.scale[index];
  params_.color = CRGB(settings_->data.colorR, settings_->data.colorG, settings_->data.colorB);
  effect_->reset();
  matrix_->clear();
  lastFrame_ = millis();
}

void Lamp::setPower(bool on) {
  if (on == on_ && !fading_) return;
  const uint32_t now = millis();
  on_ = on;
  settings_->data.power = on ? 1 : 0;
  settings_->markDirty(now);

  if (on_) {
    effect_->reset();
    matrix_->clear();
    lastFrame_ = now;
    startFade(matrix_->brightness(), settings_->data.brightness[settings_->data.effect], now,
              cfg::kPowerFadeMs);
  } else {
    startFade(matrix_->brightness(), 0, now, cfg::kPowerFadeMs);
  }
}

void Lamp::togglePower() {
  setPower(!on_);
}

void Lamp::setEffect(uint8_t index) {
  const uint8_t count = EffectRegistry::count();
  if (count == 0) return;
  if (index >= count) index = 0;
  if (settings_ && index == settings_->data.effect && effect_ != nullptr) return;

  settings_->data.effect = index;
  settings_->markDirty(millis());
  applySettingsForEffect(index);
  if (on_) {
    if (fading_) {
      fadeTo_ = settings_->data.brightness[index];
    } else {
      matrix_->setBrightness(settings_->data.brightness[index]);
    }
  }
  matrix_->show();
}

void Lamp::nextEffect() {
  const uint8_t count = EffectRegistry::count();
  if (count == 0) return;
  setEffect((uint8_t)((settings_->data.effect + 1) % count));
}

void Lamp::prevEffect() {
  const uint8_t count = EffectRegistry::count();
  if (count == 0) return;
  setEffect((uint8_t)((settings_->data.effect + count - 1) % count));
}

bool Lamp::setEffectByName(const char* name) {
  int8_t index = EffectRegistry::findByName(name);
  if (index < 0) return false;
  setEffect((uint8_t)index);
  return true;
}

void Lamp::setBrightness(uint8_t value) {
  if (value < 1) value = 1;
  settings_->data.brightness[settings_->data.effect] = value;
  settings_->markDirty(millis());
  if (on_) {
    if (fading_) {
      fadeTo_ = value;
    } else {
      matrix_->setBrightness(value);
      matrix_->show();
    }
  }
}

void Lamp::setSpeed(uint8_t value) {
  settings_->data.speed[settings_->data.effect] = value;
  params_.speed = value;
  settings_->markDirty(millis());
}

void Lamp::setScale(uint8_t value) {
  if (value > 100) value = 100;
  settings_->data.scale[settings_->data.effect] = value;
  params_.scale = value;
  settings_->markDirty(millis());
}

void Lamp::setColor(uint8_t r, uint8_t g, uint8_t b) {
  settings_->data.colorR = r;
  settings_->data.colorG = g;
  settings_->data.colorB = b;
  settings_->markDirty(millis());

  if (solidIndex_ >= 0 && settings_->data.effect != (uint8_t)solidIndex_) {
    setEffect((uint8_t)solidIndex_);
  }
  params_.color = CRGB(r, g, b);
  if (on_) {
    matrix_->fill(params_.color);
    matrix_->show();
  }
}

void Lamp::setCurrentLimit(uint16_t milliamps) {
  if (milliamps > cfg::kMaxCurrentLimit) milliamps = cfg::kMaxCurrentLimit;
  settings_->data.currentLimit = milliamps;
  settings_->markDirty(millis());
  matrix_->setPowerLimit(milliamps);
  if (on_) matrix_->show();
}
void Lamp::showIpOverlay(const char* text) {
  overlay_.show(text, millis());
  matrix_->setBrightness(255);
}

void Lamp::startMatrixTest(uint32_t duration) {
  overlay_.stop();
  testUntil_ = millis() + duration;
  matrix_->setBrightness(255);
  matrix_->clear();
  drawTestPattern();
  matrix_->show();
}

void Lamp::startFade(uint8_t from, uint8_t to, uint32_t now, uint32_t duration) {
  fading_ = true;
  fadeFrom_ = from;
  fadeTo_ = to;
  fadeStart_ = now;
  fadeDuration_ = duration;
  matrix_->setBrightness(from);
}

void Lamp::updateFade(uint32_t now) {
  uint8_t progress = 255;
  if (fadeDuration_ > 0) {
    const uint32_t p = (uint32_t)(now - fadeStart_) * 255UL / fadeDuration_;
    progress = p > 255 ? 255 : (uint8_t)p;
  }
  const int16_t from = fadeFrom_;
  const int16_t to = fadeTo_;
  int16_t value = from + ((to - from) * (int16_t)progress) / 255;
  if (value < 0) value = 0;
  if (value > 255) value = 255;
  matrix_->setBrightness((uint8_t)value);
  if (progress >= 255) {
    fading_ = false;
    if (on_) matrix_->setBrightness(fadeTo_);
  }
}

void Lamp::restoreBrightness() {
  if (on_) {
    matrix_->setBrightness(settings_->data.brightness[settings_->data.effect]);
  } else {
    matrix_->setBrightness(0);
  }
}

void Lamp::onMatrixChanged() {
  if (effect_) effect_->reset();
  matrix_->clear();
  lastFrame_ = 0;
  if (on_ && !fading_) {
    matrix_->setBrightness(settings_->data.brightness[settings_->data.effect]);
  }
  matrix_->show();
}

void Lamp::drawTestPattern() {
  matrix_->clear();
  const uint8_t width = matrix_->width();
  const uint8_t height = matrix_->height();
  for (uint8_t x = 0; x < width; ++x) {
    matrix_->drawPixel(x, 0, CRGB(40, 0, 0));
    matrix_->drawPixel(x, height - 1, CRGB(0, 0, 40));
  }
  for (uint8_t y = 0; y < height; ++y) {
    matrix_->drawPixel(0, y, CRGB(0, 40, 0));
    matrix_->drawPixel(width - 1, y, CRGB(40, 40, 40));
  }
  matrix_->drawPixel(0, 0, CRGB::Red);
  matrix_->drawPixel(width - 1, 0, CRGB::Green);
  matrix_->drawPixel(0, height - 1, CRGB::Blue);
  matrix_->drawPixel(width - 1, height - 1, CRGB::White);
  matrix_->drawPixel(width / 2, height / 2, CRGB::Magenta);
}

void Lamp::tick(uint32_t now) {
  bool showingTest = false;
  if (testUntil_ != 0) {
    if ((int32_t)(now - testUntil_) < 0) {
      // Паттерн нарисован и показан в startMatrixTest(), перерисовывать нечего.
      showingTest = true;
    } else {
      testUntil_ = 0;
      restoreBrightness();
      matrix_->clear();
    }
  }

  bool showingOverlay = false;
  if (!showingTest && overlay_.active()) {
    if (overlay_.tick(now, matrix_->width())) {
      if (overlay_.needsRedraw()) overlay_.render(*matrix_);
      showingOverlay = true;
    } else {
      restoreBrightness();
      matrix_->clear();
    }
  }

  if (!showingTest && !showingOverlay && (on_ || fading_)) {
    if (fading_) {
      updateFade(now);
    } else {
      matrix_->setBrightness(settings_->data.brightness[settings_->data.effect]);
    }

    uint16_t interval = effect_->frameInterval(params_);
    if (interval < 5) interval = 5;
    if (lastFrame_ == 0 || (uint32_t)(now - lastFrame_) >= interval) {
      lastFrame_ = now;
      effect_->update(*matrix_, params_, now);
    }

    if (!on_ && !fading_) {
      // Плавное выключение завершилось — гасим матрицу.
      matrix_->clear();
    }
  }

  // Единственный показ кадра за тик; show() сам пропускает неизменённый буфер.
  matrix_->show();
}

uint8_t Lamp::effect() const {
  return settings_ ? settings_->data.effect : 0;
}

const char* Lamp::effectId() const {
  return effect_ ? effect_->id() : "";
}

const char* Lamp::effectName() const {
  return effect_ ? effect_->name() : "";
}

uint8_t Lamp::brightness() const {
  return settings_ ? settings_->data.brightness[settings_->data.effect]
                   : cfg::kDefaultBrightness;
}

uint16_t Lamp::currentLimit() const {
  return settings_ ? settings_->data.currentLimit : cfg::kDefaultCurrentLimit;
}

uint8_t Lamp::effectCount() const {
  return EffectRegistry::count();
}

