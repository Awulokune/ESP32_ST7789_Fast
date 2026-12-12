// Fast ST7789 IPS SPI display library for ESP32.
// (c) 2019-20 by Pawel A. Hernik

#include "ESP32_ST7789_Fast.h"
#include <SPI.h>

#if (defined(ESP32) || defined(ARDUINO_ARCH_ESP32)) && defined(__has_include)
#if __has_include(<esp_arduino_version.h>)
#include <esp_arduino_version.h>
#endif
#endif

#define ST7789_SWRESET 0x01
#define ST7789_SLPIN   0x10
#define ST7789_SLPOUT  0x11
#define ST7789_PTLON   0x12
#define ST7789_NORON   0x13
#define ST7789_INVOFF  0x20
#define ST7789_INVON   0x21
#define ST7789_DISPOFF 0x28
#define ST7789_DISPON  0x29
#define ST7789_IDMOFF  0x38
#define ST7789_IDMON   0x39
#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C
#define ST7789_COLMOD  0x3A
#define ST7789_MADCTL  0x36
#define ST7789_PTLAR   0x30
#define ST7789_VSCRDEF 0x33
#define ST7789_VSCRSADD 0x37
#define ST7789_WRDISBV 0x51
#define ST7789_WRCTRLD 0x53
#define ST7789_POWSAVE 0xBC
#define ST7789_DLPOFFSAVE 0xBD

#define ST7789_MADCTL_MY 0x80
#define ST7789_MADCTL_MX 0x40
#define ST7789_MADCTL_MV 0x20

#define ST_CMD_DELAY 0x80

// The controller's RAM addressing is independent of the visible panel size.
static const uint8_t PROGMEM initCommands[] = {
  7,
  ST7789_SWRESET, ST_CMD_DELAY, 150,
  ST7789_SLPOUT, ST_CMD_DELAY, 255,
  ST7789_COLMOD, 1 + ST_CMD_DELAY, 0x55, 10,
  ST7789_MADCTL, 1, 0x00,
  ST7789_INVON, ST_CMD_DELAY, 10,
  ST7789_NORON, ST_CMD_DELAY, 10,
  ST7789_DISPON, ST_CMD_DELAY, 20
};

ESP32_ST7789_Fast::ESP32_ST7789_Fast(int8_t dc, int8_t rst, int8_t cs,
                                     int8_t sclk, int8_t mosi)
    : Adafruit_GFX(ST7789_TFTWIDTH, ST7789_TFTHEIGHT),
      _colstart(0), _rowstart(80), _xstart(0), _ystart(0),
      csPin(cs), dcPin(dc), rstPin(rst), sclkPin(sclk), mosiPin(mosi),
      spiFrequency(10000000), spiMode(SPI_MODE3),
      nativeWidth(ST7789_TFTWIDTH), nativeHeight(ST7789_TFTHEIGHT),
      dmaEnabled(false), initialized(false), backlightPin(-1),
      backlightResolution(8), backlightChannel(7) {}

void ESP32_ST7789_Fast::init(uint16_t width, uint16_t height) {
  if (width == 0 || height == 0 || width > 320 || height > 320) return;
  nativeWidth = width;
  nativeHeight = height;
  _colstart = 0;
  _rowstart = (width == 240 && height == 240) ? 80 : 0;
  _width = width;
  _height = height;

  commonST7789Init(nullptr);
  displayInit(initCommands);
  setRotation(2);
}

void ESP32_ST7789_Fast::beginWrite() {
  SPI.beginTransaction(SPISettings(spiFrequency, MSBFIRST, spiMode));
  if (csPin >= 0) digitalWrite(csPin, LOW);
}

void ESP32_ST7789_Fast::endWrite() {
  if (csPin >= 0) digitalWrite(csPin, HIGH);
  SPI.endTransaction();
}

void ESP32_ST7789_Fast::writeSPI(uint8_t value) {
  SPI.transfer(value);
}

void ESP32_ST7789_Fast::writeCmd(uint8_t command) {
  beginWrite();
  digitalWrite(dcPin, LOW);
  writeSPI(command);
  endWrite();
}

void ESP32_ST7789_Fast::writeData(uint8_t data) {
  beginWrite();
  digitalWrite(dcPin, HIGH);
  writeSPI(data);
  endWrite();
}

void ESP32_ST7789_Fast::writeData16(uint16_t data) {
  beginWrite();
  digitalWrite(dcPin, HIGH);
  SPI.transfer16(data);
  endWrite();
}

