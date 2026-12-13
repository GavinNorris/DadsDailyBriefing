
#include "TextRenderer.h"

#include <ctype.h>

TextRenderer::TextRenderer(
    TFT_eSPI& display
)
    : display(display) {
}

void TextRenderer::prepare(
    const String& text,
    int16_t width,
    int16_t height,
    uint8_t font
) {
    areaWidth = width;
    areaHeight = height;
    fontNumber = font;

    currentPage = 0;

    lines.clear();

    display.setTextSize(1);

    lineHeight =
        display.fontHeight(fontNumber) + 4;

    if (lineHeight < 1) {
        lineHeight = 1;
    }

    linesPerPage = areaHeight / lineHeight;

    if (linesPerPage == 0) {
        linesPerPage = 1;
    }

    wrapText(text);
}

void TextRenderer::wrapText(
    const String& text
) {
    String line;
    size_t index = 0;

    while (index < text.length()) {

        char ch = text[index];

        // Ignore carriage returns.
        if (ch == '\r') {
            index++;
            continue;
        }

        // Preserve explicit line breaks.
        if (ch == '\n') {
            lines.push_back(line);
            line = "";
            index++;
            continue;
        }

        // Ignore repeated whitespace.
        if (isspace(
                static_cast<unsigned char>(ch)
            )) {

            index++;
            continue;
        }

        // Extract the next word.
        size_t start = index;

        while (
            index < text.length() &&
            !isspace(
                static_cast<unsigned char>(
                    text[index]
                )
            )
        ) {
            index++;
        }

        String word = text.substring(
            start,
            index
        );

        String candidate = line;

        if (!candidate.isEmpty()) {
            candidate += " ";
        }

        candidate += word;

        if (display.textWidth(
                candidate,
                fontNumber
            ) <= areaWidth) {

            line = candidate;
            continue;
        }

        // Move the current line to the output.
        if (!line.isEmpty()) {
            lines.push_back(line);
            line = "";
        }

        // Handle unusually long words.
        String fragment;

        for (size_t i = 0; i < word.length();) {

            // Keep UTF-8 byte sequences together.
            size_t characterEnd = i + 1;

            while (
                characterEnd < word.length() &&
                (static_cast<uint8_t>(
                    word[characterEnd]
                ) & 0xC0) == 0x80
            ) {
                characterEnd++;
            }

            String character =
                word.substring(i, characterEnd);

            String test = fragment + character;

            if (
                !fragment.isEmpty() &&
                display.textWidth(
                    test,
                    fontNumber
                ) > areaWidth
            ) {
                lines.push_back(fragment);
                fragment = character;

            } else {
                fragment = test;
            }

            i = characterEnd;
        }

        line = fragment;
    }

    if (!line.isEmpty()) {
        lines.push_back(line);
    }

    if (lines.empty()) {
        lines.push_back("");
    }
}

void TextRenderer::drawPage(
    int16_t x,
    int16_t y,
    uint16_t textColor,
    uint16_t backgroundColor
) {
    display.fillRect(
        x,
        y,
        areaWidth,
        areaHeight,
        backgroundColor
    );

    display.setTextSize(1);
    display.setTextDatum(TC_DATUM);

    display.setTextColor(
        textColor,
        backgroundColor
    );

    size_t first = currentPage * linesPerPage;
    size_t last = first + linesPerPage;

    if (last > lines.size()) {
        last = lines.size();
    }

    if (first >= last) {
        return;
    }

    int16_t usedHeight =
        (last - first) * lineHeight;

    // Center the content vertically.
    int16_t drawY =
        y + (areaHeight - usedHeight) / 2;

    for (size_t i = first; i < last; i++) {

        display.drawString(
            lines[i],
            x + areaWidth / 2,
            drawY,
            fontNumber
        );

        drawY += lineHeight;
    }
}

bool TextRenderer::nextPage() {

    if (currentPage + 1 >= getPageCount()) {
        return false;
    }

    currentPage++;

    return true;
}

bool TextRenderer::previousPage() {

    if (currentPage == 0) {
        return false;
    }

    currentPage--;

    return true;
}

size_t TextRenderer::getPage() const {
    return currentPage + 1;
}

size_t TextRenderer::getPageCount() const {

    size_t pages =
        (lines.size() + linesPerPage - 1) /
        linesPerPage;

    return pages > 0 ? pages : 1;
}
