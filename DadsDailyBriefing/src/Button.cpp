
#include "Button.h"

Button::Button(
    int16_t x,
    int16_t y,
    int16_t width,
    int16_t height,
    const char* label
)
    : x(x),
      y(y),
      width(width),
      height(height),
      label(label) {
}

void Button::draw(
    TFT_eSPI& display,
    uint16_t backgroundColor,
    uint16_t textColor,
    uint8_t font
) const {
    display.fillRoundRect(
        x,
        y,
        width,
        height,
        8,
        backgroundColor
    );

    display.setTextDatum(MC_DATUM);

    display.setTextColor(
        textColor,
        backgroundColor
    );

    display.drawString(
        label,
        x + width / 2,
        y + height / 2,
        font
    );
}

bool Button::contains(
    int16_t touchX,
    int16_t touchY
) const {
    return touchX >= x
        && touchX < x + width
        && touchY >= y
        && touchY < y + height;
}
