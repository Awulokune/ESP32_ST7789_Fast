#!/bin/sh
set -eu
repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
test_dir="$repo_dir/tests/host"
binary=$(mktemp "${TMPDIR:-/tmp}/esp32-st7789-host-test.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
for core_major in 2 3; do
  c++ -std=c++11 -Wall -Wextra -Werror \
    -DESP_ARDUINO_VERSION_MAJOR="$core_major" \
    -I"$test_dir/fakes" -I"$repo_dir" \
    "$repo_dir/ESP32_ST7789_Fast.cpp" "$test_dir/driver_test.cpp" \
    -o "$binary"
  "$binary"
done
echo "Host driver tests passed for mocked Arduino-ESP32 core 2.x and 3.x APIs."
