#include "ota/OtaService.h"

#include <ArduinoOTA.h>

#include "Config.h"
#include "core/Settings.h"
#include "led/LedMatrix.h"

void OtaService::begin(Settings& settings, LedMatrix& matrix) {
  if (started_) return;
  started_ = true;
  settings_ = &settings;
  matrix_ = &matrix;

  ArduinoOTA.setHostname(settings_->data.hostname);
  if (settings_->data.otaPassword[0] != '\0') {
    ArduinoOTA.setPassword(settings_->data.otaPassword);
  }

  ArduinoOTA.onStart([this]() {
    active_ = true;
    matrix_->setBrightness(255);
    matrix_->clear();
    matrix_->show();
    Serial.println("OTA: start");
  });

  ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
    drawProgress(progress, total);
  });

  ArduinoOTA.onEnd([this]() {
    active_ = false;
    Serial.println("OTA: end");
  });

  ArduinoOTA.onError([this](ota_error_t error) {
    active_ = false;
    Serial.printf("OTA: error %u\n", (unsigned)error);
  });

  ArduinoOTA.begin();
}

void OtaService::tick() {
  ArduinoOTA.handle();
}

void OtaService::beginUpload() {
  active_ = true;
  matrix_->setBrightness(255);
  matrix_->clear();
  matrix_->show();
}

void OtaService::setProgress(size_t done, size_t total) {
  drawProgress(done, total);
}

void OtaService::endUpload(bool ok) {
  active_ = false;
  if (ok && matrix_) {
    matrix_->fill(CRGB::Green);
    matrix_->setBrightness(255);
    matrix_->show();
  }
  Serial.printf("OTA: HTTP upload %s\n", ok ? "ok" : "failed");
}

void OtaService::drawProgress(size_t done, size_t total) {
  if (!matrix_) return;
  if (total == 0) total = 1;
  const uint16_t count = matrix_->count();
  size_t lit = (uint32_t)done * count / total;
  if (lit > count) lit = count;
  matrix_->clear();
  for (size_t i = 0; i < lit; ++i) {
    matrix_->at((uint16_t)i) = (lit == count) ? CRGB::Green : CRGB::Blue;
  }
  matrix_->markDirty();
  matrix_->setBrightness(255);
  matrix_->show();
}
