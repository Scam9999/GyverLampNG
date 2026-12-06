#pragma once

#include <Arduino.h>

class Settings;
class LedMatrix;

class OtaService {
 public:
  void begin(Settings& settings, LedMatrix& matrix);
  void tick();

  bool started() const { return started_; }
  bool active() const { return active_; }
  void beginUpload();
  void setProgress(size_t done, size_t total);
  void endUpload(bool ok);

 private:
  Settings* settings_ = nullptr;
  LedMatrix* matrix_ = nullptr;
  bool started_ = false;
  bool active_ = false;

  void drawProgress(size_t done, size_t total);
};
