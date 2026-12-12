// Fast ST7789 IPS SPI display library for ESP32.
// (c) 2019-20 by Pawel A. Hernik

#ifndef _ESP32_ST7789_FAST_H_
#define _ESP32_ST7789_FAST_H_

#include "Arduino.h"
#include "Print.h"
#include <Adafruit_GFX.h>
#include <pgmspace.h>

#ifndef ESP32_ST7789_DMA_BUFFER_SIZE
#define ESP32_ST7789_DMA_BUFFER_SIZE 128
#endif

static_assert(ESP32_ST7789_DMA_BUFFER_SIZE >= 4 &&
              ESP32_ST7789_DMA_BUFFER_SIZE % 4 == 0,
              "ESP32_ST7789_DMA_BUFFER_SIZE must be a positive multiple of 4");

#define ST7789_TFTWIDTH  240
#define ST7789_TFTHEIGHT 240

#define RGBto565(r,g,b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
#define RGBIto565(r,g,b,i) ((((((r)*(i))/255) & 0xF8) << 8) | ((((g)*(i)/255) & 0xFC) << 3) | ((((b)*(i)/255) & 0xFC) >> 3))

#define BLACK   0x0000
#define BLUE    0x001F
#define RED     0xF800
#define GREEN   0x07E0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define YELLOW  0xFFE0
#define WHITE   0xFFFF

#define GREY  RGBto565(128,128,128)
#define LGREY RGBto565(160,160,160)
#define DGREY RGBto565( 80, 80, 80)
#define LBLUE RGBto565(100,100,255)
#define DBLUE RGBto565(  0,  0,128)

class ESP32_ST7789_Fast : public Adafruit_GFX {
 public:
  ESP32_ST7789_Fast(int8_t DC, int8_t RST, int8_t CS = -1,
                    int8_t SCLK = 18, int8_t MOSI = 23);

  void init(uint16_t width, uint16_t height);
  void begin() { init(ST7789_TFTWIDTH, ST7789_TFTHEIGHT); }
  void init() { begin(); }
  // Coordinates are inclusive; each drawing method clips to the active bounds.
  void setAddrWindow(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye);
  void pushColor(uint16_t color);
  void fillScreen(uint16_t color = BLACK);
  void clearScreen() { fillScreen(BLACK); }
  void cls() { fillScreen(BLACK); }
  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
  void drawImage(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *img);
  void drawImageF(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *img16);
  void drawImageF(int16_t x, int16_t y, const uint16_t *img16) {
    if (img16) drawImageF(x, y, pgm_read_word(img16), pgm_read_word(img16 + 1), img16 + 3);
  }
  void setRotation(uint8_t r);
  void invertDisplay(boolean mode);
  void partialDisplay(boolean mode);
  void sleepDisplay(boolean mode);
  void enableDisplay(boolean mode);
  void idleDisplay(boolean mode);
  void resetDisplay();
  void setScrollArea(uint16_t tfa, uint16_t bfa);
  void setScroll(uint16_t vsp);
  void setPartArea(uint16_t sr, uint16_t er);
  void setBrightness(uint8_t br);
  void powerSave(uint8_t mode);

  void setSPIFrequency(uint32_t frequency);
  void setSPIMode(uint8_t mode);
  void setSPIPins(int8_t SCLK, int8_t MOSI);
  // Adjust for module-specific visible-area offsets.
  void setDisplayOffset(uint16_t x, uint16_t y);
  // Uses synchronous, bounded SPI bulk transfers; disabled by default.
  void setDMAEnabled(bool enabled);
  bool isDMAEnabled() const { return dmaEnabled; }
  bool configureBacklight(int8_t pin, uint32_t frequency = 5000,
                          uint8_t resolution = 8, uint8_t channel = 7);
  // This controls physical backlight PWM, unlike setBrightness().
  bool setBacklightBrightness(uint8_t percent);

  uint16_t Color565(uint8_t r, uint8_t g, uint8_t b);
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return Color565(r, g, b); }
  void rgbWheel(int idx, uint8_t *_r, uint8_t *_g, uint8_t *_b);
  uint16_t rgbWheel(int idx);

 protected:
  uint16_t _colstart, _rowstart, _xstart, _ystart;

  void displayInit(const uint8_t *addr);
  void writeSPI(uint8_t value);
  void writeCmd(uint8_t command);
  void writeData(uint8_t data);
  void writeData16(uint16_t data);
  void commonST7789Init(const uint8_t *cmdList);
  void beginWrite();
  void endWrite();
  void writeAddrWindow(int32_t xs, int32_t ys, int32_t xe, int32_t ye);
  void writeSolidColor(uint16_t color, uint32_t count);
  void writeImagePixels(const uint16_t *image, uint32_t count, bool inFlash);

 private:
  int8_t csPin, dcPin, rstPin, sclkPin, mosiPin;
  uint32_t spiFrequency;
  uint8_t spiMode;
  uint16_t nativeWidth, nativeHeight;
  bool dmaEnabled;
  bool initialized;
  int8_t backlightPin;
  uint8_t backlightResolution, backlightChannel;
  alignas(4) uint8_t transferBuffer[ESP32_ST7789_DMA_BUFFER_SIZE];
};

#endif
