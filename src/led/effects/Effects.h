#pragma once

#include "led/Effect.h"

class ConfettiEffect : public Effect {
 public:
  const char* id() const override { return "confetti"; }
  const char* name() const override { return "Конфетти"; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;
};

class FireEffect : public Effect {
 public:
  const char* id() const override { return "fire"; }
  const char* name() const override { return "Огонь"; }
  void reset() override;
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;

 private:
  uint8_t line_[cfg::kMaxWidth];
  uint8_t map_[8][cfg::kMaxWidth];
  uint8_t pcnt_ = 0;

  void generateLine(uint8_t width);
  void shiftUp(uint8_t width);
  void drawFrame(LedMatrix& matrix, const EffectParams& params);
};

class RainbowVerticalEffect : public Effect {
 public:
  const char* id() const override { return "rainbow_v"; }
  const char* name() const override { return "Радуга верт."; }
  void reset() override { hue_ = 0; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;

 private:
  uint8_t hue_ = 0;
};

class RainbowHorizontalEffect : public Effect {
 public:
  const char* id() const override { return "rainbow_h"; }
  const char* name() const override { return "Радуга гориз."; }
  void reset() override { hue_ = 0; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;

 private:
  uint8_t hue_ = 0;
};

class ColorChangeEffect : public Effect {
 public:
  const char* id() const override { return "color_change"; }
  const char* name() const override { return "Смена цвета"; }
  void reset() override { hue_ = 0; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;

 private:
  uint8_t hue_ = 0;
};

class NoiseEffect : public Effect {
 public:
  NoiseEffect(CRGBPalette16 palette, bool colorLoop);
  void reset() override;
  uint16_t frameInterval(const EffectParams& params) const override { return 50; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;

 protected:
  CRGBPalette16 palette_;
  bool colorLoop_;
  uint16_t x_ = 0;
  uint16_t y_ = 0;
  uint16_t z_ = 0;
  uint8_t ihue_ = 0;
  uint8_t noise_[cfg::kMaxDim][cfg::kMaxDim];
};

class CloudsEffect : public NoiseEffect {
 public:
  CloudsEffect() : NoiseEffect(CloudColors_p, false) {}
  const char* id() const override { return "clouds"; }
  const char* name() const override { return "Облака 3D"; }
};

class LavaEffect : public NoiseEffect {
 public:
  LavaEffect() : NoiseEffect(LavaColors_p, false) {}
  const char* id() const override { return "lava"; }
  const char* name() const override { return "Лава 3D"; }
};

class PlasmaEffect : public NoiseEffect {
 public:
  PlasmaEffect() : NoiseEffect(PartyColors_p, true) {}
  const char* id() const override { return "plasma"; }
  const char* name() const override { return "Плазма 3D"; }
};

class SolidEffect : public Effect {
 public:
  const char* id() const override { return "solid"; }
  const char* name() const override { return "Цвет"; }
  bool usesColor() const override { return true; }
  uint16_t frameInterval(const EffectParams& params) const override { return 500; }
  void update(LedMatrix& matrix, const EffectParams& params, uint32_t now) override;
};