void ESP32_ST7789_Fast::displayInit(const uint8_t *addr) {
  if (!addr) return;
  uint8_t commands = pgm_read_byte(addr++);
  while (commands--) {
    writeCmd(pgm_read_byte(addr++));
    uint8_t argumentCount = pgm_read_byte(addr++);
    const bool delayAfter = (argumentCount & ST_CMD_DELAY) != 0;
    argumentCount &= static_cast<uint8_t>(~ST_CMD_DELAY);
    while (argumentCount--) writeData(pgm_read_byte(addr++));
    if (delayAfter) {
      uint16_t wait = pgm_read_byte(addr++);
      if (wait == 255) wait = 500;
      delay(wait);
    }
  }
}

void ESP32_ST7789_Fast::commonST7789Init(const uint8_t *cmdList) {
  pinMode(dcPin, OUTPUT);
  if (csPin >= 0) {
    pinMode(csPin, OUTPUT);
    digitalWrite(csPin, HIGH);
  }
  SPI.begin(sclkPin, -1, mosiPin, csPin);
  initialized = true;

  if (rstPin >= 0) {
    pinMode(rstPin, OUTPUT);
    digitalWrite(rstPin, HIGH);
    delay(50);
    digitalWrite(rstPin, LOW);
    delay(50);
    digitalWrite(rstPin, HIGH);
    delay(50);
  }
  if (cmdList) displayInit(cmdList);
}

void ESP32_ST7789_Fast::writeAddrWindow(int32_t xs, int32_t ys,
                                        int32_t xe, int32_t ye) {
  const uint32_t x0 = static_cast<uint32_t>(xs) + _xstart;
  const uint32_t x1 = static_cast<uint32_t>(xe) + _xstart;
  const uint32_t y0 = static_cast<uint32_t>(ys) + _ystart;
  const uint32_t y1 = static_cast<uint32_t>(ye) + _ystart;

  digitalWrite(dcPin, LOW);
  writeSPI(ST7789_CASET);
  digitalWrite(dcPin, HIGH);
  writeSPI(static_cast<uint8_t>(x0 >> 8));
  writeSPI(static_cast<uint8_t>(x0));
  writeSPI(static_cast<uint8_t>(x1 >> 8));
  writeSPI(static_cast<uint8_t>(x1));
  digitalWrite(dcPin, LOW);
  writeSPI(ST7789_RASET);
  digitalWrite(dcPin, HIGH);
  writeSPI(static_cast<uint8_t>(y0 >> 8));
  writeSPI(static_cast<uint8_t>(y0));
  writeSPI(static_cast<uint8_t>(y1 >> 8));
  writeSPI(static_cast<uint8_t>(y1));
  digitalWrite(dcPin, LOW);
  writeSPI(ST7789_RAMWR);
  digitalWrite(dcPin, HIGH);
}

void ESP32_ST7789_Fast::setAddrWindow(uint16_t xs, uint16_t ys,
                                      uint16_t xe, uint16_t ye) {
  if (xs > xe || ys > ye || xs >= _width || ys >= _height) return;
  if (xe >= _width) xe = _width - 1;
  if (ye >= _height) ye = _height - 1;
  beginWrite();
  writeAddrWindow(xs, ys, xe, ye);
  endWrite();
}

void ESP32_ST7789_Fast::pushColor(uint16_t color) {
  beginWrite();
  digitalWrite(dcPin, HIGH);
  SPI.transfer16(color);
  endWrite();
}

void ESP32_ST7789_Fast::writeSolidColor(uint16_t color, uint32_t count) {
  if (dmaEnabled) {
    const uint8_t high = static_cast<uint8_t>(color >> 8);
    const uint8_t low = static_cast<uint8_t>(color);
    for (uint32_t i = 0; i < sizeof(transferBuffer); i += 2) {
      transferBuffer[i] = high;
      transferBuffer[i + 1] = low;
    }
    alignas(4) uint8_t receiveBuffer[sizeof(transferBuffer)];
    while (count) {
      uint32_t pixels = count;
      if (pixels > sizeof(transferBuffer) / 2) pixels = sizeof(transferBuffer) / 2;
      SPI.transferBytes(transferBuffer, receiveBuffer, pixels * 2);
      count -= pixels;
    }
    return;
  }
  while (count--) SPI.transfer16(color);
}

