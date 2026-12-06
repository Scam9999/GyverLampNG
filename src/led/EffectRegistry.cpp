#include "led/EffectRegistry.h"

#include <cstring>

#include "core/Settings.h"
#include "led/effects/Effects.h"

namespace {

ConfettiEffect effectConfetti;
FireEffect effectFire;
RainbowVerticalEffect effectRainbowV;
RainbowHorizontalEffect effectRainbowH;
ColorChangeEffect effectColorChange;
CloudsEffect effectClouds;
LavaEffect effectLava;
PlasmaEffect effectPlasma;
SolidEffect effectSolid;

Effect* const kEffects[] = {
    &effectConfetti,
    &effectFire,
    &effectRainbowV,
    &effectRainbowH,
    &effectColorChange,
    &effectClouds,
    &effectLava,
    &effectPlasma,
    &effectSolid,
};

constexpr uint8_t kCount = (uint8_t)(sizeof(kEffects) / sizeof(kEffects[0]));
static_assert(kCount == Settings::kEffectCount, "Effect count mismatch");

}  // namespace

uint8_t EffectRegistry::count() {
  return kCount;
}

Effect* EffectRegistry::at(uint8_t index) {
  if (index >= kCount) index = 0;
  return kEffects[index];
}

int8_t EffectRegistry::findById(const char* id) {
  if (!id || !*id) return -1;
  for (uint8_t i = 0; i < kCount; ++i) {
    if (strcmp(kEffects[i]->id(), id) == 0) return (int8_t)i;
  }
  return -1;
}

int8_t EffectRegistry::findByName(const char* name) {
  if (!name || !*name) return -1;
  for (uint8_t i = 0; i < kCount; ++i) {
    if (strcmp(kEffects[i]->name(), name) == 0) return (int8_t)i;
  }
  // Дополнительно принимаем ASCII id как имя.
  return findById(name);
}
