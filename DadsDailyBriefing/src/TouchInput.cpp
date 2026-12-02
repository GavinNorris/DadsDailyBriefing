
#include "TouchInput.h"

TouchInput::TouchInput()
    : spi(HSPI),
      touchscreen(TOUCH_CS) {
}

void TouchInput::begin() {
    // CYD touchscreen uses a separate SPI pin group.
    spi.begin(
        TOUCH_CLK,
        TOUCH_MISO,
        TOUCH_MOSI,
        TOUCH_CS
    );

    touchscreen.begin(spi);

    Serial.println("Touchscreen initialized");
}

bool TouchInput::isTouched() {
    return touchscreen.touched();
}

TS_Point TouchInput::getPoint() {
    return touchscreen.getPoint();
}
