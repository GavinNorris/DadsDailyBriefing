
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "TouchInput.h"
#include "Button.h"

#include "WiFiService.h"
#include "TimeService.h"
#include "network_config.h"

#include "ContentTypes.h"
#include "ContentWorker.h"
#include "ContentStore.h"
#include "TextRenderer.h"

// ========================================
// Hardware
// ========================================

TFT_eSPI tft;
TouchInput touch;

// ========================================
// Services
// ========================================

WiFiService wifiService;
TimeService clockService;

ContentWorker contentWorker;
ContentStore contentStore;

TextRenderer textRenderer(tft);

// ========================================
// Theme
// ========================================

uint16_t TN_ORANGE;

constexpr uint16_t DARK_GRAY = 0x2104;
constexpr uint16_t BUTTON_GRAY = 0x4208;

// ========================================
// Application state
// ========================================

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

// Refresh cooldown configuration.
constexpr unsigned long JOKE_COOLDOWN_MS = 5000;
constexpr unsigned long RATE_LIMIT_COOLDOWN_MS = 60000;

// Main-task-only cooldown state.
unsigned long cooldownStarted = 0;
unsigned long cooldownDuration = 0;

String renderedJoke;

// ========================================
// UI components
// ========================================

Button historyButton(
    8, 70, 148, 60, "History"
);

Button sportsButton(
    164, 70, 148, 60, "Sports"
);

Button bibleButton(
    8, 138, 148, 60, "Bible"
);

Button jokeButton(
    164, 138, 148, 60, "Dad Joke"
);

Button settingsButton(
    8, 204, 304, 32, "Settings"
);

Button wifiSetupButton(
    8, 128, 304, 48, "Configure Wi-Fi"
);

Button backButton(
    8, 188, 96, 44, "Back"
);

Button readButton(
    112, 188, 200, 44, "Read Aloud"
);

// Dad Joke screen controls.
Button jokeBackButton(
    8, 188, 68, 44, "Back"
);

Button newJokeButton(
    84, 188, 116, 44, "New Joke"
);

Button retryJokeButton(
    84, 188, 116, 44, "Retry"
);

Button jokeReadButton(
    208, 188, 104, 44, "Read Aloud"
);

Button previousPageButton(
    8, 153, 68, 29, "< Prev"
);

Button nextPageButton(
    244, 153, 68, 29, "Next >"
);

// Content display area.
constexpr int16_t CONTENT_X = 10;
constexpr int16_t CONTENT_Y = 48;
constexpr int16_t CONTENT_WIDTH = 300;
constexpr int16_t CONTENT_HEIGHT = 102;

// ========================================
// Forward declarations
// ========================================

void navigateTo(Screen screen);

void drawDadJokeScreen();

void requestDadJoke();

// ========================================
// Hardware initialization
// ========================================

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

// ========================================
// Shared UI components
// ========================================

void drawHeader(const char* title) {

    tft.fillRoundRect(
        6, 6, 308, 38, 6, TN_ORANGE
    );

    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_BLACK, TN_ORANGE);

    tft.drawString(
        title,
        160, 25, 4
    );
}

void drawStatusBar() {

    tft.fillRect(
        8, 45, 304, 23, DARK_GRAY
    );

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        clockService.getDate(),
        10, 50, 2
    );

    const char* status;
    uint16_t color;

    switch (wifiService.getState()) {

        case NetworkState::CONNECTED:
            status = "Online";
            color = TFT_GREEN;
            break;

        case NetworkState::CONNECTING:
            status = "Connecting";
            color = TN_ORANGE;
            break;

        case NetworkState::CONFIGURING:
            status = "Setup";
            color = TN_ORANGE;
            break;

        default:
            status = "Offline";
            color = TFT_RED;
            break;
    }

    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(color, DARK_GRAY);

    tft.drawString(
        status,
        310, 50, 2
    );
}

// ========================================
// Home screen
// ========================================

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

// ========================================
// Placeholder content screens
// ========================================

void drawContentScreen(
    const char* title,
    const char* message
) {
    tft.fillScreen(DARK_GRAY);

    drawHeader(title);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        message,
        160, 100, 4
    );

    tft.drawString(
        "API integration pending",
        160, 142, 2
    );

    backButton.draw(
        tft, TN_ORANGE, TFT_BLACK, 2
    );

    readButton.draw(
        tft, BUTTON_GRAY, TFT_WHITE, 2
    );
}

