
#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

class Button {
public:
    Button(
        int16_t x,
        int16_t y,
        int16_t width,
        int16_t height,
        const char* label
    );

    void draw(
        TFT_eSPI& display,
        uint16_t backgroundColor,
        uint16_t textColor,
        uint8_t font = 4
    ) const;

    bool contains(
        int16_t touchX,
        int16_t touchY
    ) const;

private:
    int16_t x;
    int16_t y;

    int16_t width;
    int16_t height;

    const char* label;
};
