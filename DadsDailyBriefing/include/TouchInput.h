
#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

#include "cyd_touch_config.h"

struct TouchPoint {
    int16_t x;
    int16_t y;
};

class TouchInput {
public:
    TouchInput();

    void begin();

    bool isTouched();

    TS_Point getPoint();

    TouchPoint getScreenPoint();

    bool getTap(TouchPoint& point);

private:
    SPIClass spi;
    XPT2046_Touchscreen touchscreen;

    bool wasTouched = false;
};
