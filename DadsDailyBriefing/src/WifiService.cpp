
#include "WiFiService.h"
#include "network_config.h"

void WiFiService::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.persistent(true);

    manager.setDebugOutput(true);
    manager.setWiFiAPChannel(1);
    manager.setWiFiAPHidden(false);

    // Allow the application loop to continue
    // while the configuration portal is open.
    manager.setConfigPortalBlocking(false);

    manager.setConnectTimeout(15);
    manager.setSaveConnectTimeout(15);

    // Hide unnecessary administrative features.
    manager.setShowInfoUpdate(false);
    manager.setShowInfoErase(false);
    manager.setShowPassword(false);

    const char* menu[] = {"wifi", "exit"};
    manager.setMenu(menu, 2);

    WiFi.setAutoReconnect(true);

    if (manager.getWiFiIsSaved()) {
        connectSavedNetwork();
    } else {
        startSetup();
    }
}

void WiFiService::connectSavedNetwork() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    WiFi.begin();

    connectionStarted = millis();
    lastReconnectAttempt = millis();

    setState(NetworkState::CONNECTING);
}

void WiFiService::update() {
    unsigned long now = millis();

    // Service the temporary configuration portal.
    if (state == NetworkState::CONFIGURING) {
        manager.process();

        if (WiFi.status() == WL_CONNECTED) {
            if (manager.getConfigPortalActive()) {
                manager.stopConfigPortal();
            }

            WiFi.mode(WIFI_STA);
            WiFi.setAutoReconnect(true);

            initialConnection = false;
            setState(NetworkState::CONNECTED);

            return;
        }

        // Close the portal after five minutes
        // or if the user exits from the browser.
        if (!manager.getConfigPortalActive() ||
            now - portalStarted >=
                NetworkConfig::PORTAL_TIMEOUT_MS) {

            cancelSetup();
        }

        return;
    }

    // Check whether a network is connected.
    if (WiFi.status() == WL_CONNECTED) {
        initialConnection = false;
        setState(NetworkState::CONNECTED);
        return;
    }

    // Detect a lost connection.
    if (state == NetworkState::CONNECTED) {
        connectionStarted = now;
        lastReconnectAttempt = now;

        setState(NetworkState::CONNECTING);
    }

    // Handle connection timeout.
    if (state == NetworkState::CONNECTING) {
        if (now - connectionStarted >=
            NetworkConfig::CONNECT_TIMEOUT_MS) {

            if (initialConnection) {
                startSetup();
            } else {
                setState(NetworkState::OFFLINE);
            }
        }

        return;
    }

    // Retry periodically after a connection failure.
    if (state == NetworkState::OFFLINE &&
        now - lastReconnectAttempt >=
            NetworkConfig::RECONNECT_INTERVAL_MS) {

        if (manager.getWiFiIsSaved()) {
            connectSavedNetwork();
        } else {
            lastReconnectAttempt = now;
        }
    }
}

void WiFiService::startSetup() {
    initialConnection = false;

    WiFi.setAutoReconnect(false);

    // Disconnect without erasing saved credentials.
    WiFi.disconnect(false, false);

    portalStarted = millis();

    manager.startConfigPortal(
        NetworkConfig::AP_NAME,
        NetworkConfig::AP_PASSWORD
    );

    if (manager.getConfigPortalActive()) {
        setState(NetworkState::CONFIGURING);
    } else {
        cancelSetup();
    }
}

void WiFiService::cancelSetup() {
    if (manager.getConfigPortalActive()) {
        manager.stopConfigPortal();
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    initialConnection = false;

    if (manager.getWiFiIsSaved()) {
        connectSavedNetwork();
    } else {
        lastReconnectAttempt = millis();

        setState(NetworkState::OFFLINE);
    }
}

bool WiFiService::isConnected() const {
    return state == NetworkState::CONNECTED &&
           WiFi.status() == WL_CONNECTED;
}

bool WiFiService::isPortalActive() {
    return manager.getConfigPortalActive();
}

NetworkState WiFiService::getState() const {
    return state;
}

String WiFiService::getSSID() const {
    return isConnected() ? WiFi.SSID() : "";
}

String WiFiService::getIPAddress() const {
    return isConnected()
        ? WiFi.localIP().toString()
        : "";
}

void WiFiService::setState(NetworkState newState) {
    if (state == newState) {
        return;
    }

    state = newState;

    switch (state) {
        case NetworkState::OFFLINE:
            Serial.println("[WiFi] Offline");
            break;

        case NetworkState::CONNECTING:
            Serial.println("[WiFi] Connecting...");
            break;

        case NetworkState::CONFIGURING:
            Serial.println("[WiFi] Setup portal active");
            Serial.println("[WiFi] Open 192.168.4.1");
            break;

        case NetworkState::CONNECTED:
            Serial.println("[WiFi] Connected");

            Serial.print("[WiFi] Network: ");
            Serial.println(WiFi.SSID());

            Serial.print("[WiFi] IP: ");
            Serial.println(WiFi.localIP());
            break;
    }
}
