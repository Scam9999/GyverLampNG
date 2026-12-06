#include "net/WifiService.h"

#include <ESP8266mDNS.h>

#include "Config.h"
#include "core/Settings.h"

void WifiService::begin(Settings& settings) {
  settings_ = &settings;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(settings_->data.hostname);
  WiFi.setAutoReconnect(false);

  if (settings_->data.wifiSsid[0] != '\0' && !settings_->data.wifiUseSdk) {
    usingSdk_ = false;
    WiFi.begin(settings_->data.wifiSsid, settings_->data.wifiPass);
  } else {
    // Первый запуск после старой прошивки: пробуем сохранённые SDK-креда
    usingSdk_ = true;
    WiFi.begin();
  }

  connectStarted_ = millis();
  lastRetry_ = connectStarted_;
  Serial.printf("Wi-Fi: connect to '%s' (%s)\n", settings_->data.wifiSsid,
                usingSdk_ ? "SDK credentials" : "settings");
}

void WifiService::beginMdns() {
  if (mdnsStarted_) return;
  if (MDNS.begin(settings_->data.hostname)) {
    MDNS.addService("http", "tcp", cfg::kHttpPort);
    mdnsStarted_ = true;
    Serial.printf("mDNS: http://%s.local\n", settings_->data.hostname);
  } else {
    Serial.println("mDNS: begin failed");
  }
}

void WifiService::onConnected(uint32_t now) {
  if (usingSdk_) {
    const String current = WiFi.SSID();
    if (current.length() > 0 && current != settings_->data.wifiSsid) {
      current.toCharArray(settings_->data.wifiSsid, sizeof(settings_->data.wifiSsid));
      settings_->markDirty(now);
    }
  }
  beginMdns();
  Serial.printf("Wi-Fi: connected, IP %s, RSSI %d dBm\n", WiFi.localIP().toString().c_str(),
                (int)WiFi.RSSI());
}

void WifiService::tick(uint32_t now) {
  if (mdnsStarted_) MDNS.update();

  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected_) {
      wasConnected_ = true;
      onConnected(now);
    }
    if (portal_) stopPortal();
    return;
  }

  if (wasConnected_) {
    wasConnected_ = false;
    connectStarted_ = now;
    lastRetry_ = now;
  }

  if (!portal_) {
    if ((uint32_t)(now - connectStarted_) >= cfg::kWifiConnectTimeoutMs) {
      startPortal();
    } else if ((uint32_t)(now - lastRetry_) >= cfg::kWifiRetryMs) {
      lastRetry_ = now;
      WiFi.reconnect();
    }
  } else {
    dns_.processNextRequest();
    if ((uint32_t)(now - portalStarted_) >= cfg::kWifiPortalRetryMs) {
      portalStarted_ = now;
      WiFi.reconnect();
    }
  }
}

void WifiService::startPortal() {
  if (portal_) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(cfg::kApSsid, cfg::kApPass);
  dns_.start(53, "*", WiFi.softAPIP());
  portal_ = true;
  portalStarted_ = millis();
  beginMdns();
  Serial.printf("Wi-Fi: portal '%s' at http://%s/\n", cfg::kApSsid,
                WiFi.softAPIP().toString().c_str());
}

void WifiService::stopPortal() {
  if (!portal_) return;
  dns_.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  portal_ = false;
  Serial.println("Wi-Fi: portal stopped");
}

bool WifiService::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

String WifiService::modeString() const {
  if (portal_ && isConnected()) return "AP+STA";
  if (portal_) return "AP";
  if (isConnected()) return "STA";
  return "OFF";
}

String WifiService::ssid() const {
  if (isConnected()) return WiFi.SSID();
  if (portal_) return cfg::kApSsid;
  return settings_ ? String(settings_->data.wifiSsid) : String();
}

String WifiService::ip() const {
  if (isConnected()) return WiFi.localIP().toString();
  if (portal_) return WiFi.softAPIP().toString();
  return String();
}

int32_t WifiService::rssi() const {
  return isConnected() ? WiFi.RSSI() : 0;
}

void WifiService::startScan() {
  if (WiFi.scanComplete() == -1) return;
  WiFi.scanNetworks(true, false);
}

bool WifiService::scanRunning() const {
  return WiFi.scanComplete() == -1;
}

int16_t WifiService::scanCount() const {
  const int16_t count = WiFi.scanComplete();
  return count > 0 ? count : 0;
}

String WifiService::scanSsid(uint8_t index) const {
  return WiFi.SSID(index);
}

int32_t WifiService::scanRssi(uint8_t index) const {
  return WiFi.RSSI(index);
}

bool WifiService::scanEncrypted(uint8_t index) const {
  return WiFi.encryptionType(index) != ENC_TYPE_NONE;
}
