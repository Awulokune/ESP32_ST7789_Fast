#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "SPI.h"
#include "ESP32_ST7789_Fast.h"

SPIClass SPI;

static bool hasBytes(const std::vector<uint8_t> &actual,
                     const std::vector<uint8_t> &expected) {
  for (std::size_t start = 0; start + expected.size() <= actual.size(); ++start) {
    std::size_t i = 0;
    while (i < expected.size() && actual[start + i] == expected[i]) ++i;
    if (i == expected.size()) return true;
  }
  return false;
}

int main() {
  ESP32_ST7789_Fast tft(2, 4, 5, 18, 23);
  tft.init(240, 240);
  assert(tft.width() == 240 && tft.height() == 240);
  tft.init(240, 320);
  assert(tft.width() == 240 && tft.height() == 320);
  assert(tft.Color565(255, 0, 0) == RED);
  assert(tft.color565(0, 255, 0) == GREEN);
  tft.setSPIFrequency(20000000);
  tft.setSPIMode(SPI_MODE0);
  SPI.bytes.clear();
  SPI.begins = SPI.ends = SPI.bulkCalls = 0;

  tft.drawPixel(239, 319, 0x1234);
  const std::vector<uint8_t> pixelWindow = {
    0x2A, 0x00, 0xEF, 0x00, 0xEF,
    0x2B, 0x01, 0x3F, 0x01, 0x3F,
    0x2C, 0x12, 0x34
  };
  assert(hasBytes(SPI.bytes, pixelWindow));
  assert(SPI.begins == SPI.ends);

  SPI.bytes.clear();
  tft.setAddrWindow(2, 3, 2, 3);
  tft.pushColor(0x5678);
  assert(hasBytes(SPI.bytes, {0x2A, 0x00, 0x02, 0x00, 0x02}));
  assert(hasBytes(SPI.bytes, {0x2B, 0x00, 0x03, 0x00, 0x03}));
  assert(hasBytes(SPI.bytes, {0x56, 0x78}));
  assert(SPI.begins == SPI.ends);

  const std::size_t beforeInvalidPixel = SPI.bytes.size();
  tft.drawPixel(-1, 0, WHITE);
  tft.drawPixel(240, 0, WHITE);
  assert(SPI.bytes.size() == beforeInvalidPixel);

  SPI.bytes.clear();
  tft.drawFastHLine(-2, 1, 5, 0xABCD);
  const std::vector<uint8_t> clippedLine = {
    0x2A, 0x00, 0x00, 0x00, 0x02,
    0x2B, 0x00, 0x01, 0x00, 0x01,
    0x2C, 0xAB, 0xCD, 0xAB, 0xCD, 0xAB, 0xCD
  };
  assert(hasBytes(SPI.bytes, clippedLine));

  SPI.bytes.clear();
  tft.drawFastVLine(1, -2, 5, 0xCDEF);
  const std::vector<uint8_t> clippedVertical = {
    0x2A, 0x00, 0x01, 0x00, 0x01,
    0x2B, 0x00, 0x00, 0x00, 0x02,
    0x2C, 0xCD, 0xEF, 0xCD, 0xEF, 0xCD, 0xEF
  };
  assert(hasBytes(SPI.bytes, clippedVertical));

  SPI.bytes.clear();
  tft.fillRect(-2, -1, 4, 3, 0x55AA);
  const std::vector<uint8_t> clippedRect = {
    0x2A, 0x00, 0x00, 0x00, 0x01,
    0x2B, 0x00, 0x00, 0x00, 0x01,
    0x2C, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA
  };
  assert(hasBytes(SPI.bytes, clippedRect));

  uint16_t ramImage[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  SPI.bytes.clear();
  tft.drawImage(-1, -1, 3, 3, ramImage);
  assert(hasBytes(SPI.bytes, {0x00, 0x05, 0x00, 0x06}));
  assert(hasBytes(SPI.bytes, {0x00, 0x08, 0x00, 0x09}));

  const uint16_t flashImage[] PROGMEM = {1, 2, 3, 4};
  SPI.bytes.clear();
  tft.setDMAEnabled(true);
  tft.drawImageF(0, 0, 2, 2, flashImage);
  assert(SPI.bulkCalls > 0);
  assert(hasBytes(SPI.bytes, {0x00, 0x01, 0x00, 0x02}));
  assert(hasBytes(SPI.bytes, {0x00, 0x03, 0x00, 0x04}));
  assert(SPI.begins == SPI.ends);

  SPI.bytes.clear();
  SPI.bulkCalls = 0;
  tft.fillRect(0, 0, 100, 100, RED);
  assert(SPI.bulkCalls > 1);
  assert(SPI.bytes.size() == 11 + 100 * 100 * 2);

  tft.setRotation(1);
  assert(tft.width() == 320 && tft.height() == 240);
  tft.setRotation(2);
  assert(tft.width() == 240 && tft.height() == 320);
  assert(tft.configureBacklight(15, 5000, 8));
  assert(tft.setBacklightBrightness(50));
  assert(!tft.setBacklightBrightness(101));
  return 0;
}
