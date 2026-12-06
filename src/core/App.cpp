#include "core/App.h"

#include <Arduino.h>

#include <cstring>

#include "version.h"

App app;

void App::begin() {
  Serial.begin(cfg::kSerialBaud);
  Serial.println();
  Serial.printf("%s %s (build %s)\n", FW_NAME, FW_VERSION, FW_BUILD);

  settings_.begin();
  matrix_.begin();
  matrix_.applyConfig(settings_.data.matrixWidth, settings_.data.matrixHeight,
                      settings_.data.matrixType, settings_.data.matrixAngle,
                      settings_.data.matrixDirection);
  lamp_.begin(settings_, matrix_);
  button_.begin(cfg::kButtonPin);
  wifi_.begin(settings_);
  mqtt_.begin(settings_, *this);
  web_.begin(settings_, wifi_, ota_, *this);

  Serial.printf("Matrix %ux%u, %u LEDs, type %u, angle %u, dir %u\n",
                (unsigned)settings_.data.matrixWidth, (unsigned)settings_.data.matrixHeight,
                (unsigned)matrix_.count(), (unsigned)settings_.data.matrixType,
                (unsigned)settings_.data.matrixAngle,
                (unsigned)settings_.data.matrixDirection);
  Serial.printf("Effect %u, limit %u mA\n", (unsigned)settings_.data.effect,
                (unsigned)settings_.data.currentLimit);
}

void App::tick() {
  const uint32_t now = millis();
  settings_.tick(now);
  wifi_.tick(now);
  if (!ota_.started() && wifi_.isConnected()) {
    ota_.begin(settings_, matrix_);
  }
  // Во время паузы перед перезагрузкой не даём MQTT переподключиться.
  if (!(restartPending_ && restartAnnounced_)) mqtt_.tick(now);
  ota_.tick();
  web_.tick();
  handleButton(button_.tick(now));
  if (!ota_.active()) lamp_.tick(now);

  if (restartPending_ && (int32_t)(now - restartAt_) >= 0) {
    if (!restartAnnounced_) {
      // Даём MQTT-сообщению offline уйти, не блокируя цикл: перезагрузка
      // выполнится следующим проходом tick().
      restartAnnounced_ = true;
      Serial.println("Reboot requested");
      mqtt_.publishOffline();
      restartAt_ = now + 30;
    } else {
      restartPending_ = false;
      ESP.restart();
    }
  }
}

void App::setPower(bool on) {
  lamp_.setPower(on);
  mqtt_.requestStatePublish();
}

void App::togglePower() {
  lamp_.togglePower();
  mqtt_.requestStatePublish();
}

void App::setEffect(uint8_t index) {
  lamp_.setEffect(index);
  mqtt_.requestStatePublish();
}

void App::nextEffect() {
  lamp_.nextEffect();
  mqtt_.requestStatePublish();
}

void App::prevEffect() {
  lamp_.prevEffect();
  mqtt_.requestStatePublish();
}

void App::setEffectByName(const char* name) {
  if (lamp_.setEffectByName(name)) mqtt_.requestStatePublish();
}

void App::setBrightness(uint8_t value) {
  lamp_.setBrightness(value);
  mqtt_.requestStatePublish();
}

void App::setSpeed(uint8_t value) {
  lamp_.setSpeed(value);
  mqtt_.requestStatePublish();
}

void App::setScale(uint8_t value) {
  lamp_.setScale(value);
  mqtt_.requestStatePublish();
}

void App::setColor(uint8_t r, uint8_t g, uint8_t b) {
  lamp_.setColor(r, g, b);
  mqtt_.requestStatePublish();
}

void App::setCurrentLimit(uint16_t milliamps) {
  lamp_.setCurrentLimit(milliamps);
  mqtt_.requestStatePublish();
}

bool App::setMatrixConfig(uint8_t width, uint8_t height, uint8_t type, uint8_t angle,
                          uint8_t direction) {
  if (width < 1 || width > cfg::kMaxWidth || height < 1 || height > cfg::kMaxHeight) {
    return false;
  }
  if ((uint16_t)width * height > cfg::kMaxLeds) return false;
  if (type > 1 || angle > 3 || direction > 3) return false;

  if (width == settings_.data.matrixWidth && height == settings_.data.matrixHeight &&
      type == settings_.data.matrixType && angle == settings_.data.matrixAngle &&
      direction == settings_.data.matrixDirection) {
    return true;
  }

  settings_.data.matrixWidth = width;
  settings_.data.matrixHeight = height;
  settings_.data.matrixType = type;
  settings_.data.matrixAngle = angle;
  settings_.data.matrixDirection = direction;
  matrix_.applyConfig(width, height, type, angle, direction);
  lamp_.onMatrixChanged();
  settings_.saveNow();
  mqtt_.requestStatePublish();
  return true;
}

void App::startMatrixTest() {
  lamp_.startMatrixTest();
}

void App::showIp() {
  const String ip = wifi_.ip();
  lamp_.showIpOverlay(ip.length() ? ip.c_str() : "0.0.0.0");
}

void App::requestRestart(uint16_t delayMs) {
  restartPending_ = true;
  restartAnnounced_ = false;
  restartAt_ = millis() + delayMs;
}

void App::factoryReset() {
  mqtt_.publishOffline();
  settings_.factoryReset();
  requestRestart(500);
}

void App::applyMqttSettings() {
  settings_.saveNow();
  mqtt_.configure();
  mqtt_.requestStatePublish();
}

bool App::setHostname(const char* hostname) {
  char value[sizeof(settings_.data.hostname)];
  strncpy(value, hostname ? hostname : "", sizeof(value) - 1);
  value[sizeof(value) - 1] = '\0';
  Settings::sanitizeHostname(value);
  if (strcmp(value, settings_.data.hostname) == 0) return false;
  strncpy(settings_.data.hostname, value, sizeof(settings_.data.hostname) - 1);
  settings_.data.hostname[sizeof(settings_.data.hostname) - 1] = '\0';
  settings_.saveNow();
  requestRestart(800);
  return true;
}

bool App::setOtaPassword(const char* password, bool clear) {
  char value[sizeof(settings_.data.otaPassword)];
  value[0] = '\0';
  if (!clear && password) {
    strncpy(value, password, sizeof(value) - 1);
    value[sizeof(value) - 1] = '\0';
  }
  if (strcmp(value, settings_.data.otaPassword) == 0) return false;
  strncpy(settings_.data.otaPassword, value, sizeof(settings_.data.otaPassword) - 1);
  settings_.data.otaPassword[sizeof(settings_.data.otaPassword) - 1] = '\0';
  settings_.saveNow();
  requestRestart(800);
  return true;
}

void App::handleButton(Button::Event event) {
  switch (event) {
    case Button::Event::Single:
      togglePower();
      break;
    case Button::Event::Double:
      nextEffect();
      break;
    case Button::Event::Triple:
      prevEffect();
      break;
    case Button::Event::Five:
      showIp();
      break;
    case Button::Event::HoldStart:
      brightnessUp_ = !brightnessUp_;
      break;
    case Button::Event::HoldStep: {
      int value = (int)lamp_.brightness() + (brightnessUp_ ? 5 : -5);
      if (value < 1) value = 1;
      if (value > 255) value = 255;
      lamp_.setBrightness((uint8_t)value);
      break;
    }
    case Button::Event::None:
      break;
  }
}
