
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "TouchInput.h"

// Hardware components
TFT_eSPI tft;
TouchInput touch;

// Application colors
uint16_t TN_ORANGE;
constexpr uint16_t DARK_GRAY = 0x2104;

// Input state
unsigned long lastTouchUpdate = 0;
bool wasTouched = false;

void initializeDisplay() {
    tft.init();
    tft.setRotation(1);

    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    TN_ORANGE = tft.color565(255, 130, 0);
}

void drawHomeScreen() {
    tft.fillScreen(DARK_GRAY);
    tft.setTextDatum(MC_DATUM);

    // Header
    tft.fillRoundRect(
        8, 8, 304, 48, 8, TN_ORANGE
    );

    tft.setTextColor(TFT_WHITE, TN_ORANGE);
    tft.drawString(
        "Dad's Daily Briefing",
        160, 32, 4
    );

    // Touch test area
    tft.fillRoundRect(
        40, 85, 240, 75, 10, TN_ORANGE
    );

    tft.setTextColor(TFT_WHITE, TN_ORANGE);
    tft.drawString(
        "TOUCH SCREEN",
        160, 122, 4
    );

    // Status
    tft.setTextColor(TFT_WHITE, DARK_GRAY);
    tft.drawString(
        "Waiting for touch...",
        160, 200, 2
    );
}

void updateTouchStatus(bool pressed) {
    // Clear previous status
    tft.fillRect(20, 177, 280, 47, DARK_GRAY);

    tft.setTextDatum(MC_DATUM);

    if (pressed) {
        tft.setTextColor(TN_ORANGE, DARK_GRAY);
        tft.drawString(
            "TOUCH DETECTED!",
            160, 200, 4
        );
    } else {
        tft.setTextColor(TFT_WHITE, DARK_GRAY);
        tft.drawString(
            "Waiting for touch...",
            160, 200, 2
        );
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    initializeDisplay();
    touch.begin();

    drawHomeScreen();

    Serial.println("Touch test ready");
}

void loop() {
    bool pressed = touch.isTouched();

    // Only update visual status on state changes.
    if (pressed != wasTouched) {
        updateTouchStatus(pressed);
        wasTouched = pressed;
    }

    // Limit coordinate reporting to 10 times/second.
    if (pressed && millis() - lastTouchUpdate >= 100) {
        TS_Point point = touch.getPoint();

        Serial.printf(
            "Touch X: %d | Y: %d | Pressure: %d\n",
            point.x,
            point.y,
            point.z
        );

        lastTouchUpdate = millis();
    }

    delay(10);
}
