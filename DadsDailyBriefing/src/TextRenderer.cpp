#include "TextRenderer.h"

#include <ctype.h>

TextRenderer::TextRenderer(TFT_eSPI& display)
    : display(display) {
}

void TextRenderer::prepare(const String& text, int16_t width, int16_t height, uint8_t font) {
    areaWidth = width;
    areaHeight = height;
    fontNumber = font;
    currentPage = 0;
    lines.clear();

    display.setTextSize(1);

    // One pixel of spacing between consecutive lines.
    lineHeight = display.fontHeight(fontNumber) + 1;

    if (lineHeight < 1) {
        lineHeight = 1;
    }

    // The last line does not require extra spacing underneath it.
    linesPerPage = areaHeight > 0 ? (areaHeight + 1) / lineHeight : 0;

    if (linesPerPage == 0) {
        linesPerPage = 1;
    }

    wrapText(normalizeText(text));
}

// The built-in display fonts do not cover all Unicode characters.
// Normalize for display only; keep the original API text in ContentStore.
String TextRenderer::normalizeText(const String& text) const {
    String normalized;
    normalized.reserve(text.length());

    for (size_t i = 0; i < text.length();) {
        uint8_t first = static_cast<uint8_t>(text[i++]);
        uint32_t code = first;
        uint8_t remaining = 0;

        if (first >= 0xC2 && first <= 0xDF) {
            code = first & 0x1F;
            remaining = 1;
        } else if (first >= 0xE0 && first <= 0xEF) {
            code = first & 0x0F;
            remaining = 2;
        } else if (first >= 0xF0 && first <= 0xF4) {
            code = first & 0x07;
            remaining = 3;
        } else if (first >= 0x80) {
            normalized += '?';
            continue;
        }

        uint8_t expected = remaining;

        while (remaining > 0 && i < text.length()) {
            uint8_t next = static_cast<uint8_t>(text[i]);

            if ((next & 0xC0) != 0x80) {
                break;
            }

            code = (code << 6) | (next & 0x3F);
            i++;
            remaining--;
        }

        if (remaining != 0 || (expected == 1 && code < 0x80) ||
            (expected == 2 && code < 0x800) || (expected == 3 && code < 0x10000) ||
            code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
            normalized += '?';
            continue;
        }

        if (code == '\r') {
            if (i >= text.length() || text[i] != '\n') {
                normalized += '\n';
            }
        } else if (code == '\n') {
            normalized += '\n';
        } else if (code == '\t' || code == 0x00A0 || code == 0x202F) {
            normalized += ' ';
        } else if (code >= 32 && code <= 126) {
            normalized += static_cast<char>(code);
        } else if (code == 0x2018 || code == 0x2019 || code == 0x02BC) {
            normalized += '\'';
        } else if (code == 0x201C || code == 0x201D) {
            normalized += '"';
        } else if ((code >= 0x2010 && code <= 0x2014) || code == 0x2212) {
            normalized += '-';
        } else if (code == 0x2026) {
            normalized += "...";
        } else if (code == 0x2022) {
            normalized += '-';
        } else if (code == 0x00AD || code == 0x200B || code == 0xFEFF) {
            // Ignore invisible formatting characters.
        } else if (code >= 0x00C0 && code <= 0x00FF) {
            // Latin-1 accents, with explicit handling for multi-letter forms.
            static const char latin[] = "AAAAAA?CEEEEIIIIDNOOOOO?OUUUUY?Baaaaaa?ceeeeiiiidnooooo?ouuuuy?y";

            if (code == 0x00C6) {
                normalized += "AE";
            } else if (code == 0x00E6) {
                normalized += "ae";
            } else if (code == 0x00DF) {
                normalized += "ss";
            } else if (code == 0x00DE) {
                normalized += "TH";
            } else if (code == 0x00FE) {
                normalized += "th";
            } else if (code == 0x00D7) {
                normalized += 'x';
            } else if (code == 0x00F7) {
                normalized += '/';
            } else {
                normalized += latin[code - 0x00C0];
            }
        } else if (code >= 0x20) {
            normalized += '?';
        }
    }

    return normalized;
}

void TextRenderer::wrapText(const String& text) {
    String line;
    size_t index = 0;

    while (index < text.length()) {
        char ch = text[index];

        if (ch == '\n') {
            lines.push_back(line);
            line = "";
            index++;
            continue;
        }

        if (isspace(static_cast<unsigned char>(ch))) {
            index++;
            continue;
        }

        size_t start = index;

        while (index < text.length() && !isspace(static_cast<unsigned char>(text[index]))) {
            index++;
        }

        String word = text.substring(start, index);
        String candidate = line;

        if (!candidate.isEmpty()) {
            candidate += " ";
        }

        candidate += word;

        if (display.textWidth(candidate, fontNumber) <= areaWidth) {
            line = candidate;
            continue;
        }

        if (!line.isEmpty()) {
            lines.push_back(line);
            line = "";
        }

        // A word that fits on a fresh line does not need to be split.
        if (display.textWidth(word, fontNumber) <= areaWidth) {
            line = word;
            continue;
        }

        // Split oversized words at character boundaries.
        // normalizeText() has already converted display text to ASCII.
        String fragment;

        for (size_t i = 0; i < word.length(); i++) {
            String test = fragment + word[i];

            if (!fragment.isEmpty() && display.textWidth(test, fontNumber) > areaWidth) {
                lines.push_back(fragment);
                fragment = "";
            }

            fragment += word[i];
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

void TextRenderer::drawPage(int16_t x, int16_t y, uint16_t textColor, uint16_t backgroundColor) {
    display.fillRect(x, y, areaWidth, areaHeight, backgroundColor);

    display.setTextSize(1);
    display.setTextPadding(0);
    display.setTextDatum(TL_DATUM);
    display.setTextColor(textColor, backgroundColor);

    size_t first = currentPage * linesPerPage;
    size_t last = first + linesPerPage;

    if (last > lines.size()) {
        last = lines.size();
    }

    // Keep the same top and left starting position on every page.
    int16_t drawY = y;

    for (size_t i = first; i < last; i++) {
        display.drawString(lines[i], x, drawY, fontNumber);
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
    size_t pages = (lines.size() + linesPerPage - 1) / linesPerPage;
    return pages > 0 ? pages : 1;
}