// ========================================
// Settings screen
// ========================================

void drawSettingsScreen() {

    tft.fillScreen(DARK_GRAY);

    drawHeader("Settings");

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    if (wifiService.isPortalActive()) {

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

        String status = "Wi-Fi: ";
        uint16_t color = TFT_WHITE;

        switch (wifiService.getState()) {

            case NetworkState::CONNECTED:
                status += "Connected";
                color = TFT_GREEN;
                break;

            case NetworkState::CONNECTING:
                status += "Connecting";
                color = TN_ORANGE;
                break;

            default:
                status += "Offline";
                color = TFT_RED;
                break;
        }

        tft.setTextColor(color, DARK_GRAY);

        tft.drawString(
            status,
            160, 65, 4
        );

        tft.setTextColor(
            TFT_WHITE,
            DARK_GRAY
        );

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

        // Do not change Wi-Fi configuration
        // while an HTTPS request is active.
        wifiSetupButton.draw(
            tft,
            contentWorker.isBusy()
                ? BUTTON_GRAY
                : TN_ORANGE,
            contentWorker.isBusy()
                ? TFT_WHITE
                : TFT_BLACK,
            4
        );
    }

    backButton.draw(
        tft, TN_ORANGE, TFT_BLACK, 2
    );
}

// ========================================
// Content request cooldown
// ========================================

bool isJokeCooldownActive() {

    return millis() - cooldownStarted
        < cooldownDuration;
}

void startJokeCooldown(
    unsigned long duration
) {
    cooldownStarted = millis();
    cooldownDuration = duration;
}

// ========================================
// Dad Joke content rendering
// ========================================

void drawJokeMessage(
    const char* title,
    const char* subtitle
) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(
        title,
        160, 82, 4
    );

    tft.drawString(
        subtitle,
        160, 115, 2
    );
}

void prepareJokeText() {

    const ContentEntry& entry =
        contentStore.get(
            ContentType::DAD_JOKE
        );

    // Preserve current page unless content changes.
    if (entry.text == renderedJoke) {
        return;
    }

    renderedJoke = entry.text;

    textRenderer.prepare(
        renderedJoke,
        CONTENT_WIDTH,
        CONTENT_HEIGHT,
        4
    );
}

void drawJokePageControls() {

    size_t page =
        textRenderer.getPage();

    size_t total =
        textRenderer.getPageCount();

    if (total > 1) {

        previousPageButton.draw(
            tft,
            page > 1 ? TN_ORANGE : BUTTON_GRAY,
            page > 1 ? TFT_BLACK : TFT_WHITE,
            2
        );

        nextPageButton.draw(
            tft,
            page < total
                ? TN_ORANGE
                : BUTTON_GRAY,
            page < total
                ? TFT_BLACK
                : TFT_WHITE,
            2
        );
    }

    String indicator =
        String(page) + "/" + String(total);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(
        TFT_WHITE,
        DARK_GRAY
    );

    tft.drawString(
        indicator,
        160, 167, 2
    );
}

void drawDadJokeScreen() {

    tft.fillScreen(DARK_GRAY);

    drawHeader("Dad Joke");

    const ContentEntry& entry =
        contentStore.get(
            ContentType::DAD_JOKE
        );

    if (entry.state == ContentState::LOADING) {

        drawJokeMessage(
            "Retrieving joke...",
            "You can go back"
        );

    } else if (entry.hasContent()) {

        prepareJokeText();

        textRenderer.drawPage(
            CONTENT_X,
            CONTENT_Y,
            TFT_WHITE,
            DARK_GRAY
        );

        drawJokePageControls();

        if (entry.state == ContentState::ERROR) {

            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(
                TN_ORANGE,
                DARK_GRAY
            );

            tft.drawString(
                "Cached - refresh failed",
                160, 155, 1
            );

        } else if (!wifiService.isConnected()) {

            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(
                TN_ORANGE,
                DARK_GRAY
            );

            tft.drawString(
                "Offline - cached",
                160, 155, 1
            );
        }

    } else if (
        entry.state == ContentState::ERROR
    ) {

        drawJokeMessage(
            "Unable to load",
            "Check Wi-Fi or retry"
        );

        Serial.printf(
            "[UI] Content error: %s\n",
            entry.error.c_str()
        );

    } else {

        drawJokeMessage(
            "No joke loaded",
            "Press New Joke"
        );
    }

    jokeBackButton.draw(
        tft, TN_ORANGE, TFT_BLACK, 2
    );

    bool canRefresh =
        !contentWorker.isBusy() &&
        contentWorker.isReady() &&
        wifiService.isConnected() &&
        clockService.isSynchronized() &&
        !isJokeCooldownActive();

    uint16_t refreshBackground =
        canRefresh ? TN_ORANGE : BUTTON_GRAY;

    uint16_t refreshText =
        canRefresh ? TFT_BLACK : TFT_WHITE;

    if (entry.state == ContentState::ERROR) {

        retryJokeButton.draw(
            tft,
            refreshBackground,
            refreshText,
            2
        );

    } else {

        newJokeButton.draw(
            tft,
            refreshBackground,
            refreshText,
            2
        );
    }

    // Audio implementation remains pending.
    jokeReadButton.draw(
        tft, BUTTON_GRAY, TFT_WHITE, 2
    );
}

