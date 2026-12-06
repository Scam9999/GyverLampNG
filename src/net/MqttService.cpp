#include "net/MqttService.h"

#include <cstdio>
#include <cstring>

#include "core/App.h"
#include "core/Settings.h"
#include "led/EffectRegistry.h"
#include "version.h"

MqttService* MqttService::instance_ = nullptr;

void MqttService::begin(Settings& settings, App& app) {
  settings_ = &settings;
  app_ = &app;
  instance_ = this;
  mqtt_.setCallback(&MqttService::callback);
  configure();
}

void MqttService::configure() {
  if (mqtt_.connected()) publishOffline();
  mqtt_.disconnect();

  enabled_ = settings_->data.mqttEnabled != 0 && settings_->data.mqttHost[0] != '\0';
  discovery_ = settings_->data.mqttDiscovery != 0;
  snprintf(base_, sizeof(base_), "gyverlamp/%s", settings_->data.mqttDeviceId);

  mqtt_.setServer(settings_->data.mqttHost, settings_->data.mqttPort);
  mqtt_.setBufferSize(cfg::kMqttBufferSize);
  mqtt_.setKeepAlive(15);
  mqtt_.setSocketTimeout(2);

  retryMs_ = cfg::kMqttRetryMinMs;
  lastAttempt_ = 0;
  lastPublish_ = 0;
  lastDiagnostics_ = 0;
  stateDirty_ = true;

  Serial.printf("MQTT: %s, %s:%u, base %s\n", enabled_ ? "enabled" : "disabled",
                settings_->data.mqttHost, (unsigned)settings_->data.mqttPort, base_);
}

void MqttService::tick(uint32_t now) {
  if (!enabled_) return;
  if (!app_->wifi().isConnected()) return;

  if (!mqtt_.connected()) {
    if (lastAttempt_ == 0 || (uint32_t)(now - lastAttempt_) >= retryMs_) {
      lastAttempt_ = now;
      connect(now);
    }
    return;
  }

  mqtt_.loop();

  if (stateDirty_ && (uint32_t)(now - lastPublish_) >= cfg::kMqttPublishMinMs) {
    stateDirty_ = false;
    publishState();
  }
  if ((uint32_t)(now - lastDiagnostics_) >= cfg::kDiagnosticsIntervalMs) {
    lastDiagnostics_ = now;
    publishDiagnostics();
  }
}

void MqttService::connect(uint32_t now) {
  char availability[64];
  buildTopic(availability, sizeof(availability), "availability");

  const char* user = settings_->data.mqttUser[0] ? settings_->data.mqttUser : nullptr;
  const char* pass = settings_->data.mqttPass[0] ? settings_->data.mqttPass : nullptr;

  const bool ok = mqtt_.connect(settings_->data.mqttDeviceId, user, pass, availability, 0, true,
                                "offline");
  if (!ok) {
    retryMs_ *= 2;
    if (retryMs_ > cfg::kMqttRetryMaxMs) retryMs_ = cfg::kMqttRetryMaxMs;
    Serial.printf("MQTT: connect failed (rc=%d), retry in %u ms\n", mqtt_.state(),
                  (unsigned)retryMs_);
    return;
  }

  retryMs_ = cfg::kMqttRetryMinMs;
  mqtt_.publish(availability, "online", true);
  subscribe();
  if (discovery_) publishDiscovery();
  publishState();
  publishDiagnostics();
  lastPublish_ = now;
  lastDiagnostics_ = now;
  Serial.println("MQTT: connected");
}

void MqttService::subscribe() {
  char topic[64];
  buildTopic(topic, sizeof(topic), "set");
  mqtt_.subscribe(topic);
  buildTopic(topic, sizeof(topic), "speed/set");
  mqtt_.subscribe(topic);
  buildTopic(topic, sizeof(topic), "scale/set");
  mqtt_.subscribe(topic);
  buildTopic(topic, sizeof(topic), "current_limit/set");
  mqtt_.subscribe(topic);
}

void MqttService::callback(char* topic, uint8_t* payload, unsigned int length) {
  if (instance_) instance_->onMessage(topic, payload, length);
}

