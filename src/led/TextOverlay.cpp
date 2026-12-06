#include "led/TextOverlay.h"

#include <cstring>

namespace {

// 5x7, по одному байту на строку (младшие 5 бит).
const uint8_t kFont[11][7] PROGMEM = {
    {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110},  // 0
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},  // 1
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},  // 2
    {0b11111, 0b00010, 0b00100, 0b00010, 0b00001, 0b10001, 0b01110},  // 3
    {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},  // 4
    {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110},  // 5
    {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},  // 6
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000},  // 7
    {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},  // 8
    {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100},  // 9
    {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00110, 0b00110},  // .
};

int8_t glyphFor(char c) {
  if (c >= '0' && c <= '9') return (int8_t)(c - '0');
  if (c == '.') return 10;
  return -1;
}

}  // namespace

void TextOverlay::show(const char* text, uint32_t now) {
  if (!text) text = "";
  strncpy(text_, text, sizeof(text_) - 1);
  text_[sizeof(text_) - 1] = '\0';
  offset_ = 0;
  lastStep_ = now;
  active_ = text_[0] != '\0';
  redraw_ = active_;
}

bool TextOverlay::tick(uint32_t now, uint8_t matrixWidth) {
  if (!active_) return false;
  if ((uint32_t)(now - lastStep_) >= 100) {
    lastStep_ = now;
    ++offset_;
    redraw_ = true;
    const uint16_t textWidth = (uint16_t)strlen(text_) * 6;
    if (offset_ > textWidth + matrixWidth) {
      active_ = false;
    }
  }
  return active_;
}

void TextOverlay::render(LedMatrix& matrix) {
  redraw_ = false;
  matrix.clear();
  const uint8_t width = matrix.width();
  const uint8_t height = matrix.height();
  for (uint8_t i = 0; text_[i] != '\0'; ++i) {
    const int8_t glyph = glyphFor(text_[i]);
    if (glyph < 0) continue;
    const int16_t x0 = 1 + (int16_t)i * 6 - (int16_t)offset_;
    if (x0 > (int16_t)width - 5) continue;
    if (x0 + 4 < 0) continue;

    for (uint8_t row = 0; row < 7; ++row) {
      const uint8_t bits = pgm_read_byte(&kFont[glyph][row]);
      for (uint8_t col = 0; col < 5; ++col) {
        if (bits & (1 << (4 - col))) {
          const int16_t x = x0 + col;
          const uint8_t y = 1 + row;
          if (x >= 0 && x < width && y < height) {
            matrix.drawPixel((uint8_t)x, y, CRGB::Green);
          }
        }
      }
    }
  }
}
