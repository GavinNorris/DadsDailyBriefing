
#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

#include "cyd_touch_config.h"

class TouchInput {
public:
    TouchInput();

    void begin();

    bool isTouched();

    TS_Point getPoint();

private:
    SPIClass spi;
    XPT2046_Touchscreen touchscreen;
};
