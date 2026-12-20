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
constexpr uint16_t DISABLED_TEXT = 0xBDF7;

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
constexpr unsigned long SPORTS_CACHE_DURATION_MS = 30 * 60 * 1000UL;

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

// Content navigation: four 40-pixel-high touch targets.
Button contentBackButton(4, 198, 72, 40, "Back");
Button previousPageButton(80, 198, 72, 40, "Prev");
Button nextPageButton(156, 198, 72, 40, "Next");

// Refresh, Retry and New Joke share a hit rectangle.
Button newJokeButton(232, 198, 84, 40, "New Joke");
Button refreshButton(232, 198, 84, 40, "Refresh");
Button retryButton(232, 198, 84, 40, "Retry");

// Content body: ends before the status row at y = 181.
constexpr int16_t CONTENT_X = 10;
constexpr int16_t CONTENT_Y = 45;
constexpr int16_t CONTENT_WIDTH = 300;
constexpr int16_t CONTENT_HEIGHT = 136;
constexpr int16_t CONTENT_STATUS_Y = 181;

// Future audio controls will be added when playback is functional.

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
        case Screen::HISTORY:
            return ContentType::HISTORY;
        case Screen::SPORTS:
            return ContentType::SPORTS;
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
// Shared content rendering
// ========================================

void drawContentMessage(const char* title, const char* subtitle) {
    tft.setTextSize(1);
    tft.setTextPadding(0);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, DARK_GRAY);

    uint8_t titleFont = tft.textWidth(title, 4) <= CONTENT_WIDTH ? 4 : 2;
    uint8_t subtitleFont = tft.textWidth(subtitle, 4) <= CONTENT_WIDTH ? 4 : 2;

    tft.drawString(title, 160, 93, titleFont);
    tft.drawString(subtitle, 160, 132, subtitleFont);
}

void prepareContentText(ContentType type) {
    const ContentEntry& entry = contentStore.get(type);

    // Redraws caused by Wi-Fi, cooldowns or navigation must not reset the page.
    if (renderedType == type && renderedText == entry.text) {
        return;
    }

    renderedType = type;
    renderedText = entry.text;

    textRenderer.prepare(renderedText, CONTENT_WIDTH, CONTENT_HEIGHT, 4);

    Serial.printf("[UI] Text prepared: %u pages\n", static_cast<unsigned int>(textRenderer.getPageCount()));
}

const char* contentStatus(ContentType type) {
    const ContentEntry& entry = contentStore.get(type);

    if (entry.state == ContentState::ERROR) {
        return "Saved - refresh failed";
    }

    if (isDailyContent(type) && currentDateKey() != 0 && entry.fetchedDateKey != currentDateKey()) {
        return "Previous day - refresh";
    }

    if (!wifiService.isConnected()) {
        return "Offline - saved";
    }

    if (type == ContentType::SPORTS && millis() - entry.fetchedAt >= SPORTS_CACHE_DURATION_MS) {
        return "Saved - refresh";
    }

    return "";
}

void drawContentPageControls(ContentType type) {
    tft.fillRect(8, CONTENT_STATUS_Y, 304, 17, DARK_GRAY);

    String indicator = String("Page ") + String(textRenderer.getPage()) + "/" + String(textRenderer.getPageCount());
    const char* status = contentStatus(type);

    tft.setTextSize(1);
    tft.setTextPadding(0);

    if (status[0] != '\0') {
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(TN_ORANGE, DARK_GRAY);
        tft.drawString(status, 10, 189, 2);

        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(TFT_WHITE, DARK_GRAY);
        tft.drawString(indicator, 310, 189, 2);
    } else {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(TFT_WHITE, DARK_GRAY);
        tft.drawString(indicator, 160, 189, 2);
    }
}

void drawActionButton(const Button& button, bool enabled) {
    button.draw(tft, enabled ? TN_ORANGE : BUTTON_GRAY, enabled ? TFT_BLACK : DISABLED_TEXT, 4);
}

void drawContentActions(ContentType type) {
    const ContentEntry& entry = contentStore.get(type);
    bool hasPages = entry.hasContent() && entry.state != ContentState::LOADING;

    drawActionButton(contentBackButton, true);
    drawActionButton(previousPageButton, hasPages && textRenderer.getPage() > 1);
    drawActionButton(nextPageButton, hasPages && textRenderer.getPage() < textRenderer.getPageCount());

    bool enabled = canRequestContent(type);

    if (entry.state == ContentState::ERROR) {
        drawActionButton(retryButton, enabled);
    } else if (type == ContentType::DAD_JOKE) {
        drawActionButton(newJokeButton, enabled);
    } else {
        drawActionButton(refreshButton, enabled);
    }
}

void drawContentPage(ContentType type) {
    prepareContentText(type);
    textRenderer.drawPage(CONTENT_X, CONTENT_Y, TFT_WHITE, DARK_GRAY);
    drawContentPageControls(type);
    drawContentActions(type);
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
        drawContentMessage("Loading...", "You can go back");
    } else if (entry.hasContent()) {
        drawContentPage(type);
        return;
    } else if (entry.state == ContentState::ERROR) {
        drawContentMessage("Unable to load", "Check Wi-Fi or retry");
    } else if (contentWorker.isBusy()) {
        drawContentMessage("Please wait", "Another request is running");
    } else if (!wifiService.isConnected()) {
        drawContentMessage("Offline", "Connect to Wi-Fi");
    } else if (!clockService.isSynchronized()) {
        drawContentMessage("Setting clock...", "Wait, then press Refresh");
    } else if (!contentWorker.isReady()) {
        drawContentMessage("Service unavailable", "Restart the device");
    } else {
        drawContentMessage("No content loaded", "Press the button below");
    }

    drawContentActions(type);
}

void requestContent(ContentType type) {
    if (type == ContentType::COUNT || !canRequestContent(type)) {
        return;
    }

    uint32_t dateKey = currentDateKey();

    if (!contentWorker.request(type, dateKey)) {
        contentStore.setError(type, "Unable to start request");
    } else {
        requestedDateKeys[static_cast<size_t>(type)] = dateKey;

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

        entry.fetchedDateKey = requestedDateKeys[static_cast<size_t>(result.type)];

        // A successful refresh begins a new reading session.
        if (renderedType == result.type) {
            renderedType = ContentType::COUNT;
        }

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
    // Reopening a category starts at page one.
    renderedType = ContentType::COUNT;

    const ContentEntry& entry = contentStore.get(type);

    bool needsContent = entry.state == ContentState::EMPTY;

    bool dateChanged = isDailyContent(type) && entry.hasContent() && currentDateKey() != 0 && entry.fetchedDateKey != currentDateKey();

    bool sportsCacheExpired = type == ContentType::SPORTS && entry.hasContent() && millis() - entry.fetchedAt >= SPORTS_CACHE_DURATION_MS;

    if (needsContent || dateChanged || sportsCacheExpired) {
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
            openContentScreen(ContentType::HISTORY);
            break;
        case Screen::SPORTS:
            openContentScreen(ContentType::SPORTS);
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
            drawContentPage(type);
        } else if (nextPageButton.contains(x, y) && textRenderer.nextPage()) {
            drawContentPage(type);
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

