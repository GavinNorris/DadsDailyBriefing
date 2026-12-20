
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <time.h>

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


constexpr unsigned long CONTENT_COOLDOWN_MS = 5000;
constexpr unsigned long RATE_LIMIT_COOLDOWN_MS = 60000;

constexpr size_t CONTENT_COUNT =
    static_cast<size_t>(ContentType::COUNT);

struct ContentCooldown {
    unsigned long startedAt = 0;
    unsigned long duration = 0;
};

ContentCooldown cooldowns[CONTENT_COUNT];

uint32_t requestedDateKeys[CONTENT_COUNT] = {};

String renderedText;

ContentType renderedType = ContentType::COUNT;


// ========================================
// UI components
// ========================================

Button historyButton(8, 70, 148, 60, "History");

Button sportsButton(164, 70, 148, 60, "Sports");

Button bibleButton(8, 138, 148, 60, "Bible");

Button jokeButton(164, 138, 148, 60, "Dad Joke");

Button settingsButton(8, 204, 304, 32, "Settings");

Button wifiSetupButton(8, 128, 304, 48, "Configure Wi-Fi");

Button backButton(8, 188, 96, 44, "Back");

Button readButton(112, 188, 200, 44, "Read Aloud");

Button contentBackButton(8, 188, 68, 44, "Back");

Button newJokeButton(84, 188, 116, 44, "New Joke");

Button refreshButton(84, 188, 116, 44, "Refresh");

Button retryButton(84, 188, 116, 44, "Retry");

Button contentReadButton(208, 188, 104, 44, "Read Aloud");

Button previousPageButton(8, 153, 68, 29, "< Prev");

Button nextPageButton(244, 153, 68, 29, "Next >");

// Content display area.
constexpr int16_t CONTENT_X = 10;
constexpr int16_t CONTENT_Y = 58;
constexpr int16_t CONTENT_WIDTH = 300;
constexpr int16_t CONTENT_HEIGHT = 92;

// ========================================
// Forward declarations
// ========================================

void navigateTo(Screen screen);

void drawActiveContentScreen();

void requestContent(ContentType type);


ContentType activeContentType() {

    switch (currentScreen) {
        case Screen::DAD_JOKE:
            return ContentType::DAD_JOKE;
        case Screen::BIBLE:
            return ContentType::BIBLE;

        // Activate these after their services
        // have been implemented.
        case Screen::HISTORY:
        case Screen::SPORTS:
        default:
            return ContentType::COUNT;
    }
}

const char* contentTitle(ContentType type) {

    switch (type) {
        case ContentType::DAD_JOKE:
            return "Dad Joke";
        case ContentType::BIBLE:
            return "Verse of the Day";
        case ContentType::HISTORY:
            return "Today in History";
        case ContentType::SPORTS:
            return "Volunteers";
        default:
            return "Content";
    }
}

bool isDailyContent(ContentType type) {

    return type == ContentType::BIBLE ||
           type == ContentType::HISTORY;
}

uint32_t currentDateKey() {

    if (!clockService.isSynchronized()) {
        return 0;
    }

    time_t now = time(nullptr);
    struct tm localTime{};

    if (!localtime_r(&now, &localTime)) {
        return 0;
    }

    return
        (localTime.tm_year + 1900) * 10000UL +
        (localTime.tm_mon + 1) * 100UL +
        localTime.tm_mday;
}


// ========================================
// Hardware initialization
// ========================================

void initializeDisplay() {

    tft.init();
    tft.setRotation(1);

    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    TN_ORANGE = tft.color565(255, 130, 0);

    Serial.printf("Display: %d x %d\n", tft.width(), tft.height());
}

// ========================================
// Shared UI components
// ========================================

void drawHeader(const char* title) {

    tft.fillRoundRect(6, 6, 308, 38, 6, TN_ORANGE);

    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_BLACK, TN_ORANGE);

    tft.drawString(title, 160, 25, 4);
}

