
#include "TouchInput.h"

TouchInput::TouchInput()
    : spi(HSPI),
      touchscreen(TOUCH_CS) {
}

void TouchInput::begin() {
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

TouchPoint TouchInput::getScreenPoint() {
    TS_Point raw = getPoint();

    long x = map(
        raw.x,
        TOUCH_MIN_X,
        TOUCH_MAX_X,
        0,
        SCREEN_WIDTH - 1
    );

    long y = map(
        raw.y,
        TOUCH_MIN_Y,
        TOUCH_MAX_Y,
        0,
        SCREEN_HEIGHT - 1
    );

    // Prevent coordinates outside the display.
    x = constrain(x, 0, SCREEN_WIDTH - 1);
    y = constrain(y, 0, SCREEN_HEIGHT - 1);

    return {
        static_cast<int16_t>(x),
        static_cast<int16_t>(y)
    };
}

bool TouchInput::getTap(TouchPoint& point) {
    bool pressed = isTouched();

    // Detect the transition from released to pressed.
    bool newTap = pressed && !wasTouched;

    wasTouched = pressed;

    if (newTap) {
        point = getScreenPoint();
        return true;
    }

    return false;
}
