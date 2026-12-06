#pragma once

#include <Arduino.h>
#include <DNSServer.h>
#include <ESP8266WiFi.h>

class Settings;

class WifiService {
 public:
  void begin(Settings& settings);
  void tick(uint32_t now);

  bool isConnected() const;
  bool isPortal() const { return portal_; }
  String modeString() const;
  String ssid() const;
  String ip() const;
  int32_t rssi() const;

  void startScan();
  bool scanRunning() const;
  int16_t scanCount() const;
  String scanSsid(uint8_t index) const;
  int32_t scanRssi(uint8_t index) const;
  bool scanEncrypted(uint8_t index) const;

  void startPortal();
  void stopPortal();

 private:
  Settings* settings_ = nullptr;
  DNSServer dns_;
  bool portal_ = false;
  bool usingSdk_ = false;
  bool mdnsStarted_ = false;
  bool wasConnected_ = false;
  uint32_t connectStarted_ = 0;
  uint32_t lastRetry_ = 0;
  uint32_t portalStarted_ = 0;

  void onConnected(uint32_t now);
  void beginMdns();
};
