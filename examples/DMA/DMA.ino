#include <ESP32_ST7789_Fast.h>

ESP32_ST7789_Fast tft(2, 4, -1, 18, 23);

void setup() {
  tft.init(240, 240);
  tft.setSPIFrequency(20000000);
  tft.setDMAEnabled(true);  // Chunked SPI bulk transfer; completion is synchronous.
  tft.fillScreen(BLACK);
  tft.fillRect(20, 20, 200, 200, BLUE);
}

void loop() {}
