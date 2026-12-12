#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H
#include <cstdint>
using std::int8_t;
using std::int16_t;
using std::uint8_t;
using std::uint16_t;
using std::uint32_t;
using std::uint64_t;
typedef bool boolean;
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define PROGMEM
inline void pinMode(int8_t, int) {}
inline void digitalWrite(int8_t, int) {}
inline void delay(uint32_t) {}
inline uint32_t ledcSetup(uint8_t, double, uint8_t) { return 1; }
inline void ledcAttachPin(uint8_t, uint8_t) {}
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
inline bool ledcWrite(uint8_t, uint32_t) { return true; }
inline bool ledcAttach(uint8_t, uint32_t, uint8_t) { return true; }
#else
inline void ledcWrite(uint8_t, uint32_t) {}
#endif
#endif