void drawStatusBar() {

    tft.fillRect(8, 45, 304, 23, DARK_GRAY);

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(clockService.getDate(), 10, 50, 2);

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

    tft.drawString(status, 310, 50, 2);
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

void drawContentScreen(const char* title, const char* message) {
    tft.fillScreen(DARK_GRAY);

    drawHeader(title);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(message, 160, 100, 4);

    tft.drawString("API integration pending", 160, 142, 2);

    backButton.draw(tft, TN_ORANGE, TFT_BLACK, 2);

    readButton.draw(tft, BUTTON_GRAY, TFT_WHITE, 2);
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

        tft.drawString("Connect to Wi-Fi:", 160, 58, 2);

        tft.drawString(NetworkConfig::AP_NAME, 160, 78, 2);

        String password =String("Password: ") + NetworkConfig::AP_PASSWORD;

        tft.drawString(password, 160, 98, 2);

        tft.drawString("Open: 192.168.4.1", 160, 116, 2);

        Button cancelButton(8, 128, 304, 48, "Cancel Setup");

        cancelButton.draw(tft, BUTTON_GRAY, TFT_WHITE, 4);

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


bool isContentCooldownActive(ContentType type) {
    const ContentCooldown& cooldown = cooldowns[static_cast<size_t>(type)];

    return millis() - cooldown.startedAt < cooldown.duration;
}

void startContentCooldown(ContentType type, unsigned long duration) {
    ContentCooldown& cooldown = cooldowns[static_cast<size_t>(type)];

    cooldown.startedAt = millis();
    cooldown.duration = duration;
}

bool canRequestContent(ContentType type) {
    return type != ContentType::COUNT && contentWorker.isReady() && !contentWorker.isBusy() && wifiService.isConnected() && clockService.isSynchronized() && !isContentCooldownActive(type);
}


// ========================================
// Dad Joke content rendering
// ========================================


void drawContentMessage(const char* title, const char* subtitle) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(title, 160, 85, 4);
    tft.drawString(subtitle, 160, 120, 2);
}

void prepareContentText(ContentType type) {

    const ContentEntry& entry = contentStore.get(type);

    if (renderedType == type && renderedText == entry.text) {
        return;
    }

    renderedType = type;
    renderedText = entry.text;

    textRenderer.prepare(renderedText, CONTENT_WIDTH, CONTENT_HEIGHT, 4);
}

void drawContentPageControls() {

    size_t page = textRenderer.getPage();
    size_t total = textRenderer.getPageCount();

    if (total > 1) {

        previousPageButton.draw(tft, page > 1 ? TN_ORANGE : BUTTON_GRAY, page > 1 ? TFT_BLACK : TFT_WHITE, 2);

        nextPageButton.draw(tft, page < total ? TN_ORANGE : BUTTON_GRAY, page < total ? TFT_BLACK : TFT_WHITE, 2);
    }

    String indicator = String(page) + "/" + String(total);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    tft.drawString(indicator, 160, 167, 2);
}

void drawActiveContentScreen() {

    ContentType type = activeContentType();

    if (type == ContentType::COUNT) {
        return;
    }

    const ContentEntry& entry = contentStore.get(type);

    tft.fillScreen(DARK_GRAY);

    drawHeader(contentTitle(type));

    if (entry.state == ContentState::LOADING) {

        drawContentMessage("Retrieving content...", "You can go back");

    } else if (entry.hasContent()) {

        prepareContentText(type);

        textRenderer.drawPage(CONTENT_X, CONTENT_Y, TFT_WHITE, DARK_GRAY);

        drawContentPageControls();

        const char* status = "";

        if (entry.state == ContentState::ERROR) {
            status = "Cached - refresh failed";

        } else if (isDailyContent(type) && currentDateKey() != 0 && entry.fetchedDateKey != currentDateKey()) {
            status = "Previous day - refresh";
        } else if (!wifiService.isConnected()) {
            status = "Offline - cached";
        }

        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(TN_ORANGE, DARK_GRAY);

        tft.drawString(status, 160, 50, 1);

    } else if (entry.state == ContentState::ERROR) {
        drawContentMessage("Unable to load", "Check Wi-Fi or retry");
    } else if (contentWorker.isBusy()) {
        drawContentMessage("Please wait", "Another request is running");
    } else if (!wifiService.isConnected()) {
        drawContentMessage("Offline", "Connect to Wi-Fi");
    } else if (!clockService.isSynchronized()) {
        drawContentMessage("Setting clock...", "Wait, then press Refresh");
    } else {
        drawContentMessage("No content loaded", "Press the button below");
    }

    contentBackButton.draw(tft, TN_ORANGE, TFT_BLACK, 2);

    bool enabled = canRequestContent(type);

    uint16_t bg = enabled ? TN_ORANGE : BUTTON_GRAY;

    uint16_t fg = enabled ? TFT_BLACK : TFT_WHITE;

    if (entry.state == ContentState::ERROR) {
        retryButton.draw(tft, bg, fg, 2);
    } else if (type == ContentType::DAD_JOKE) {
        newJokeButton.draw(tft, bg, fg, 2);
    } else {
        refreshButton.draw(tft, bg, fg, 2);
    }

    // Read Aloud remains inactive until
    // our speech implementation is ready.
    contentReadButton.draw(tft, BUTTON_GRAY, TFT_WHITE, 2);
}

void requestContent(ContentType type) {

    if (type == ContentType::COUNT) {
        return;
    }

    if (!canRequestContent(type)) {
        return;
    }

    if (!contentWorker.request(type)) {

        contentStore.setError(type, "Unable to start request");

    } else {
        requestedDateKeys[static_cast<size_t>(type)] = currentDateKey();

        contentStore.setLoading(type);

        startContentCooldown(type, CONTENT_COOLDOWN_MS);
    }

    if (activeContentType() == type) {
        drawActiveContentScreen();
    }
}


// ========================================
// Process background results
// ========================================


void processContentResults() {

    static ContentResult result;

    if (!contentWorker.pollResult(result)) {
        return;
    }

    if (result.type == ContentType::COUNT) {
        return;
    }

    contentStore.applyResult(result);

    ContentEntry& entry = contentStore.get(result.type);

    if (result.success) {

        entry.fetchedDateKey =requestedDateKeys[static_cast<size_t>(result.type)];

        Serial.printf("[Content] Cached type: %u\n", static_cast<unsigned int>(result.type));

        Serial.println(result.text);

    } else {
        Serial.printf("[Content] Error: %s\n", result.error);

        if (strcmp(result.error, "HTTP status 429") == 0) {

            startContentCooldown(result.type, RATE_LIMIT_COOLDOWN_MS);
            Serial.println("[Content] Rate limited");
        }
    }

    // Redraw any active content screen because
    // the worker is now available again.
    if (activeContentType() != ContentType::COUNT) {
        drawActiveContentScreen();
    } else if (currentScreen == Screen::SETTINGS) {
        drawSettingsScreen();
    }
}


void openContentScreen(ContentType type) {

    const ContentEntry& entry = contentStore.get(type);

    bool needsContent = entry.state == ContentState::EMPTY;

    bool dateChanged = isDailyContent(type) && entry.hasContent() && currentDateKey() != 0 && entry.fetchedDateKey != currentDateKey();

    if (needsContent || dateChanged) {
        requestContent(type);
    }

    drawActiveContentScreen();
}



void navigateTo(Screen screen) {

    currentScreen = screen;

    switch (screen) {

        case Screen::HOME:
            drawHomeScreen();
            break;
        case Screen::HISTORY:
            drawContentScreen("History", "Today in History");
            break;
        case Screen::SPORTS:
            drawContentScreen("Sports", "Go Vols!");
            break;
        case Screen::BIBLE:
            openContentScreen(ContentType::BIBLE);
            break;
        case Screen::DAD_JOKE:
            openContentScreen(ContentType::DAD_JOKE);
            break;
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


void handleContentTouch(const TouchPoint& point) {
    ContentType type = activeContentType();

    if (type == ContentType::COUNT) {
        return;
    }

    int x = point.x;
    int y = point.y;

    if (contentBackButton.contains(x, y)) {
        navigateTo(Screen::HOME);
        return;
    }

    // Refresh, Retry, and New Joke all
    // occupy the same button rectangle.
    if (refreshButton.contains(x, y)) {
        requestContent(type);
        return;
    }

    const ContentEntry& entry = contentStore.get(type);

    if (entry.hasContent() && entry.state != ContentState::LOADING) {
        if (previousPageButton.contains(x, y) && textRenderer.previousPage()) {
            drawActiveContentScreen();
        } else if (nextPageButton.contains(x, y) && textRenderer.nextPage()) {
            drawActiveContentScreen();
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

    if (activeContentType() != ContentType::COUNT) {
        handleContentTouch(point);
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

    NetworkState currentState = wifiService.getState();

    bool stateChanged = currentState != previousNetworkState;

    if (stateChanged) {
        previousNetworkState = currentState;

        if (currentState == NetworkState::CONFIGURING) {
            navigateTo(Screen::SETTINGS);
            return;
        }

        if (currentScreen == Screen::SETTINGS) {
            drawSettingsScreen();
        } else if (activeContentType() != ContentType::COUNT) {
            drawActiveContentScreen();
        }
    }

    if (stateChanged || millis() - lastStatusCheck >= 1000) {
        lastStatusCheck = millis();
        String currentDate = clockService.getDate();
        bool dateChanged = currentDate != previousDate;
        previousDate = currentDate;

        if (currentScreen == Screen::HOME && (stateChanged || dateChanged)) {
            drawStatusBar();
        }

        if (activeContentType() != ContentType::COUNT && dateChanged) {
            drawActiveContentScreen();
        }
    }
}


void updateContentUI() {

    static ContentType previousType = ContentType::COUNT;
    static bool previouslyEnabled = false;
    ContentType type = activeContentType();

    if (type == ContentType::COUNT) {
        previousType = ContentType::COUNT;
        previouslyEnabled = false;
        return;
    }

    bool enabled = canRequestContent(type);

    bool changed = type != previousType || enabled != previouslyEnabled;

    previousType = type;
    previouslyEnabled = enabled;

    if (changed) {
        drawActiveContentScreen();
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
