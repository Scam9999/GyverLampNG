#pragma once

#include <Arduino.h>
#include <EEPROM.h>

#include "Config.h"

class Settings {
 public:
  static constexpr uint8_t kEffectCount = 9;
  static constexpr uint16_t kSchemaVersion = 2;
  static constexpr uint32_t kMagic = 0x474C4E47UL;  // "GLNG"

  struct Data {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    uint8_t power;
    uint8_t effect;
    uint8_t colorR;
    uint8_t colorG;
    uint8_t colorB;
    uint8_t brightness[kEffectCount];
    uint8_t speed[kEffectCount];
    uint8_t scale[kEffectCount];
    uint16_t currentLimit;
    char hostname[32];
    char otaPassword[32];
    char wifiSsid[33];
    char wifiPass[64];
    uint8_t wifiUseSdk;
    uint8_t mqttEnabled;
    char mqttHost[64];
    uint16_t mqttPort;
    char mqttUser[32];
    char mqttPass[64];
    char mqttDeviceId[32];
    uint8_t mqttDiscovery;
    // Добавлено в schema v2 (в конце, чтобы читать старый layout).
    uint8_t matrixWidth;
    uint8_t matrixHeight;
    uint8_t matrixType;
    uint8_t matrixAngle;
    uint8_t matrixDirection;
  };

  Data data;

  void begin();
  void tick(uint32_t now);
  void markDirty(uint32_t now);
  void saveNow();
  void factoryReset();

  static void sanitizeHostname(char* value);
  static void sanitizeDeviceId(char* value);

 private:
  bool dirty_ = false;
  bool migrated_ = false;
  uint32_t dirtySince_ = 0;

  bool load();
  void defaults();
  void ensureDeviceId();
};
