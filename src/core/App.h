#pragma once

#include "core/Settings.h"
#include "input/Button.h"
#include "led/Lamp.h"
#include "led/LedMatrix.h"
#include "net/MqttService.h"
#include "net/WebService.h"
#include "net/WifiService.h"
#include "ota/OtaService.h"

class App {
 public:
  void begin();
  void tick();

  void setPower(bool on);
  void togglePower();
  void setEffect(uint8_t index);
  void nextEffect();
  void prevEffect();
  void setEffectByName(const char* name);
  void setBrightness(uint8_t value);
  void setSpeed(uint8_t value);
  void setScale(uint8_t value);
  void setColor(uint8_t r, uint8_t g, uint8_t b);
  void setCurrentLimit(uint16_t milliamps);
  bool setMatrixConfig(uint8_t width, uint8_t height, uint8_t type, uint8_t angle,
                       uint8_t direction);
  void startMatrixTest();
  void showIp();
  void requestRestart(uint16_t delayMs = 500);
  void factoryReset();
  void applyMqttSettings();
  // Возвращают true, если настройка изменилась (и запланирована перезагрузка).
  bool setHostname(const char* hostname);
  bool setOtaPassword(const char* password, bool clear = false);

  Settings& settings() { return settings_; }
  Lamp& lamp() { return lamp_; }
  WifiService& wifi() { return wifi_; }
  MqttService& mqtt() { return mqtt_; }
  OtaService& ota() { return ota_; }

 private:
  Settings settings_;
  LedMatrix matrix_;
  Lamp lamp_;
  Button button_;
  WifiService wifi_;
  MqttService mqtt_;
  OtaService ota_;
  WebService web_;
  bool brightnessUp_ = true;
  bool restartPending_ = false;
  bool restartAnnounced_ = false;
  uint32_t restartAt_ = 0;

  void handleButton(Button::Event event);
};

extern App app;
