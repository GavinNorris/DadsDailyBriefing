
#pragma once

// ESP32-2432S028R touch controller pins
constexpr int TOUCH_CS   = 33;
constexpr int TOUCH_IRQ  = 36;

constexpr int TOUCH_CLK  = 25;
constexpr int TOUCH_MISO = 39;
constexpr int TOUCH_MOSI = 32;

// Calibrated raw touchscreen boundaries
constexpr int TOUCH_MIN_X = 154;
constexpr int TOUCH_MAX_X = 3749;

constexpr int TOUCH_MIN_Y = 274;
constexpr int TOUCH_MAX_Y = 3849;

// Landscape display dimensions
constexpr int SCREEN_WIDTH  = 320;
constexpr int SCREEN_HEIGHT = 240;