void MqttService::onMessage(const char* topic, const uint8_t* payload, unsigned int length) {
  if (length > 512) length = 512;
  char text[513];
  memcpy(text, payload, length);
  text[length] = '\0';

  char expected[64];
  buildTopic(expected, sizeof(expected), "set");
  if (strcmp(topic, expected) == 0) {
    JsonDocument cmd;
    const DeserializationError error = deserializeJson(cmd, text);
    if (error) return;

    const JsonObject color = cmd["color"].as<JsonObject>();
    if (!color.isNull()) {
      const int r = color["r"] | -1;
      const int g = color["g"] | -1;
      const int b = color["b"] | -1;
      if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
        app_->setColor((uint8_t)r, (uint8_t)g, (uint8_t)b);
      }
    }

    if (cmd["state"].is<const char*>()) {
      const char* state = cmd["state"];
      if (strcmp(state, "ON") == 0) {
        app_->setPower(true);
      } else if (strcmp(state, "OFF") == 0) {
        app_->setPower(false);
      }
    }

    // Сначала эффект, затем яркость: у каждого эффекта своя яркость.
    if (cmd["effect"].is<const char*>()) {
      app_->setEffectByName(cmd["effect"]);
    }

    if (cmd["brightness"].is<int>()) {
      const int brightness = cmd["brightness"];
      if (brightness <= 0) {
        app_->setPower(false);
      } else {
        app_->setBrightness((uint8_t)(brightness > 255 ? 255 : brightness));
      }
    }
    return;
  }

  buildTopic(expected, sizeof(expected), "speed/set");
  if (strcmp(topic, expected) == 0) {
    int value = atoi(text);
    if (value < 0) value = 0;
    if (value > 255) value = 255;
    app_->setSpeed((uint8_t)value);
    return;
  }

  buildTopic(expected, sizeof(expected), "scale/set");
  if (strcmp(topic, expected) == 0) {
    int value = atoi(text);
    if (value < 0) value = 0;
    if (value > 100) value = 100;
    app_->setScale((uint8_t)value);
    return;
  }

  buildTopic(expected, sizeof(expected), "current_limit/set");
  if (strcmp(topic, expected) == 0) {
    int value = atoi(text);
    if (value < 0) value = 0;
    if (value > cfg::kMaxCurrentLimit) value = cfg::kMaxCurrentLimit;
    app_->setCurrentLimit((uint16_t)value);
  }
}
void MqttService::publishState() {
  doc_.clear();
  doc_["state"] = app_->lamp().isOn() ? "ON" : "OFF";
  doc_["brightness"] = app_->lamp().brightness();
  doc_["color_mode"] = "rgb";
  JsonObject color = doc_["color"].to<JsonObject>();
  const CRGB rgb = app_->lamp().color();
  color["r"] = rgb.r;
  color["g"] = rgb.g;
  color["b"] = rgb.b;
  doc_["effect"] = app_->lamp().effectName();

  char topic[64];
  buildTopic(topic, sizeof(topic), "state");
  publishJson(topic, doc_, true);

  char value[16];
  buildTopic(topic, sizeof(topic), "speed/state");
  snprintf(value, sizeof(value), "%u", (unsigned)app_->lamp().params().speed);
  pub(topic, value, true);

  buildTopic(topic, sizeof(topic), "scale/state");
  snprintf(value, sizeof(value), "%u", (unsigned)app_->lamp().params().scale);
  pub(topic, value, true);

  buildTopic(topic, sizeof(topic), "current_limit/state");
  snprintf(value, sizeof(value), "%u", (unsigned)app_->lamp().currentLimit());
  pub(topic, value, true);

  lastPublish_ = millis();
}

void MqttService::publishDiagnostics() {
  char topic[80];
  char value[24];

  buildTopic(topic, sizeof(topic), "rssi");
  snprintf(value, sizeof(value), "%ld", (long)app_->wifi().rssi());
  pub(topic, value, true);

  buildTopic(topic, sizeof(topic), "uptime");
  snprintf(value, sizeof(value), "%lu", (unsigned long)(millis() / 1000UL));
  pub(topic, value, true);

  buildTopic(topic, sizeof(topic), "version");
  pub(topic, FW_VERSION, true);
}

