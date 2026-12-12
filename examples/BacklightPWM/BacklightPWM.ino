#include <ESP32_ST7789_Fast.h>

ESP32_ST7789_Fast tft(2, 4, -1, 18, 23);

void setup() {
  tft.init();
  // Optional: omit both calls when the module has no controllable backlight.
  if (tft.configureBacklight(15, 5000, 8)) {
    tft.setBacklightBrightness(70);
  }
}

void loop() {}