void ESP32_ST7789_Fast::writeImagePixels(const uint16_t *image,
                                         uint32_t count, bool inFlash) {
  if (!image || count == 0) return;
  if (dmaEnabled) {
    alignas(4) uint8_t receiveBuffer[sizeof(transferBuffer)];
    while (count) {
      uint32_t pixels = count;
      if (pixels > sizeof(transferBuffer) / 2) pixels = sizeof(transferBuffer) / 2;
      for (uint32_t i = 0; i < pixels; ++i) {
        const uint16_t color = inFlash ? pgm_read_word(image + i) : image[i];
        transferBuffer[i * 2] = static_cast<uint8_t>(color >> 8);
        transferBuffer[i * 2 + 1] = static_cast<uint8_t>(color);
      }
      SPI.transferBytes(transferBuffer, receiveBuffer, pixels * 2);
      image += pixels;
      count -= pixels;
    }
    return;
  }
  while (count--) {
    const uint16_t color = inFlash ? pgm_read_word(image) : *image;
    SPI.transfer16(color);
    ++image;
  }
}

void ESP32_ST7789_Fast::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  beginWrite();
  writeAddrWindow(x, y, x, y);
  writeSolidColor(color, 1);
  endWrite();
}

void ESP32_ST7789_Fast::drawFastVLine(int16_t x, int16_t y, int16_t h,
                                      uint16_t color) {
  if (h <= 0 || x < 0 || x >= _width) return;
  int32_t y0 = y;
  int32_t y1 = y0 + static_cast<int32_t>(h);
  if (y0 < 0) y0 = 0;
  if (y1 > _height) y1 = _height;
  if (y0 >= y1) return;
  beginWrite();
  writeAddrWindow(x, y0, x, y1 - 1);
  writeSolidColor(color, static_cast<uint32_t>(y1 - y0));
  endWrite();
}

void ESP32_ST7789_Fast::drawFastHLine(int16_t x, int16_t y, int16_t w,
                                      uint16_t color) {
  if (w <= 0 || y < 0 || y >= _height) return;
  int32_t x0 = x;
  int32_t x1 = x0 + static_cast<int32_t>(w);
  if (x0 < 0) x0 = 0;
  if (x1 > _width) x1 = _width;
  if (x0 >= x1) return;
  beginWrite();
  writeAddrWindow(x0, y, x1 - 1, y);
  writeSolidColor(color, static_cast<uint32_t>(x1 - x0));
  endWrite();
}

void ESP32_ST7789_Fast::fillScreen(uint16_t color) {
  fillRect(0, 0, static_cast<int16_t>(_width), static_cast<int16_t>(_height), color);
}

void ESP32_ST7789_Fast::fillRect(int16_t x, int16_t y, int16_t w, int16_t h,
                                 uint16_t color) {
  if (w <= 0 || h <= 0) return;
  int32_t x0 = x;
  int32_t y0 = y;
  int32_t x1 = x0 + static_cast<int32_t>(w);
  int32_t y1 = y0 + static_cast<int32_t>(h);
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > _width) x1 = _width;
  if (y1 > _height) y1 = _height;
  if (x0 >= x1 || y0 >= y1) return;
  const uint32_t pixels = static_cast<uint32_t>(x1 - x0) *
                          static_cast<uint32_t>(y1 - y0);
  beginWrite();
  writeAddrWindow(x0, y0, x1 - 1, y1 - 1);
  writeSolidColor(color, pixels);
  endWrite();
}

void ESP32_ST7789_Fast::drawImage(int16_t x, int16_t y, int16_t w, int16_t h,
                                  uint16_t *image) {
  if (!image || w <= 0 || h <= 0) return;
  const int32_t x0 = x;
  const int32_t y0 = y;
  const int32_t x1 = x0 + static_cast<int32_t>(w);
  const int32_t y1 = y0 + static_cast<int32_t>(h);
  const int32_t left = x0 < 0 ? 0 : x0;
  const int32_t top = y0 < 0 ? 0 : y0;
  const int32_t right = x1 > _width ? _width : x1;
  const int32_t bottom = y1 > _height ? _height : y1;
  if (left >= right || top >= bottom) return;

  const int32_t sourceX = left - x0;
  const int32_t sourceY = top - y0;
  const uint32_t visibleWidth = static_cast<uint32_t>(right - left);
  beginWrite();
  for (int32_t row = top; row < bottom; ++row) {
    const uint32_t sourceIndex = static_cast<uint32_t>(sourceY + row - top) *
                                 static_cast<uint32_t>(w) + sourceX;
    writeAddrWindow(left, row, right - 1, row);
    writeImagePixels(image + sourceIndex, visibleWidth, false);
  }
  endWrite();
}

