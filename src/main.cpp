#include <Arduino.h>

#include "core/App.h"

void setup() {
  app.begin();
}

void loop() {
  app.tick();
  yield();
}
