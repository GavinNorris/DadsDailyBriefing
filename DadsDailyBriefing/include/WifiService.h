
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>

enum class NetworkState {
    OFFLINE,
    CONNECTING,
    CONFIGURING,
    CONNECTED
};

class WiFiService {
public:
    void begin();
    void update();

    bool isConnected() const;
    bool isPortalActive();

    NetworkState getState() const;

    String getSSID() const;
    String getIPAddress() const;

    void startSetup();
    void cancelSetup();

private:
    WiFiManager manager;

    NetworkState state = NetworkState::OFFLINE;

    unsigned long connectionStarted = 0;
    unsigned long lastReconnectAttempt = 0;
    unsigned long portalStarted = 0;

    bool initialConnection = true;

    void setState(NetworkState newState);
    void connectSavedNetwork();
};
