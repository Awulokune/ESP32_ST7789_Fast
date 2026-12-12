#ifndef TEST_SPI_H
#define TEST_SPI_H
#include <vector>
#include "Arduino.h"
#define MSBFIRST 1
#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3

class SPISettings {
 public:
  SPISettings(uint32_t, uint8_t, uint8_t) {}
};

class SPIClass {
 public:
  std::vector<uint8_t> bytes;
  uint32_t begins = 0;
  uint32_t ends = 0;
  uint32_t bulkCalls = 0;
  void begin(int8_t, int8_t, int8_t, int8_t) {}
  void end() {}
  void beginTransaction(const SPISettings &) { ++begins; }
  void endTransaction() { ++ends; }
  uint8_t transfer(uint8_t value) { bytes.push_back(value); return 0; }
  uint16_t transfer16(uint16_t value) {
    transfer(static_cast<uint8_t>(value >> 8));
    transfer(static_cast<uint8_t>(value));
    return 0;
  }
  void transferBytes(uint8_t *data, uint8_t *, uint32_t length) {
    ++bulkCalls;
    for (uint32_t i = 0; i < length; ++i) transfer(data[i]);
  }
};

extern SPIClass SPI;
#endif
