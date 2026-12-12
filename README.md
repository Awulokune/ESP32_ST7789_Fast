# ESP32_ST7789_Fast

A lightweight RGB565 graphics library for ST7789 SPI displays on classic ESP32 boards. It inherits from Adafruit_GFX and keeps the original drawing and display-control API while adding clipping, configurable SPI settings, optional chunked bulk transfers, and optional PWM backlight control.

## Supported hardware and dependencies

- ESP32-WROOM / ESP32 DevKit with Arduino-ESP32 Core 2.x or 3.x
- ST7789 SPI modules, including 240×240 and 240×320 panels
- Arduino SPI and **Adafruit GFX Library**
- RGB565 pixel data

Install **Adafruit GFX Library** from the Arduino Library Manager, then install this repository as a ZIP library, or clone it into your Arduino `libraries/ESP32_ST7789_Fast` directory. No additional runtime dependencies are introduced.

## Wiring

| Display signal | ESP32 default | Library setting |
|---|---:|---|
| VCC / GND | Appropriate module supply / GND | Check module voltage requirements |
| SCLK / SCL | GPIO 18 | Constructor SCLK or `setSPIPins()` |
| MOSI / SDA | GPIO 23 | Constructor MOSI or `setSPIPins()` |
| DC | GPIO 2 | Constructor first argument |
| RESET | GPIO 4 | Constructor second argument; `-1` if unused |
| CS | GPIO 5 or GND | Constructor third argument; `-1` for grounded/unused CS |
| Backlight | GPIO 15 or module supply | Optional `configureBacklight()` |

Use a common ground. Many modules label MOSI as SDA; this is SPI data, not I²C. GPIO defaults are examples, not requirements. Set CS to `-1` for hardware-grounded CS or provide a GPIO for software-controlled CS. The library no longer forces CS low.

## Basic use

```cpp
#include <ESP32_ST7789_Fast.h>

ESP32_ST7789_Fast tft(2, 4, -1, 18, 23);

void setup() {
  tft.init(240, 240);  // use (240, 320) for a 240x320 panel
  tft.setRotation(0);
  tft.fillScreen(BLACK);
  tft.fillRect(20, 20, 100, 50, BLUE);
  tft.drawPixel(10, 10, WHITE);
}

void loop() {}
```

`init()` and `begin()` retain the original 240×240 default. The 240×240 default applies a common 80-row offset in rotations 0/1; other dimensions default to zero offsets. Modules vary, so adjust the offset if needed:

```cpp
tft.setDisplayOffset(0, 80);
```

Configure custom offsets after `init()`. Rotation values are 0–3; odd rotations swap the logical width and height. The standard init sequence is suitable for common ST7789 modules but some boards need a module-specific init sequence or inversion setting.

## SPI configuration

The conservative default is 10 MHz, SPI mode 3, MSB first. Configure before drawing:

```cpp
tft.setSPIFrequency(20000000); // accepted range: 1–40 MHz
tft.setSPIMode(SPI_MODE3);     // modes 0–3
tft.setSPIPins(18, 23);        // SCLK, MOSI; preferably before init()
```

The safe clock limit depends on wiring, module layout, and ESP32 board. Increase it only after checking display stability. `setSPIPins()` updates the SPI peripheral if called after initialization.

## DMA / bulk transfer mode

```cpp
tft.setDMAEnabled(true);
```

Disabled by default. When enabled, image and solid-color transfers are staged in a fixed, 4-byte-aligned buffer and sent using Arduino-ESP32 `SPI.transferBytes()`. The default buffer size is 128 bytes per display instance and can be overridden before including the library with `ESP32_ST7789_DMA_BUFFER_SIZE` (a multiple of 4, minimum 4). On supported ESP32 core/SPI configurations this uses the SPI driver's DMA-capable bulk path; otherwise the core may use its fallback. Transfers are **synchronous**: the function returns only after the SPI call completes, so the buffer is never reused while in flight. This is not an asynchronous DMA queue and does not guarantee lower latency for small drawing operations.

## Backlight PWM and controller brightness

These are separate controls:

```cpp
if (tft.configureBacklight(15, 5000, 8)) { // GPIO, PWM Hz, resolution bits
  tft.setBacklightBrightness(70);          // percentage, 0–100
}
```

The library uses the pin-based LEDC API on Arduino-ESP32 Core 3.x and the channel API on Core 2.x. Core 2.x defaults to LEDC channel 7; choose a different channel with the fourth `configureBacklight()` argument if your sketch uses it. No backlight pin is required. `setBrightness()` writes the ST7789 controller brightness register and does not control physical LED backlight intensity.

## Image rendering

RAM images are row-major RGB565:

```cpp
uint16_t pixels[4] = { RED, GREEN, BLUE, WHITE };
tft.drawImage(10, 10, 2, 2, pixels);
```

Flash images use `drawImageF(x, y, w, h, data)` with pixel data in PROGMEM. The convenience overload `drawImageF(x, y, data)` expects a PROGMEM header of two `uint16_t` values (`width`, `height`) followed by the pixel data. Both paths clip to the display and preserve source offsets for partially visible images. They stream rows without allocating a full-image copy; there is no transparency/key-color mode.

## Tests and examples

- `examples/GraphicsTest`: visual boundary, clipping, color, RAM/PROGMEM image, rotation, and 240×240/240×320 test (set `TFT_WIDTH`/`TFT_HEIGHT`).
- `examples/Benchmark`: on-device elapsed time, bytes/s, and fill FPS; compares bulk mode off/on without fabricating expected results.
- `examples/DMA`: opt-in bulk transfer example.
- `examples/BacklightPWM`: optional physical backlight PWM example.
- `sh tests/host/run.sh`: host regression tests with mocked Arduino/SPI and Adafruit_GFX APIs. It checks address windows, clipping, source-image offsets, colors, rotation dimensions, balanced transactions, transfer chunks, and Core 2/3 LEDC code paths. These are **compile-time/host logic tests**, not proof of display or DMA hardware behavior.

For hardware validation, compile and upload `GraphicsTest`, visually inspect each edge and rotation, then run `Benchmark` over serial at 115200 baud. Repeat at each intended SPI frequency and with DMA option both disabled and enabled. Record the board, panel, frequency, option state, and measured times when comparing results.

## Known limitations

- No physical display or backlight hardware is included; hardware tests and benchmark measurements must be run by the user.
- ST7789 modules differ in visible-area offsets, inversion, and power-on requirements; use `setDisplayOffset()` and adapt initialization for unusual panels.
- The bulk/DMA option is synchronous, uses bounded staging memory, and relies on the Arduino-ESP32 SPI driver's capabilities. It does not expose an asynchronous DMA completion API.
- Only RGB565 source images are supported; transparent image compositing is not implemented.