void MqttService::publishDiscovery() {
  char cmd[64];
  char stat[64];
  char avail[64];
  char topic[96];
  buildTopic(cmd, sizeof(cmd), "set");
  buildTopic(stat, sizeof(stat), "state");
  buildTopic(avail, sizeof(avail), "availability");

  // ---- light ----
  doc_.clear();
  doc_["name"] = "GyverLamp";
  doc_["unique_id"] = settings_->data.mqttDeviceId;
  doc_["schema"] = "json";
  doc_["command_topic"] = cmd;
  doc_["state_topic"] = stat;
  doc_["availability_topic"] = avail;
  doc_["payload_available"] = "online";
  doc_["payload_not_available"] = "offline";
  doc_["brightness"] = true;
  doc_["brightness_scale"] = 255;
  JsonArray modes = doc_["supported_color_modes"].to<JsonArray>();
  modes.add("rgb");
  doc_["effect"] = true;
  JsonArray effects = doc_["effect_list"].to<JsonArray>();
  for (uint8_t i = 0; i < EffectRegistry::count(); ++i) {
    effects.add(EffectRegistry::at(i)->name());
  }
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/light/%s/config", settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- number: speed ----
  doc_.clear();
  doc_["name"] = "GyverLamp Speed";
  char uid[48];
  snprintf(uid, sizeof(uid), "%s_speed", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(cmd, sizeof(cmd), "speed/set");
  buildTopic(stat, sizeof(stat), "speed/state");
  doc_["command_topic"] = cmd;
  doc_["state_topic"] = stat;
  doc_["min"] = 0;
  doc_["max"] = 255;
  doc_["step"] = 1;
  doc_["mode"] = "slider";
  doc_["icon"] = "mdi:speedometer";
  doc_["availability_topic"] = avail;
  doc_["payload_available"] = "online";
  doc_["payload_not_available"] = "offline";
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/number/%s_speed/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- number: scale ----
  doc_.clear();
  doc_["name"] = "GyverLamp Scale";
  snprintf(uid, sizeof(uid), "%s_scale", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(cmd, sizeof(cmd), "scale/set");
  buildTopic(stat, sizeof(stat), "scale/state");
  doc_["command_topic"] = cmd;
  doc_["state_topic"] = stat;
  doc_["min"] = 0;
  doc_["max"] = 100;
  doc_["step"] = 1;
  doc_["mode"] = "slider";
  doc_["icon"] = "mdi:arrow-expand-horizontal";
  doc_["availability_topic"] = avail;
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/number/%s_scale/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- number: current limit ----
  doc_.clear();
  doc_["name"] = "GyverLamp Current Limit";
  snprintf(uid, sizeof(uid), "%s_limit", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(cmd, sizeof(cmd), "current_limit/set");
  buildTopic(stat, sizeof(stat), "current_limit/state");
  doc_["command_topic"] = cmd;
  doc_["state_topic"] = stat;
  doc_["min"] = 0;
  doc_["max"] = cfg::kMaxCurrentLimit;
  doc_["step"] = 100;
  doc_["mode"] = "slider";
  doc_["unit_of_measurement"] = "mA";
  doc_["icon"] = "mdi:current-ac";
  doc_["availability_topic"] = avail;
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/number/%s_limit/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- sensor: RSSI ----
  doc_.clear();
  doc_["name"] = "GyverLamp RSSI";
  snprintf(uid, sizeof(uid), "%s_rssi", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(stat, sizeof(stat), "rssi");
  doc_["state_topic"] = stat;
  doc_["unit_of_measurement"] = "dBm";
  doc_["device_class"] = "signal_strength";
  doc_["state_class"] = "measurement";
  doc_["entity_category"] = "diagnostic";
  doc_["icon"] = "mdi:wifi";
  doc_["availability_topic"] = avail;
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/sensor/%s_rssi/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- sensor: uptime ----
  doc_.clear();
  doc_["name"] = "GyverLamp Uptime";
  snprintf(uid, sizeof(uid), "%s_uptime", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(stat, sizeof(stat), "uptime");
  doc_["state_topic"] = stat;
  doc_["unit_of_measurement"] = "s";
  doc_["state_class"] = "total_increasing";
  doc_["entity_category"] = "diagnostic";
  doc_["icon"] = "mdi:timer-outline";
  doc_["availability_topic"] = avail;
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/sensor/%s_uptime/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);

  // ---- sensor: firmware ----
  doc_.clear();
  doc_["name"] = "GyverLamp Firmware";
  snprintf(uid, sizeof(uid), "%s_version", settings_->data.mqttDeviceId);
  doc_["unique_id"] = uid;
  buildTopic(stat, sizeof(stat), "version");
  doc_["state_topic"] = stat;
  doc_["entity_category"] = "diagnostic";
  doc_["icon"] = "mdi:information-outline";
  doc_["availability_topic"] = avail;
  addDevice(doc_["device"].to<JsonObject>());
  snprintf(topic, sizeof(topic), "homeassistant/sensor/%s_version/config",
           settings_->data.mqttDeviceId);
  publishJson(topic, doc_, true);
}

void MqttService::addDevice(JsonObject device) {
  JsonArray ids = device["identifiers"].to<JsonArray>();
  ids.add(settings_->data.mqttDeviceId);
  device["name"] = "GyverLamp";
  device["manufacturer"] = "GyverLamp NG";
  device["model"] = "GyverLamp 11x10";
  device["sw_version"] = FW_VERSION;
  char url[64];
  snprintf(url, sizeof(url), "http://%s.local", settings_->data.hostname);
  device["configuration_url"] = url;
}

void MqttService::buildTopic(char* out, size_t size, const char* suffix) const {
  snprintf(out, size, "%s/%s", base_, suffix);
}

void MqttService::pub(const char* topic, const char* payload, bool retain) {
  if (mqtt_.connected() && !mqtt_.publish(topic, payload, retain)) {
    Serial.printf("MQTT: publish failed %s\n", topic);
  }
}

void MqttService::publishJson(const char* topic, JsonDocument& doc, bool retain) {
  const size_t length = serializeJson(doc, jsonBuf_, sizeof(jsonBuf_));
  if (length == 0) {
    Serial.println("MQTT: JSON buffer overflow");
    return;
  }
  if (mqtt_.connected() && !mqtt_.publish(topic, jsonBuf_, retain)) {
    Serial.printf("MQTT: publish failed %s\n", topic);
  }
}

void MqttService::publishOffline() {
  if (!mqtt_.connected()) return;
  char availability[64];
  buildTopic(availability, sizeof(availability), "availability");
  mqtt_.publish(availability, "offline", true);
  mqtt_.disconnect();
}

