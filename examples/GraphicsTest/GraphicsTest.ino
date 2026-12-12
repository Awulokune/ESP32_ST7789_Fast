// Visual hardware test. Select 240x320 by changing the dimensions below.
#include <ESP32_ST7789_Fast.h>

#define TFT_WIDTH 240
#define TFT_HEIGHT 240

ESP32_ST7789_Fast tft(2, 4, -1, 18, 23);

const uint16_t image[] PROGMEM = {
  4, 3,
  RED, GREEN, BLUE, WHITE, YELLOW, CYAN,
  MAGENTA, BLACK, LGREY, DGREY, LBLUE, DBLUE
};

void setup() {
  Serial.begin(115200);
  tft.init(TFT_WIDTH, TFT_HEIGHT);
  tft.setRotation(0);

  // RGB565 palette and full-screen/boundary checks.
  tft.fillScreen(BLACK);
  tft.drawFastHLine(0, 0, TFT_WIDTH, RED);
  tft.drawFastVLine(0, 0, TFT_HEIGHT, GREEN);
  tft.drawFastHLine(0, TFT_HEIGHT - 1, TFT_WIDTH, BLUE);
  tft.drawFastVLine(TFT_WIDTH - 1, 0, TFT_HEIGHT, WHITE);
  tft.drawPixel(1, 1, YELLOW);
  tft.drawPixel(TFT_WIDTH - 1, TFT_HEIGHT - 1, MAGENTA);

  // These must clip rather than wrap or write beyond the visible area.
  tft.drawFastHLine(-20, 20, 80, CYAN);
  tft.drawFastVLine(20, -20, 80, LGREY);
  tft.fillRect(-10, -10, 40, 40, RED);
  tft.fillRect(TFT_WIDTH - 10, TFT_HEIGHT - 10, 40, 40, BLUE);
  tft.drawImageF(-2, 30, image);

  // Same image API with a small RGB565 RAM image.
  static uint16_t ramImage[] = {
    RED, GREEN, BLUE, WHITE, YELLOW, CYAN
  };
  tft.drawImage(30, 30, 3, 2, ramImage);

  // Rotation bounds test: four numbered color blocks should remain on-screen.
  for (uint8_t rotation = 0; rotation < 4; ++rotation) {
    tft.setRotation(rotation);
    tft.fillScreen(BLACK);
    tft.fillRect(0, 0, 20, 20, RED);
    tft.fillRect(tft.width() - 20, 0, 20, 20, GREEN);
    tft.fillRect(0, tft.height() - 20, 20, 20, BLUE);
    tft.fillRect(tft.width() - 20, tft.height() - 20, 20, 20, WHITE);
    delay(500);
  }
  Serial.println("Visual checks sent; verify on the connected display.");
}

void loop() {}