void ESP32_ST7789_Fast::drawImageF(int16_t x, int16_t y, int16_t w, int16_t h,
                                   const uint16_t *image) {
  if (!image || w <= 0 || h <= 0) return;
  const int32_t x0 = x;
  const int32_t y0 = y;
  const int32_t x1 = x0 + static_cast<int32_t>(w);
  const int32_t y1 = y0 + static_cast<int32_t>(h);
  const int32_t left = x0 < 0 ? 0 : x0;
  const int32_t top = y0 < 0 ? 0 : y0;
  const int32_t right = x1 > _width ? _width : x1;
  const int32_t bottom = y1 > _height ? _height : y1;
  if (left >= right || top >= bottom) return;

  const int32_t sourceX = left - x0;
  const int32_t sourceY = top - y0;
  const uint32_t visibleWidth = static_cast<uint32_t>(right - left);
  beginWrite();
  for (int32_t row = top; row < bottom; ++row) {
    const uint32_t sourceIndex = static_cast<uint32_t>(sourceY + row - top) *
                                 static_cast<uint32_t>(w) + sourceX;
    writeAddrWindow(left, row, right - 1, row);
    writeImagePixels(image + sourceIndex, visibleWidth, true);
  }
  endWrite();
}

void ESP32_ST7789_Fast::setRotation(uint8_t rotationValue) {
  rotation = rotationValue & 3;
  if (rotation & 1) {
    _width = nativeHeight;
    _height = nativeWidth;
  } else {
    _width = nativeWidth;
    _height = nativeHeight;
  }
  switch (rotation) {
    case 0:
      _xstart = _colstart;
      _ystart = _rowstart;
      break;
    case 1:
      _xstart = _rowstart;
      _ystart = _colstart;
      break;
    default:
      _xstart = 0;
      _ystart = 0;
      break;
  }

  uint8_t madctl;
  switch (rotation) {
    case 0: madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MY; break;
    case 1: madctl = ST7789_MADCTL_MY | ST7789_MADCTL_MV; break;
    case 2: madctl = 0; break;
    default: madctl = ST7789_MADCTL_MX | ST7789_MADCTL_MV; break;
  }
  beginWrite();
  digitalWrite(dcPin, LOW);
  writeSPI(ST7789_MADCTL);
  digitalWrite(dcPin, HIGH);
  writeSPI(madctl);
  endWrite();
}

void ESP32_ST7789_Fast::setSPIFrequency(uint32_t frequency) {
  if (frequency >= 1000000 && frequency <= 40000000) spiFrequency = frequency;
}

void ESP32_ST7789_Fast::setSPIMode(uint8_t mode) {
  if (mode <= SPI_MODE3) spiMode = mode;
}

void ESP32_ST7789_Fast::setSPIPins(int8_t sclk, int8_t mosi) {
  sclkPin = sclk;
  mosiPin = mosi;
  if (initialized) {
    SPI.end();
    SPI.begin(sclkPin, -1, mosiPin, csPin);
  }
}

void ESP32_ST7789_Fast::setDisplayOffset(uint16_t x, uint16_t y) {
  const uint16_t maxDimension = nativeWidth > nativeHeight ? nativeWidth : nativeHeight;
  if (x + static_cast<uint32_t>(maxDimension) > 65536 ||
      y + static_cast<uint32_t>(maxDimension) > 65536) return;
  _colstart = x;
  _rowstart = y;
  setRotation(rotation);
}

void ESP32_ST7789_Fast::setDMAEnabled(bool enabled) {
  dmaEnabled = enabled;
}

void ESP32_ST7789_Fast::invertDisplay(boolean mode) {
  writeCmd(mode ? ST7789_INVON : ST7789_INVOFF);
}

void ESP32_ST7789_Fast::partialDisplay(boolean mode) {
  writeCmd(mode ? ST7789_PTLON : ST7789_NORON);
}

void ESP32_ST7789_Fast::sleepDisplay(boolean mode) {
  writeCmd(mode ? ST7789_SLPIN : ST7789_SLPOUT);
  delay(5);
}

