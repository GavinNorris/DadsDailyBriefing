
#include <Arduino.h>
#include <TFT_eSPI.h>

// Display instance
TFT_eSPI tft = TFT_eSPI();

// Tennessee orange: #FF8200
uint16_t TN_ORANGE;

// Application colors
constexpr uint16_t DARK_GRAY = 0x2104;

void initializeDisplay() {
    // Initialize TFT controller
    tft.init();

    // Landscape: 320 x 240
    tft.setRotation(1);

    // Enable backlight
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    // Calculate accurate Tennessee orange
    TN_ORANGE = tft.color565(255, 130, 0);

    Serial.printf(
        "Display: %d x %d\n",
        tft.width(),
        tft.height()
    );
}

void drawWelcomeScreen() {
    // Clear screen
    tft.fillScreen(DARK_GRAY);

    // Orange header
    tft.fillRoundRect(
        8, 8, 304, 48, 8, TN_ORANGE
    );

    // Header text
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TN_ORANGE);

    tft.drawString(
        "Dad's Daily Briefing",
        160, 32, 4
    );

    // Welcome message
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        "WELCOME, DAD!",
        160, 105, 4
    );

    tft.drawString(
        "GO VOLS!",
        160, 155, 4
    );

    // Footer
    tft.setTextColor(TN_ORANGE, DARK_GRAY);

    tft.drawString(
        "Display Ready",
        160, 215, 2
    );
}

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println("Dad's Daily Briefing starting...");

    initializeDisplay();
    drawWelcomeScreen();

    Serial.println("Display initialization complete.");
}

void loop() {
    // Touchscreen event handling will go here.
    delay(10);
}