// ========================================
// Dad Joke request handling
// ========================================

void requestDadJoke() {

    if (contentWorker.isBusy()) {
        return;
    }

    if (isJokeCooldownActive()) {
        return;
    }

    if (!wifiService.isConnected()) {

        contentStore.setError(
            ContentType::DAD_JOKE,
            "Wi-Fi not connected"
        );

    } else if (
        !clockService.isSynchronized()
    ) {

        contentStore.setError(
            ContentType::DAD_JOKE,
            "Clock not synchronized"
        );

    } else if (
        !contentWorker.request(
            ContentType::DAD_JOKE
        )
    ) {

        contentStore.setError(
            ContentType::DAD_JOKE,
            "Unable to start request"
        );

    } else {

        contentStore.setLoading(
            ContentType::DAD_JOKE
        );

        startJokeCooldown(
            JOKE_COOLDOWN_MS
        );
    }

    if (currentScreen == Screen::DAD_JOKE) {
        drawDadJokeScreen();
    }
}

// ========================================
// Process background results
// ========================================

void processContentResults() {

    // Static storage keeps the large result
    // structure off the main task stack.
    static ContentResult result;

    if (!contentWorker.pollResult(result)) {
        return;
    }

    contentStore.applyResult(result);

    if (
        result.type == ContentType::DAD_JOKE
    ) {

        if (!result.success) {

            Serial.printf(
                "[Content] Error: %s\n",
                result.error
            );

            // HttpService reports non-200
            // statuses as "HTTP status NNN".
            if (
                strcmp(
                    result.error,
                    "HTTP status 429"
                ) == 0
            ) {

                startJokeCooldown(
                    RATE_LIMIT_COOLDOWN_MS
                );

                Serial.println(
                    "[Content] Rate limited"
                );
            }

        } else {

            Serial.printf(
                "[Content] Cached joke: %s\n",
                result.id
            );

            Serial.println(result.text);
        }

        if (currentScreen == Screen::DAD_JOKE) {

            drawDadJokeScreen();
        }
    }

    if (currentScreen == Screen::SETTINGS) {
        drawSettingsScreen();
    }
}

// ========================================
// Navigation
// ========================================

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

        case Screen::DAD_JOKE: {

            const ContentEntry& entry =
                contentStore.get(
                    ContentType::DAD_JOKE
                );

            if (
                entry.state == ContentState::EMPTY
            ) {

                requestDadJoke();

                // Also render if the request
                // was not started.
                drawDadJokeScreen();

            } else {

                drawDadJokeScreen();
            }

            break;
        }

        case Screen::SETTINGS:

            drawSettingsScreen();
            break;
    }
}

// ========================================
// Touch event handling
// ========================================

void handleHomeTouch(
    const TouchPoint& point
) {
    int x = point.x;
    int y = point.y;

    if (historyButton.contains(x, y)) {

        navigateTo(Screen::HISTORY);

    } else if (sportsButton.contains(x, y)) {

        navigateTo(Screen::SPORTS);

    } else if (bibleButton.contains(x, y)) {

        navigateTo(Screen::BIBLE);

    } else if (jokeButton.contains(x, y)) {

        navigateTo(Screen::DAD_JOKE);

    } else if (settingsButton.contains(x, y)) {

        navigateTo(Screen::SETTINGS);
    }
}

