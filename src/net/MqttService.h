#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFiClient.h>

#include "Config.h"

class Settings;
class App;

class MqttService {
 public:
  void begin(Settings& settings, App& app);
  void tick(uint32_t now);
  void configure();
  void requestStatePublish() { stateDirty_ = true; }
  void publishOffline();
  bool isConnected() { return mqtt_.connected(); }
  bool isEnabled() const { return enabled_; }

 private:
  Settings* settings_ = nullptr;
  App* app_ = nullptr;
  WiFiClient wifiClient_;
  PubSubClient mqtt_{wifiClient_};
  bool enabled_ = false;
  bool discovery_ = false;
  uint32_t lastAttempt_ = 0;
  uint32_t retryMs_ = cfg::kMqttRetryMinMs;
  uint32_t lastPublish_ = 0;
  uint32_t lastDiagnostics_ = 0;
  bool stateDirty_ = true;
  char base_[48] = {0};
  char jsonBuf_[cfg::kMqttBufferSize] = {0};
  JsonDocument doc_;

  static MqttService* instance_;
  static void callback(char* topic, uint8_t* payload, unsigned int length);

  void connect(uint32_t now);
  void onMessage(const char* topic, const uint8_t* payload, unsigned int length);
  void buildTopic(char* out, size_t size, const char* suffix) const;
  void pub(const char* topic, const char* payload, bool retain = true);
  void publishJson(const char* topic, JsonDocument& doc, bool retain = true);
  void subscribe();
  void publishDiscovery();
  void publishState();
  void publishDiagnostics();
  void addDevice(JsonObject device);
};
