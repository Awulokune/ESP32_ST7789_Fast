#include <ESP32_ST7789_Fast.h>

ESP32_ST7789_Fast tft(2, 4, -1, 18, 23);
static uint16_t image[64 * 64];
static const uint32_t SPI_FREQUENCY = 10000000;

static void report(const char *label, uint32_t elapsed, uint32_t bytes) {
  Serial.print(label);
  Serial.print(": ");
  Serial.print(elapsed);
  Serial.print(" us, ");
  Serial.print(elapsed ? (static_cast<uint64_t>(bytes) * 1000000ULL) / elapsed : 0);
  Serial.println(" bytes/s");
}

static void runBenchmarks() {
  uint32_t start = micros();
  tft.fillScreen(BLACK);
  uint32_t elapsed = micros() - start;
  const uint32_t screenBytes = static_cast<uint32_t>(tft.width()) * tft.height() * 2;
  report("Full-screen fill", elapsed, screenBytes);
  Serial.print("  FPS: ");
  Serial.println(elapsed ? 1000000UL / elapsed : 0);

  start = micros();
  for (int i = 0; i < 1000; ++i) tft.drawPixel(i % tft.width(), i % tft.height(), WHITE);
  report("1000 pixels", micros() - start, 2000);

  start = micros();
  for (int y = 0; y < 100; ++y) tft.drawFastHLine(0, y, tft.width(), RED);
  report("100 horizontal lines", micros() - start,
         static_cast<uint32_t>(100) * tft.width() * 2);

  start = micros();
  for (int x = 0; x < 100; ++x) tft.drawFastVLine(x, 0, tft.height(), GREEN);
  report("100 vertical lines", micros() - start,
         static_cast<uint32_t>(100) * tft.height() * 2);

  start = micros();
  for (int i = 0; i < 100; ++i) tft.fillRect(i, i, 80, 60, BLUE);
  report("100 rectangles", micros() - start, 100UL * 80 * 60 * 2);

  start = micros();
  tft.drawImage(10, 10, 64, 64, image);
  report("RGB565 RAM image", micros() - start, sizeof(image));
}

void setup() {
  Serial.begin(115200);
  tft.init(240, 240);
  tft.setSPIFrequency(SPI_FREQUENCY);
  for (uint32_t i = 0; i < 64 * 64; ++i) image[i] = tft.rgbWheel(i & 0x1FF);

  Serial.println("ESP32_ST7789_Fast benchmark (hardware measurement)");
  Serial.print("Resolution: "); Serial.print(tft.width()); Serial.print('x'); Serial.println(tft.height());
  Serial.print("SPI frequency: "); Serial.print(SPI_FREQUENCY); Serial.println(" Hz, mode 3");
  tft.setDMAEnabled(false);
  Serial.println("DMA option: disabled");
  runBenchmarks();
  tft.setDMAEnabled(true);
  Serial.println("DMA option: enabled (synchronous chunked transfer)");
  runBenchmarks();
}

void loop() {}