void handleDadJokeTouch(
    const TouchPoint& point
) {
    int x = point.x;
    int y = point.y;

    if (jokeBackButton.contains(x, y)) {

        navigateTo(Screen::HOME);
        return;
    }

    if (newJokeButton.contains(x, y)) {

        requestDadJoke();
        return;
    }

    const ContentEntry& entry =
        contentStore.get(
            ContentType::DAD_JOKE
        );

    if (
        entry.hasContent() &&
        entry.state != ContentState::LOADING
    ) {

        if (
            previousPageButton.contains(x, y) &&
            textRenderer.previousPage()
        ) {

            drawDadJokeScreen();

        } else if (
            nextPageButton.contains(x, y) &&
            textRenderer.nextPage()
        ) {

            drawDadJokeScreen();
        }
    }
}

void handleTouch(
    const TouchPoint& point
) {
    Serial.printf(
        "Screen touch: (%d, %d)\n",
        point.x,
        point.y
    );

    if (currentScreen == Screen::HOME) {

        handleHomeTouch(point);
        return;
    }

    if (currentScreen == Screen::DAD_JOKE) {

        handleDadJokeTouch(point);
        return;
    }

    if (currentScreen == Screen::SETTINGS) {

        if (wifiSetupButton.contains(
                point.x,
                point.y
            )) {

            if (contentWorker.isBusy()) {
                return;
            }

            if (wifiService.isPortalActive()) {

                wifiService.cancelSetup();

            } else {

                wifiService.startSetup();
            }

            drawSettingsScreen();

            return;
        }
    }

    if (
        backButton.contains(
            point.x,
            point.y
        )
    ) {

        if (
            currentScreen == Screen::SETTINGS &&
            wifiService.isPortalActive()
        ) {

            wifiService.cancelSetup();
        }

        navigateTo(Screen::HOME);
    }
}

// ========================================
// Network and clock UI updates
// ========================================

void updateNetworkUI() {

    NetworkState currentState =
        wifiService.getState();

    bool stateChanged =
        currentState != previousNetworkState;

    if (stateChanged) {

        previousNetworkState = currentState;

        if (
            currentState ==
            NetworkState::CONFIGURING
        ) {

            navigateTo(Screen::SETTINGS);
            return;
        }

        if (
            currentScreen == Screen::SETTINGS
        ) {

            drawSettingsScreen();

        } else if (
            currentScreen == Screen::DAD_JOKE
        ) {

            drawDadJokeScreen();
        }
    }

    if (
        stateChanged ||
        millis() - lastStatusCheck >= 1000
    ) {

        lastStatusCheck = millis();

        String currentDate =
            clockService.getDate();

        bool dateChanged =
            currentDate != previousDate;

        previousDate = currentDate;

        if (
            currentScreen == Screen::HOME &&
            (stateChanged || dateChanged)
        ) {

            drawStatusBar();
        }

        if (
            currentScreen == Screen::DAD_JOKE &&
            dateChanged
        ) {

            drawDadJokeScreen();
        }
    }
}

void updateContentUI() {

    static bool previousCooldown = false;

    bool currentCooldown =
        isJokeCooldownActive();

    if (
        currentCooldown != previousCooldown
    ) {

        previousCooldown = currentCooldown;

        if (
            currentScreen == Screen::DAD_JOKE
        ) {

            drawDadJokeScreen();
        }
    }
}

// ========================================
// Firmware entry point
// ========================================

void setup() {

    Serial.begin(115200);
    delay(500);

    Serial.println(
        "Dad's Daily Briefing starting..."
    );

    initializeDisplay();

    touch.begin();

    navigateTo(Screen::HOME);

    wifiService.begin();

    if (!contentWorker.begin()) {

        Serial.println(
            "[App] Content worker unavailable"
        );
    }

    Serial.println("Dashboard ready.");
}

void loop() {

    wifiService.update();

    clockService.update(
        wifiService.isConnected()
    );

    updateNetworkUI();

    processContentResults();

    updateContentUI();

    TouchPoint point;

    if (touch.getTap(point)) {

        handleTouch(point);
    }

    delay(10);
}
