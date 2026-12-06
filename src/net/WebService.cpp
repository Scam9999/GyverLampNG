#include "net/WebService.h"

#include <Updater.h>

#include <cctype>
#include <cstdlib>

#include "core/App.h"
#include "core/Settings.h"
#include "led/EffectRegistry.h"
#include "net/WifiService.h"
#include "ota/OtaService.h"
#include "version.h"
#include "web/index_html.h"

void WebService::begin(Settings& settings, WifiService& wifi, OtaService& ota, App& app) {
  settings_ = &settings;
  wifi_ = &wifi;
  ota_ = &ota;
  app_ = &app;

  server_.collectHeaders("X-Requested-With", "Accept");

  server_.on("/", HTTP_GET, std::bind(&WebService::handleIndex, this));
  server_.on("/update", HTTP_GET, std::bind(&WebService::handleIndex, this));
  server_.on("/api/state", HTTP_GET, std::bind(&WebService::handleState, this));
  server_.on("/api/effects", HTTP_GET, std::bind(&WebService::handleEffects, this));
  server_.on("/api/scan", HTTP_GET, std::bind(&WebService::handleScan, this));
  server_.on("/api/set", HTTP_GET, std::bind(&WebService::handleSet, this));
  server_.on("/api/set", HTTP_POST, std::bind(&WebService::handleSet, this));
  server_.on("/api/matrix", HTTP_POST, std::bind(&WebService::handleMatrix, this));
  server_.on("/api/wifi", HTTP_POST, std::bind(&WebService::handleWifi, this));
  server_.on("/api/mqtt", HTTP_POST, std::bind(&WebService::handleMqtt, this));
  server_.on("/api/system", HTTP_POST, std::bind(&WebService::handleSystem, this));
  server_.on("/api/reboot", HTTP_POST, std::bind(&WebService::handleReboot, this));
  server_.on("/api/reset", HTTP_POST, std::bind(&WebService::handleReset, this));
  server_.on("/api/test", HTTP_POST, std::bind(&WebService::handleTest, this));
  server_.on("/update", HTTP_POST, std::bind(&WebService::handleOtaDone, this),
             std::bind(&WebService::handleOtaUpload, this));

  server_.on("/generate_204", HTTP_GET, std::bind(&WebService::handleCaptive, this));
  server_.on("/hotspot-detect.html", HTTP_GET, std::bind(&WebService::handleCaptive, this));
  server_.on("/connecttest.txt", HTTP_GET, std::bind(&WebService::handleCaptive, this));
  server_.on("/ncsi.txt", HTTP_GET, std::bind(&WebService::handleCaptive, this));
  server_.on("/favicon.ico", HTTP_GET, [this]() { server_.send(204, "text/plain", ""); });
  server_.onNotFound(std::bind(&WebService::handleNotFound, this));

  server_.begin();
  Serial.printf("Web: http://%s/\n", wifi_->ip().c_str());
}

void WebService::tick() {
  server_.handleClient();
}

bool WebService::wantsJson() const {
  if (server_.header("X-Requested-With") == "fetch") return true;
  return server_.header("Accept").indexOf("application/json") >= 0;
}

uint16_t WebService::argUint(const char* name, uint16_t def, uint16_t lo, uint16_t hi) {
  if (!server_.hasArg(name)) return def;
  const long value = server_.arg(name).toInt();
  if (value < (long)lo) return lo;
  if (value > (long)hi) return hi;
  return (uint16_t)value;
}

void WebService::sendJson(JsonDocument& doc) {
  const size_t length = serializeJson(doc, out_, sizeof(out_));
  if (length == 0) {
    server_.send(500, "application/json", "{\"error\":\"json\"}");
    return;
  }
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", out_);
}

