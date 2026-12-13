
#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

#include <vector>

class TextRenderer {
public:
    explicit TextRenderer(TFT_eSPI& display);

    void prepare(
        const String& text,
        int16_t width,
        int16_t height,
        uint8_t font = 4
    );

    void drawPage(
        int16_t x,
        int16_t y,
        uint16_t textColor,
        uint16_t backgroundColor
    );

    bool nextPage();
    bool previousPage();

    size_t getPage() const;
    size_t getPageCount() const;

private:
    TFT_eSPI& display;

    std::vector<String> lines;

    size_t currentPage = 0;
    size_t linesPerPage = 1;

    int16_t areaWidth = 0;
    int16_t areaHeight = 0;
    int16_t lineHeight = 0;

    uint8_t fontNumber = 4;

    void wrapText(const String& text);
};
