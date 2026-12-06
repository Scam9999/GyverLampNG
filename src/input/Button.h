#pragma once

#include <Arduino.h>

class Button {
 public:
  enum class Event : uint8_t {
    None,
    Single,
    Double,
    Triple,
    Five,
    HoldStart,
    HoldStep,
  };

  void begin(uint8_t pin);
  Event tick(uint32_t now);

 private:
  uint8_t pin_ = 0;
  bool raw_ = false;
  bool stable_ = false;
  uint32_t rawChangedAt_ = 0;
  bool pressed_ = false;
  uint32_t pressAt_ = 0;
  uint32_t releaseAt_ = 0;
  uint8_t clicks_ = 0;
  bool waiting_ = false;
  bool held_ = false;
  uint32_t lastHoldStep_ = 0;
};