void ESP32_ST7789_Fast::enableDisplay(boolean mode) {
  writeCmd(mode ? ST7789_DISPON : ST7789_DISPOFF);
}

void ESP32_ST7789_Fast::idleDisplay(boolean mode) {
  writeCmd(mode ? ST7789_IDMON : ST7789_IDMOFF);
}

void ESP32_ST7789_Fast::resetDisplay() {
  writeCmd(ST7789_SWRESET);
  delay(5);
}

void ESP32_ST7789_Fast::setScrollArea(uint16_t topFixed, uint16_t bottomFixed) {
  if (topFixed > 320 || bottomFixed > 320 ||
      static_cast<uint32_t>(topFixed) + bottomFixed > 320) return;
  const uint16_t scrollArea = 320 - topFixed - bottomFixed;
  writeCmd(ST7789_VSCRDEF);
  writeData16(topFixed);
  writeData16(scrollArea);
  writeData16(bottomFixed);
}

void ESP32_ST7789_Fast::setScroll(uint16_t start) {
  if (start >= 320) return;
  writeCmd(ST7789_VSCRSADD);
  writeData16(start);
}

void ESP32_ST7789_Fast::setPartArea(uint16_t start, uint16_t end) {
  if (start > end || end >= 320) return;
  writeCmd(ST7789_PTLAR);
  writeData16(start);
  writeData16(end);
}

void ESP32_ST7789_Fast::setBrightness(uint8_t brightness) {
  writeCmd(ST7789_WRCTRLD);
  writeData(0x04);
  writeCmd(ST7789_WRDISBV);
  writeData(brightness);
}

bool ESP32_ST7789_Fast::configureBacklight(int8_t pin, uint32_t frequency,
                                           uint8_t resolution, uint8_t channel) {
  if (pin < 0 || frequency == 0 || resolution == 0 || resolution > 16) return false;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcAttach(static_cast<uint8_t>(pin), frequency, resolution)) return false;
#else
  if (channel > 15 || ledcSetup(channel, frequency, resolution) == 0) {
    return false;
  }
  ledcAttachPin(static_cast<uint8_t>(pin), channel);
#endif
  backlightPin = pin;
  backlightResolution = resolution;
  backlightChannel = channel;
  return true;
}

bool ESP32_ST7789_Fast::setBacklightBrightness(uint8_t percent) {
  if (backlightPin < 0 || percent > 100) return false;
  const uint32_t maxDuty = (static_cast<uint32_t>(1) << backlightResolution) - 1;
  const uint32_t duty = (maxDuty * percent + 50) / 100;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcWrite(static_cast<uint8_t>(backlightPin), duty);
#else
  ledcWrite(backlightChannel, duty);
  return true;
#endif
}

void ESP32_ST7789_Fast::powerSave(uint8_t mode) {
  if (mode == 0) {
    writeCmd(ST7789_POWSAVE);
    writeData(0xEF);
    writeCmd(ST7789_DLPOFFSAVE);
    writeData(0xFF);
    return;
  }
  const uint8_t idle = (mode & 1) ? 0 : 1;
  const uint8_t normal = (mode & 2) ? 0 : 2;
  writeCmd(ST7789_POWSAVE);
  writeData(static_cast<uint8_t>(0xEC | normal | idle));
  if (mode & 4) {
    writeCmd(ST7789_DLPOFFSAVE);
    writeData(0xFE);
  }
}

uint16_t ESP32_ST7789_Fast::Color565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

void ESP32_ST7789_Fast::rgbWheel(int index, uint8_t *r, uint8_t *g, uint8_t *b) {
  if (!r || !g || !b) return;
  index &= 0x1FF;
  if (index < 85) {
    *r = 255; *g = index * 3; *b = 0;
  } else if (index < 170) {
    index -= 85; *r = 255 - index * 3; *g = 255; *b = 0;
  } else if (index < 255) {
    index -= 170; *r = 0; *g = 255; *b = index * 3;
  } else if (index < 340) {
    index -= 255; *r = 0; *g = 255 - index * 3; *b = 255;
  } else if (index < 425) {
    index -= 340; *r = index * 3; *g = 0; *b = 255;
  } else {
    index -= 425; *r = 255; *g = 0; *b = 255 - index * 3;
  }
}

uint16_t ESP32_ST7789_Fast::rgbWheel(int index) {
  uint8_t r, g, b;
  rgbWheel(index, &r, &g, &b);
  return RGBto565(r, g, b);
}
