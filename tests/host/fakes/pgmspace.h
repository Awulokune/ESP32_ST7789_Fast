#ifndef TEST_PGMSPACE_H
#define TEST_PGMSPACE_H
#include <cstdint>
#define pgm_read_byte(address) (*reinterpret_cast<const uint8_t *>(address))
#define pgm_read_word(address) (*reinterpret_cast<const uint16_t *>(address))
#endif
