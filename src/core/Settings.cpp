#include "core/Settings.h"

#include <cstdio>
#include <cstring>

namespace {

void copyStr(char* dst, size_t size, const char* src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

bool isTopicChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
}

}  // namespace

void Settings::begin() {
  EEPROM.begin(512);
  if (!load()) {
    defaults();
    saveNow();
  } else if (migrated_) {
    saveNow();
  }
  ensureDeviceId();
}

bool Settings::load() {
  static_assert(sizeof(Data) <= 512, "Settings blob is too large for EEPROM");
  migrated_ = false;
  EEPROM.get(0, data);
  if (data.magic != kMagic) return false;

  if (data.version == 1) {
    // v1: speed 0..255 где меньше = быстрее. Новый смысл: больше = быстрее.
    for (uint8_t i = 0; i < kEffectCount; ++i) {
      data.speed[i] = (uint8_t)(255 - data.speed[i]);
    }
    data.matrixWidth = cfg::kDefaultWidth;
    data.matrixHeight = cfg::kDefaultHeight;
    data.matrixType = cfg::kDefaultMatrixType;
    data.matrixAngle = cfg::kDefaultMatrixAngle;
    data.matrixDirection = cfg::kDefaultMatrixDirection;
    data.version = kSchemaVersion;
    migrated_ = true;
  } else if (data.version != kSchemaVersion) {
    return false;
  }

  data.hostname[sizeof(data.hostname) - 1] = '\0';
  data.otaPassword[sizeof(data.otaPassword) - 1] = '\0';
  data.wifiSsid[sizeof(data.wifiSsid) - 1] = '\0';
  data.wifiPass[sizeof(data.wifiPass) - 1] = '\0';
  data.mqttHost[sizeof(data.mqttHost) - 1] = '\0';
  data.mqttUser[sizeof(data.mqttUser) - 1] = '\0';
  data.mqttPass[sizeof(data.mqttPass) - 1] = '\0';
  data.mqttDeviceId[sizeof(data.mqttDeviceId) - 1] = '\0';
  if (data.effect >= kEffectCount) data.effect = 0;
  if (data.currentLimit > cfg::kMaxCurrentLimit) data.currentLimit = cfg::kDefaultCurrentLimit;
  if (data.mqttPort == 0) data.mqttPort = 1883;

  if (data.matrixWidth < 1 || data.matrixWidth > cfg::kMaxWidth) {
    data.matrixWidth = cfg::kDefaultWidth;
  }
  if (data.matrixHeight < 1 || data.matrixHeight > cfg::kMaxHeight) {
    data.matrixHeight = cfg::kDefaultHeight;
  }
  if ((uint16_t)data.matrixWidth * data.matrixHeight > cfg::kMaxLeds) {
    data.matrixWidth = cfg::kDefaultWidth;
    data.matrixHeight = cfg::kDefaultHeight;
  }
  if (data.matrixType > 1) data.matrixType = cfg::kDefaultMatrixType;
  if (data.matrixAngle > 3) data.matrixAngle = cfg::kDefaultMatrixAngle;
  if (data.matrixDirection > 3) data.matrixDirection = cfg::kDefaultMatrixDirection;
  return true;
}

void Settings::defaults() {
  memset(&data, 0, sizeof(data));
  data.magic = kMagic;
  data.version = kSchemaVersion;
  data.power = 1;
  data.effect = 0;
  data.colorR = 255;
  data.colorG = 255;
  data.colorB = 255;
  for (uint8_t i = 0; i < kEffectCount; ++i) {
    data.brightness[i] = cfg::kDefaultBrightness;
    data.speed[i] = cfg::kDefaultSpeed;
    data.scale[i] = cfg::kDefaultScale;
  }
  data.currentLimit = cfg::kDefaultCurrentLimit;
  copyStr(data.hostname, sizeof(data.hostname), cfg::kHostname);
  data.wifiUseSdk = 1;
  data.mqttEnabled = 0;
  data.mqttPort = 1883;
  data.mqttDiscovery = 1;
  data.matrixWidth = cfg::kDefaultWidth;
  data.matrixHeight = cfg::kDefaultHeight;
  data.matrixType = cfg::kDefaultMatrixType;
  data.matrixAngle = cfg::kDefaultMatrixAngle;
  data.matrixDirection = cfg::kDefaultMatrixDirection;
}

void Settings::ensureDeviceId() {
  if (data.mqttDeviceId[0] != '\0') {
    sanitizeDeviceId(data.mqttDeviceId);
    return;
  }
  char id[32];
  snprintf(id, sizeof(id), "gyverlamp-%06x", (unsigned)(ESP.getChipId() & 0xFFFFFFUL));
  sanitizeDeviceId(id);
  copyStr(data.mqttDeviceId, sizeof(data.mqttDeviceId), id);
  markDirty(millis());
}

void Settings::tick(uint32_t now) {
  if (dirty_ && (uint32_t)(now - dirtySince_) >= cfg::kSettingsSaveDelayMs) {
    dirty_ = false;
    saveNow();
  }
}

void Settings::markDirty(uint32_t now) {
  dirty_ = true;
  dirtySince_ = now;
}

void Settings::saveNow() {
  data.magic = kMagic;
  data.version = kSchemaVersion;
  EEPROM.put(0, data);
  EEPROM.commit();
  dirty_ = false;
}

void Settings::factoryReset() {
  defaults();
  saveNow();
}

void Settings::sanitizeHostname(char* value) {
  if (!value) return;
  for (char* p = value; *p; ++p) {
    if (*p >= 'A' && *p <= 'Z') {
      *p = (char)(*p - 'A' + 'a');
    } else if (!isTopicChar(*p)) {
      *p = '-';
    }
  }
  if (value[0] == '\0' || value[0] == '-') {
    copyStr(value, 32, cfg::kHostname);
    return;
  }
  size_t len = strlen(value);
  while (len > 0 && value[len - 1] == '-') value[--len] = '\0';
  if (len == 0) copyStr(value, 32, cfg::kHostname);
}

void Settings::sanitizeDeviceId(char* value) {
  if (!value) return;
  for (char* p = value; *p; ++p) {
    if (*p >= 'A' && *p <= 'Z') {
      *p = (char)(*p - 'A' + 'a');
    } else if (!isTopicChar(*p)) {
      *p = '-';
    }
  }
  if (value[0] == '\0') {
    snprintf(value, 32, "gyverlamp-%06x", (unsigned)(ESP.getChipId() & 0xFFFFFFUL));
  }
}
