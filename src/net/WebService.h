#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WebServer.h>

#include "Config.h"

class Settings;
class WifiService;
class OtaService;
class App;

class WebService {
 public:
  void begin(Settings& settings, WifiService& wifi, OtaService& ota, App& app);
  void tick();

 private:
  Settings* settings_ = nullptr;
  WifiService* wifi_ = nullptr;
  OtaService* ota_ = nullptr;
  App* app_ = nullptr;
  ESP8266WebServer server_{cfg::kHttpPort};
  JsonDocument json_;
  char out_[cfg::kWebJsonBufferSize] = {0};
  bool uploadError_ = false;

  bool wantsJson() const;
  // Читает числовой аргумент запроса с ограничением диапазона.
  uint16_t argUint(const char* name, uint16_t def, uint16_t lo, uint16_t hi);
  void sendJson(JsonDocument& doc);
  void sendState();
  void buildState(JsonDocument& doc);
  void redirectHome();

  void handleIndex();
  void handleState();
  void handleEffects();
  void handleScan();
  void handleSet();
  void handleMatrix();
  void handleWifi();
  void handleMqtt();
  void handleSystem();
  void handleReboot();
  void handleReset();
  void handleTest();
  void handleOtaUpload();
  void handleOtaDone();
  void handleNotFound();
  void handleCaptive();
};