void WebService::buildState(JsonDocument& doc) {
  doc.clear();
  doc["on"] = app_->lamp().isOn();
  doc["effect"] = app_->lamp().effect();
  doc["effectName"] = app_->lamp().effectName();
  doc["brightness"] = app_->lamp().brightness();
  doc["speed"] = app_->lamp().params().speed;
  doc["scale"] = app_->lamp().params().scale;
  JsonObject color = doc["color"].to<JsonObject>();
  const CRGB rgb = app_->lamp().color();
  color["r"] = rgb.r;
  color["g"] = rgb.g;
  color["b"] = rgb.b;
  doc["currentLimit"] = app_->lamp().currentLimit();
  doc["uptime"] = millis() / 1000UL;
  doc["heap"] = ESP.getFreeHeap();
  doc["version"] = FW_VERSION;
  doc["hostname"] = settings_->data.hostname;
  doc["otaPass"] = settings_->data.otaPassword[0] != '\0';

  JsonObject matrix = doc["matrix"].to<JsonObject>();
  matrix["width"] = settings_->data.matrixWidth;
  matrix["height"] = settings_->data.matrixHeight;
  matrix["type"] = settings_->data.matrixType;
  matrix["angle"] = settings_->data.matrixAngle;
  matrix["direction"] = settings_->data.matrixDirection;
  matrix["leds"] = (uint16_t)settings_->data.matrixWidth * settings_->data.matrixHeight;

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["mode"] = wifi_->modeString();
  wifi["ssid"] = wifi_->ssid();
  wifi["ip"] = wifi_->ip();
  wifi["rssi"] = wifi_->rssi();
  wifi["portal"] = wifi_->isPortal();

  JsonObject mqtt = doc["mqtt"].to<JsonObject>();
  mqtt["enabled"] = settings_->data.mqttEnabled != 0;
  mqtt["connected"] = app_->mqtt().isConnected();
  mqtt["host"] = settings_->data.mqttHost;
  mqtt["port"] = settings_->data.mqttPort;
  mqtt["user"] = settings_->data.mqttUser;
  mqtt["device"] = settings_->data.mqttDeviceId;
  mqtt["discovery"] = settings_->data.mqttDiscovery != 0;
  mqtt["hasPass"] = settings_->data.mqttPass[0] != '\0';
}

void WebService::sendState() {
  buildState(json_);
  sendJson(json_);
}

void WebService::redirectHome() {
  server_.sendHeader("Location", "/", true);
  server_.send(302, "text/plain", "");
}

