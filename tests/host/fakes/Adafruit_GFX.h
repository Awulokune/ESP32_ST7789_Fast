#ifndef TEST_ADAFRUIT_GFX_H
#define TEST_ADAFRUIT_GFX_H
#include "Arduino.h"
class Adafruit_GFX {
 public:
  Adafruit_GFX(int16_t w, int16_t h) : WIDTH(w), HEIGHT(h), _width(w), _height(h), rotation(0) {}
  virtual ~Adafruit_GFX() {}
  virtual void drawPixel(int16_t, int16_t, uint16_t) = 0;
  virtual void drawFastVLine(int16_t, int16_t, int16_t, uint16_t) {}
  virtual void drawFastHLine(int16_t, int16_t, int16_t, uint16_t) {}
  virtual void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  virtual void setRotation(uint8_t) {}
  int16_t width() const { return _width; }
  int16_t height() const { return _height; }
 protected:
  const int16_t WIDTH, HEIGHT;
  int16_t _width, _height;
  uint8_t rotation;
};
#endif
