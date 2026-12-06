#pragma once

#include <Arduino.h>

#include "led/Effect.h"

class EffectRegistry {
 public:
  static uint8_t count();
  static Effect* at(uint8_t index);
  static int8_t findById(const char* id);
  static int8_t findByName(const char* name);
};