void WebService::handleIndex() {
  server_.sendHeader("Cache-Control", "no-store");
  server_.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void WebService::handleState() {
  sendState();
}
void WebService::handleEffects() {
  json_.clear();
  JsonArray array = json_.to<JsonArray>();
  for (uint8_t i = 0; i < EffectRegistry::count(); ++i) {
    JsonObject item = array.add<JsonObject>();
    item["index"] = i;
    item["id"] = EffectRegistry::at(i)->id();
    item["name"] = EffectRegistry::at(i)->name();
  }
  sendJson(json_);
}

void WebService::handleScan() {
  json_.clear();
  if (server_.hasArg("start")) wifi_->startScan();
  if (wifi_->scanRunning()) {
    json_["scanning"] = true;
    sendJson(json_);
    return;
  }

  json_["scanning"] = false;
  JsonArray nets = json_["nets"].to<JsonArray>();
  const int16_t count = wifi_->scanCount();
  for (int16_t i = 0; i < count && i < 30; ++i) {
    JsonObject net = nets.add<JsonObject>();
    net["ssid"] = wifi_->scanSsid((uint8_t)i);
    net["rssi"] = wifi_->scanRssi((uint8_t)i);
    net["enc"] = wifi_->scanEncrypted((uint8_t)i);
  }
  sendJson(json_);
}

void WebService::handleSet() {
  if (server_.hasArg("toggle")) app_->togglePower();

  if (server_.hasArg("on")) {
    app_->setPower(server_.arg("on").toInt() != 0);
  }

  // Цвет применяем первым: он может включить режим «Цвет».
  // Явно выбранный effect ниже имеет приоритет над цветом.
  int r = -1;
  int g = -1;
  int b = -1;
  if (server_.hasArg("r")) r = (int)argUint("r", 0, 0, 255);
  if (server_.hasArg("g")) g = (int)argUint("g", 0, 0, 255);
  if (server_.hasArg("b")) b = (int)argUint("b", 0, 0, 255);

  if (server_.hasArg("color")) {
    String hex = server_.arg("color");
    hex.trim();
    if (hex.length() == 7 && hex[0] == '#') {
      char* end = nullptr;
      const long value = strtol(hex.c_str() + 1, &end, 16);
      if (end && *end == '\0') {
        r = (value >> 16) & 0xFF;
        g = (value >> 8) & 0xFF;
        b = value & 0xFF;
      }
    }
  }

  if (r >= 0 && g >= 0 && b >= 0) {
    app_->setColor((uint8_t)r, (uint8_t)g, (uint8_t)b);
  }

  if (server_.hasArg("effect")) {
    const String value = server_.arg("effect");
    bool numeric = value.length() > 0;
    for (size_t i = 0; i < value.length(); ++i) {
      if (!isdigit((unsigned char)value[i])) {
        numeric = false;
        break;
      }
    }
    if (numeric) {
      app_->setEffect((uint8_t)value.toInt());
    } else {
      app_->setEffectByName(value.c_str());
    }
  }

  if (server_.hasArg("brightness")) {
    app_->setBrightness((uint8_t)argUint("brightness", 0, 0, 255));
  }
  if (server_.hasArg("speed")) {
    app_->setSpeed((uint8_t)argUint("speed", 0, 0, 255));
  }
  if (server_.hasArg("scale")) {
    app_->setScale((uint8_t)argUint("scale", 0, 0, 100));
  }

  if (server_.hasArg("current_limit")) {
    app_->setCurrentLimit(
        argUint("current_limit", cfg::kDefaultCurrentLimit, 0, cfg::kMaxCurrentLimit));
  }

  if (wantsJson()) {
    sendState();
  } else {
    redirectHome();
  }
}

void WebService::handleMatrix() {
  const uint8_t width =
      (uint8_t)argUint("width", settings_->data.matrixWidth, 1, cfg::kMaxWidth);
  const uint8_t height =
      (uint8_t)argUint("height", settings_->data.matrixHeight, 1, cfg::kMaxHeight);
  const uint8_t type = (uint8_t)argUint("type", settings_->data.matrixType, 0, 1);
  const uint8_t angle = (uint8_t)argUint("angle", settings_->data.matrixAngle, 0, 3);
  const uint8_t direction =
      (uint8_t)argUint("direction", settings_->data.matrixDirection, 0, 3);

  if (!app_->setMatrixConfig(width, height, type, angle, direction)) {
    json_.clear();
    json_["ok"] = false;
    json_["error"] = "matrix";
    const size_t length = serializeJson(json_, out_, sizeof(out_));
    if (length == 0) {
      server_.send(400, "application/json", "{\"ok\":false}");
    } else {
      server_.sendHeader("Cache-Control", "no-store");
      server_.send(400, "application/json", out_);
    }
    return;
  }

  sendState();
}

void WebService::handleWifi() {
  String ssid = server_.arg("ssid");
  String pass = server_.arg("password");
  ssid.trim();

  if (ssid.length() == 0) {
    json_.clear();
    json_["ok"] = false;
    json_["error"] = "ssid";
    sendJson(json_);
    return;
  }

  const bool same = ssid == String(settings_->data.wifiSsid);
  ssid.toCharArray(settings_->data.wifiSsid, sizeof(settings_->data.wifiSsid));
  if (!same || pass.length() > 0) {
    pass.toCharArray(settings_->data.wifiPass, sizeof(settings_->data.wifiPass));
    settings_->data.wifiUseSdk = 0;
  }
  settings_->saveNow();
  app_->requestRestart(900);

  json_.clear();
  json_["ok"] = true;
  json_["reboot"] = true;
  sendJson(json_);
}

void WebService::handleMqtt() {
  settings_->data.mqttEnabled = server_.hasArg("enabled") ? 1 : 0;

  String host = server_.arg("host");
  host.trim();
  host.toCharArray(settings_->data.mqttHost, sizeof(settings_->data.mqttHost));
  if (settings_->data.mqttHost[0] == '\0') {
    settings_->data.mqttEnabled = 0;
  }

  int port = server_.arg("port").toInt();
  if (port <= 0 || port > 65535) port = 1883;
  settings_->data.mqttPort = (uint16_t)port;

  String user = server_.arg("user");
  user.toCharArray(settings_->data.mqttUser, sizeof(settings_->data.mqttUser));

  String pass = server_.arg("pass");
  if (pass.length() > 0) {
    pass.toCharArray(settings_->data.mqttPass, sizeof(settings_->data.mqttPass));
  }

  String device = server_.arg("device");
  device.trim();
  device.toCharArray(settings_->data.mqttDeviceId, sizeof(settings_->data.mqttDeviceId));
  Settings::sanitizeDeviceId(settings_->data.mqttDeviceId);

  settings_->data.mqttDiscovery = server_.hasArg("discovery") ? 1 : 0;

  app_->applyMqttSettings();

  json_.clear();
  json_["ok"] = true;
  sendJson(json_);
}

void WebService::handleSystem() {
  bool reboot = false;

  if (server_.hasArg("hostname")) {
    reboot = app_->setHostname(server_.arg("hostname").c_str()) || reboot;
  }

  if (server_.hasArg("current_limit")) {
    app_->setCurrentLimit(
        argUint("current_limit", settings_->data.currentLimit, 0, cfg::kMaxCurrentLimit));
  }

  if (server_.hasArg("ota_clear")) {
    reboot = app_->setOtaPassword(nullptr, true) || reboot;
  } else if (server_.hasArg("ota_pass")) {
    const String pass = server_.arg("ota_pass");
    // Пустое поле — «оставить текущий пароль», сброс только через ota_clear.
    if (pass.length() > 0) {
      reboot = app_->setOtaPassword(pass.c_str(), false) || reboot;
    }
  }

  // Лимит тока сохраняем сразу: App::setCurrentLimit пишет настройки с задержкой.
  settings_->saveNow();
  if (reboot) app_->requestRestart(900);

  json_.clear();
  json_["ok"] = true;
  json_["reboot"] = reboot;
  sendJson(json_);
}

void WebService::handleReboot() {
  settings_->saveNow();
  app_->requestRestart(600);
  json_.clear();
  json_["ok"] = true;
  sendJson(json_);
}

void WebService::handleReset() {
  app_->factoryReset();
  json_.clear();
  json_["ok"] = true;
  sendJson(json_);
}

void WebService::handleTest() {
  app_->startMatrixTest();
  json_.clear();
  json_["ok"] = true;
  sendJson(json_);
}

void WebService::handleOtaUpload() {
  HTTPUpload& upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    uploadError_ = false;
    ota_->beginUpload();
    size_t size = upload.contentLength ? upload.contentLength : ESP.getFreeSketchSpace();
    if (!Update.begin(size)) {
      uploadError_ = true;
      Serial.println("OTA: Update.begin failed");
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!uploadError_ && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      uploadError_ = true;
      Serial.println("OTA: Update.write failed");
    }
    ota_->setProgress(Update.progress(), Update.size());
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!uploadError_) {
      uploadError_ = !Update.end(true);
    }
    ota_->endUpload(!uploadError_);
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    uploadError_ = true;
    Update.end(false);
    ota_->endUpload(false);
  }
}

void WebService::handleOtaDone() {
  const bool ok = !uploadError_ && !Update.hasError();
  server_.sendHeader("Connection", "close");
  server_.send(ok ? 200 : 500, "text/plain", ok ? "OK" : "FAIL");
  if (ok) {
    app_->requestRestart(1000);
  } else {
    ota_->endUpload(false);
  }
}

void WebService::handleNotFound() {
  if (wifi_->isPortal() && server_.method() == HTTP_GET) {
    redirectHome();
    return;
  }
  server_.send(404, "text/plain", "Not found");
}

void WebService::handleCaptive() {
  redirectHome();
}

