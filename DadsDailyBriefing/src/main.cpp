
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "TouchInput.h"
#include "Button.h"

// ==============================
// Hardware
// ==============================

TFT_eSPI tft;
TouchInput touch;

// ==============================
// Theme
// ==============================

uint16_t TN_ORANGE;

constexpr uint16_t DARK_GRAY = 0x2104;
constexpr uint16_t BUTTON_GRAY = 0x4208;

// ==============================
// Application state
// ==============================

enum class Screen {
    HOME,
    HISTORY,
    SPORTS,
    BIBLE,
    DAD_JOKE,
    SETTINGS
};

Screen currentScreen = Screen::HOME;

// ==============================
// UI components
// ==============================

Button historyButton(8, 70, 148, 60, "History");
Button sportsButton(164, 70, 148, 60, "Sports");

Button bibleButton(8, 138, 148, 60, "Bible");
Button jokeButton(164, 138, 148, 60, "Dad Joke");

Button settingsButton(8, 204, 304, 32, "Settings");

Button backButton(8, 188, 96, 44, "Back");
Button readButton(112, 188, 200, 44, "Read Aloud");

// ==============================
// Hardware initialization
// ==============================

void initializeDisplay() {
    tft.init();
    tft.setRotation(1);

    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    TN_ORANGE = tft.color565(255, 130, 0);

    Serial.printf(
        "Display: %d x %d\n",
        tft.width(),
        tft.height()
    );
}

// ==============================
// Shared UI elements
// ==============================

void drawHeader(const char* title) {
    tft.fillRoundRect(
        6, 6, 308, 38, 6, TN_ORANGE
    );

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_BLACK, TN_ORANGE);

    tft.drawString(title, 160, 25, 4);
}

void drawStatusBar() {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString("Daily Briefing", 10, 50, 2);

    tft.setTextDatum(TR_DATUM);
    tft.drawString("Offline", 310, 50, 2);
}

// ==============================
// Home screen
// ==============================

void drawHomeScreen() {
    tft.fillScreen(DARK_GRAY);

    drawHeader("Dad's Daily Briefing");
    drawStatusBar();

    historyButton.draw(
        tft, TN_ORANGE, TFT_BLACK
    );

    sportsButton.draw(
        tft, TN_ORANGE, TFT_BLACK
    );

    bibleButton.draw(
        tft, TN_ORANGE, TFT_BLACK
    );

    jokeButton.draw(
        tft, TN_ORANGE, TFT_BLACK
    );

    settingsButton.draw(
        tft, BUTTON_GRAY, TFT_WHITE, 2
    );
}

// ==============================
// Content screens
// ==============================

void drawContentScreen(
    const char* title,
    const char* message
) {
    tft.fillScreen(DARK_GRAY);

    drawHeader(title);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(message, 160, 100, 4);

    tft.drawString(
        "API integration pending",
        160, 142, 2
    );

    backButton.draw(
        tft, TN_ORANGE, TFT_BLACK, 2
    );

    // Disabled placeholder until TTS is implemented.
    readButton.draw(
        tft, BUTTON_GRAY, TFT_WHITE, 2
    );
}

void drawSettingsScreen() {
    tft.fillScreen(DARK_GRAY);

    drawHeader("Settings");

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        "Wi-Fi: Not configured",
        160, 95, 2
    );

    tft.drawString(
        "Audio: Not configured",
        160, 130, 2
    );

    backButton.draw(
        tft, TN_ORANGE, TFT_BLACK, 2
    );
}

// ==============================
// Navigation
// ==============================

void navigateTo(Screen screen) {
    currentScreen = screen;

    switch (screen) {
        case Screen::HOME:
            drawHomeScreen();
            break;

        case Screen::HISTORY:
            drawContentScreen(
                "History",
                "Today in History"
            );
            break;

        case Screen::SPORTS:
            drawContentScreen(
                "Sports",
                "Go Vols!"
            );
            break;

        case Screen::BIBLE:
            drawContentScreen(
                "Bible",
                "Verse of the Day"
            );
            break;

        case Screen::DAD_JOKE:
            drawContentScreen(
                "Dad Joke",
                "Joke of the Day"
            );
            break;

        case Screen::SETTINGS:
            drawSettingsScreen();
            break;
    }
}

// ==============================
// Event handling
// ==============================

void handleHomeTouch(const TouchPoint& point) {
    int x = point.x;
    int y = point.y;

    if (historyButton.contains(x, y)) {
        navigateTo(Screen::HISTORY);
    }
    else if (sportsButton.contains(x, y)) {
        navigateTo(Screen::SPORTS);
    }
    else if (bibleButton.contains(x, y)) {
        navigateTo(Screen::BIBLE);
    }
    else if (jokeButton.contains(x, y)) {
        navigateTo(Screen::DAD_JOKE);
    }
    else if (settingsButton.contains(x, y)) {
        navigateTo(Screen::SETTINGS);
    }
}

void handleTouch(const TouchPoint& point) {
    Serial.printf(
        "Screen touch: (%d, %d)\n",
        point.x,
        point.y
    );

    if (currentScreen == Screen::HOME) {
        handleHomeTouch(point);
        return;
    }

    if (backButton.contains(point.x, point.y)) {
        navigateTo(Screen::HOME);
    }
}

// ==============================
// Firmware entry point
// ==============================

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println("Dad's Daily Briefing starting...");

    initializeDisplay();
    touch.begin();

    navigateTo(Screen::HOME);

    Serial.println("Dashboard ready.");
}

void loop() {
    TouchPoint point;

    if (touch.getTap(point)) {
        handleTouch(point);
    }

    delay(10);
}
