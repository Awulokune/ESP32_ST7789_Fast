# Changelog

## 2.0.0

- Corrected pixel address windows, clipping for primitives and images, and source offsets for clipped images.
- Reworked SPI transactions and removed unconditional CS-low behavior; supports grounded or GPIO-controlled CS.
- Added configurable SPI mode/frequency, display dimensions/offsets, bounded chunked bulk transfers, and optional Core 2.x/3.x LEDC backlight PWM.
- Added host regression tests, visual graphics tests, DMA/backlight examples, and an on-device benchmark.
- Documented that bulk transfers are synchronous and that panel offsets/init sequences remain module-dependent.
