#include "input/Button.h"

void Button::begin(uint8_t pin) {
  pin_ = pin;
  pinMode(pin_, INPUT);
  raw_ = digitalRead(pin_) == HIGH;
  stable_ = raw_;
  rawChangedAt_ = millis();
}

Button::Event Button::tick(uint32_t now) {
  const bool raw = digitalRead(pin_) == HIGH;
  if (raw != raw_) {
    raw_ = raw;
    rawChangedAt_ = now;
  }

  if ((uint32_t)(now - rawChangedAt_) >= 30 && raw != stable_) {
    stable_ = raw;
    if (stable_) {
      pressed_ = true;
      pressAt_ = now;
      held_ = false;
      if (!waiting_) {
        waiting_ = true;
        clicks_ = 0;
      }
      if (clicks_ < 255) ++clicks_;
    } else {
      pressed_ = false;
      releaseAt_ = now;
      if (held_) {
        held_ = false;
        waiting_ = false;
        clicks_ = 0;
      }
    }
  }

  if (pressed_ && !held_ && (uint32_t)(now - pressAt_) >= 600) {
    held_ = true;
    lastHoldStep_ = now;
    return Event::HoldStart;
  }

  if (pressed_ && held_ && (uint32_t)(now - lastHoldStep_) >= 150) {
    lastHoldStep_ = now;
    return Event::HoldStep;
  }

  if (waiting_ && !pressed_ && !held_ && (uint32_t)(now - releaseAt_) >= 400) {
    const uint8_t clicks = clicks_;
    waiting_ = false;
    clicks_ = 0;
    if (clicks == 1) return Event::Single;
    if (clicks == 2) return Event::Double;
    if (clicks == 3) return Event::Triple;
    if (clicks >= 5) return Event::Five;
  }

  return Event::None;
}
