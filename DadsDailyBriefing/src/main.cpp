
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "TouchInput.h"
#include "Button.h"
#include "WiFiService.h"
#include "TimeService.h"
#include "network_config.h"
#include "HttpService.h"
#include "DadJokeService.h"

// ==============================
// Hardware
// ==============================

TFT_eSPI tft;
TouchInput touch;
WiFiService wifiService;
TimeService clockService;
HttpService httpService;
DadJokeService dadJokeService(httpService);

bool apiTestCompleted = false;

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

NetworkState previousNetworkState =
    NetworkState::OFFLINE;

String previousDate = "";

unsigned long lastStatusCheck = 0;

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

Button wifiSetupButton(8, 128, 304, 48, "Configure Wi-Fi");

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
    // Clear only the status area.
    tft.fillRect(8, 45, 304, 23, DARK_GRAY);

    // Current date
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        clockService.getDate(),
        10, 50, 2
    );

    // Network status
    const char* status;
    uint16_t statusColor;

    switch (wifiService.getState()) {
        case NetworkState::CONNECTED:
            status = "Online";
            statusColor = TFT_GREEN;
            break;

        case NetworkState::CONNECTING:
            status = "Connecting";
            statusColor = TN_ORANGE;
            break;

        case NetworkState::CONFIGURING:
            status = "Setup";
            statusColor = TN_ORANGE;
            break;

        default:
            status = "Offline";
            statusColor = TFT_RED;
            break;
    }

    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(statusColor, DARK_GRAY);

    tft.drawString(status, 310, 50, 2);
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

    // Temporary diagnostic output.
    Serial.printf(
        "[UI] Settings rendered | Connected: %s | Portal: %s\n",
        wifiService.isConnected() ? "Yes" : "No",
        wifiService.isPortalActive() ? "Yes" : "No"
    );

    if (wifiService.isPortalActive()) {

        // Wi-Fi provisioning instructions.
        tft.drawString(
            "Connect to Wi-Fi:",
            160, 58, 2
        );

        tft.drawString(
            NetworkConfig::AP_NAME,
            160, 78, 2
        );

        String password =
            String("Password: ") +
            NetworkConfig::AP_PASSWORD;

        tft.drawString(
            password,
            160, 98, 2
        );

        tft.drawString(
            "Open: 192.168.4.1",
            160, 116, 2
        );

        Button cancelButton(
            8, 128, 304, 48, "Cancel Setup"
        );

        cancelButton.draw(
            tft, BUTTON_GRAY, TFT_WHITE, 4
        );

    } else {

        // Render actual network state.
        String status = "Wi-Fi: ";
        uint16_t statusColor = TFT_WHITE;

        switch (wifiService.getState()) {
            case NetworkState::CONNECTED:
                status += "Connected";
                statusColor = TFT_GREEN;
                break;

            case NetworkState::CONNECTING:
                status += "Connecting";
                statusColor = TN_ORANGE;
                break;

            default:
                status += "Offline";
                statusColor = TFT_RED;
                break;
        }

        tft.setTextColor(statusColor, DARK_GRAY);

        tft.drawString(
            status,
            160, 65, 4
        );

        tft.setTextColor(TFT_WHITE, DARK_GRAY);

        if (wifiService.isConnected()) {

            tft.drawString(
                wifiService.getSSID(),
                160, 88, 2
            );

            tft.drawString(
                wifiService.getIPAddress(),
                160, 108, 2
            );

        } else {

            tft.drawString(
                "Network not connected",
                160, 98, 2
            );
        }

        wifiSetupButton.draw(
            tft, TN_ORANGE, TFT_BLACK, 4
        );
    }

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

    if (currentScreen == Screen::SETTINGS) {
        if (wifiSetupButton.contains(
                point.x, point.y
            )) {

            if (wifiService.isPortalActive()) {
                wifiService.cancelSetup();
            } else {
                wifiService.startSetup();
            }

            drawSettingsScreen();
            return;
        }
    }

    if (backButton.contains(point.x, point.y)) {
        // Close the setup network if leaving Settings.
        if (currentScreen == Screen::SETTINGS &&
            wifiService.isPortalActive()) {

            wifiService.cancelSetup();
        }

        navigateTo(Screen::HOME);
    }
}


void updateNetworkUI() {
    NetworkState currentState =
        wifiService.getState();

    bool stateChanged =
        currentState != previousNetworkState;

    if (stateChanged) {
        previousNetworkState = currentState;

        // Show setup instructions automatically
        // when provisioning begins.
        if (
            currentState ==
            NetworkState::CONFIGURING
        ) {
            navigateTo(Screen::SETTINGS);
            return;
        }

        if (currentScreen == Screen::SETTINGS) {
            drawSettingsScreen();
        }
    }

    // Check whether the displayed date has changed.
    if (stateChanged ||
        millis() - lastStatusCheck >= 1000) {

        lastStatusCheck = millis();

        String currentDate = clockService.getDate();

        bool dateChanged =
            currentDate != previousDate;

        previousDate = currentDate;

        if (currentScreen == Screen::HOME &&
            (stateChanged || dateChanged)) {

            drawStatusBar();
        }
    }
}


void testDadJokeAPI() {
    // Run only once per startup.
    if (apiTestCompleted) {
        return;
    }

    // Wait until networking is ready.
    if (!wifiService.isConnected()) {
        return;
    }

    // Wait until certificate validation can work.
    if (!clockService.isSynchronized()) {
        return;
    }

    apiTestCompleted = true;

    Serial.println();
    Serial.println("==========================");
    Serial.println("      DAD JOKE TEST");
    Serial.println("==========================");

    unsigned long startTime = millis();

    uint32_t heapBefore = ESP.getFreeHeap();

    DadJokeResult result = dadJokeService.fetch();

    unsigned long elapsed = millis() - startTime;

    if (result.success) {

        Serial.print("Joke ID: ");
        Serial.println(result.id);

        Serial.print("Joke: ");
        Serial.println(result.joke);

    } else {

        Serial.print("API error: ");
        Serial.println(result.error);
    }

    Serial.printf(
        "Request duration: %lu ms\n",
        elapsed
    );

    Serial.printf(
        "Heap before: %u bytes\n",
        heapBefore
    );

    Serial.printf(
        "Heap after: %u bytes\n",
        ESP.getFreeHeap()
    );

    Serial.printf(
        "Minimum free heap: %u bytes\n",
        ESP.getMinFreeHeap()
    );

    Serial.println("==========================");
}

// ==============================
// Firmware entry point
// ==============================


void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println(
        "Dad's Daily Briefing starting..."
    );

    // Initialize hardware first.
    initializeDisplay();
    touch.begin();

    // Display interface immediately.
    navigateTo(Screen::HOME);

    // Start network initialization.
    wifiService.begin();

    Serial.println("Dashboard ready.");
}


void loop() {
    wifiService.update();

    clockService.update(
        wifiService.isConnected()
    );

    updateNetworkUI();

    // Temporary API integration diagnostic.
    testDadJokeAPI();

    TouchPoint point;

    if (touch.getTap(point)) {
        handleTouch(point);
    }

    delay(10);
}


