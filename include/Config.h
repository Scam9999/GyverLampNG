#pragma once

#include <Arduino.h>

namespace cfg {

// ---------- Матрица ----------
// Значения по умолчанию; реальные параметры хранятся в настройках и
// меняются из web-интерфейса.
constexpr uint8_t kDefaultWidth = 11;
constexpr uint8_t kDefaultHeight = 10;
constexpr uint8_t kDefaultMatrixType = 0;  // 0 = зигзаг, 1 = параллельная
constexpr uint8_t kDefaultMatrixAngle = 1;
constexpr uint8_t kDefaultMatrixDirection = 3;

constexpr uint8_t kMaxWidth = 16;
constexpr uint8_t kMaxHeight = 16;
constexpr uint16_t kMaxLeds = kMaxWidth * kMaxHeight;
constexpr uint8_t kMaxDim = (kMaxWidth > kMaxHeight) ? kMaxWidth : kMaxHeight;

// ---------- Пины ----------
constexpr uint8_t kLedPin = 2;       // GPIO2 / D4
constexpr uint8_t kButtonPin = 4;    // GPIO4 / D2 (TTP223, активный высокий)

// ---------- Значения по умолчанию ----------
constexpr uint8_t kDefaultBrightness = 40;
constexpr uint8_t kDefaultSpeed = 225;  // больше = быстрее
constexpr uint8_t kDefaultScale = 40;
constexpr uint16_t kDefaultCurrentLimit = 2000;  // мА, 0 = без лимита
constexpr uint16_t kMaxCurrentLimit = 6000;

// ---------- Сеть ----------
constexpr char kHostname[] = "gyverlamp";
constexpr char kApSsid[] = "GyverLamp";
constexpr char kApPass[] = "12345678";
constexpr uint16_t kHttpPort = 80;

constexpr uint32_t kSerialBaud = 115200;

// ---------- Тайминги ----------
constexpr uint32_t kSettingsSaveDelayMs = 2000;
constexpr uint32_t kWifiConnectTimeoutMs = 20000;
constexpr uint32_t kWifiRetryMs = 10000;
constexpr uint32_t kWifiPortalRetryMs = 30000;
constexpr uint32_t kMqttRetryMinMs = 5000;
constexpr uint32_t kMqttRetryMaxMs = 60000;
constexpr uint32_t kMqttPublishMinMs = 200;
constexpr uint32_t kDiagnosticsIntervalMs = 30000;
constexpr uint32_t kPowerFadeMs = 350;
constexpr uint32_t kMatrixTestMs = 5000;

// ---------- Буферы JSON ----------
constexpr size_t kWebJsonBufferSize = 2048;  // ответы HTTP API
constexpr size_t kMqttBufferSize = 1600;     // PubSubClient + discovery

}  // namespace cfg
