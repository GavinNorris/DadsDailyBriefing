
#include "TimeService.h"
#include "network_config.h"

void TimeService::synchronize() {
    Serial.println("[Time] Starting NTP synchronization");

    configTzTime(
        NetworkConfig::TIME_ZONE,
        NetworkConfig::NTP_SERVER_1,
        NetworkConfig::NTP_SERVER_2
    );
}

void TimeService::update(bool networkConnected) {
    // Start synchronization whenever Wi-Fi connects.
    if (networkConnected && !wasConnected) {
        synchronize();
    }

    wasConnected = networkConnected;

    if (isSynchronized() && !synchronizationReported) {
        synchronizationReported = true;

        Serial.println("[Time] Clock synchronized");

        Serial.print("[Time] Date: ");
        Serial.println(getDate());

        Serial.print("[Time] Local time: ");
        Serial.println(getTime());
    }
}

bool TimeService::isSynchronized() const {
    time_t now = time(nullptr);

    // January 1, 2024 UTC.
    // Reject obviously uninitialized clock values.
    return now >= 1704067200;
}

bool TimeService::readLocalTime(
    struct tm& result
) const {
    if (!isSynchronized()) {
        return false;
    }

    time_t now = time(nullptr);

    return localtime_r(&now, &result) != nullptr;
}

String TimeService::getDate() const {
    struct tm localTime;

    if (!readLocalTime(localTime)) {
        return "Date unavailable";
    }

    char buffer[40];

    strftime(
        buffer,
        sizeof(buffer),
        "%a, %b %d",
        &localTime
    );

    return String(buffer);
}

String TimeService::getTime() const {
    struct tm localTime;

    if (!readLocalTime(localTime)) {
        return "--:--";
    }

    char buffer[20];

    strftime(
        buffer,
        sizeof(buffer),
        "%I:%M %p",
        &localTime
    );

    return String(buffer);
}

int TimeService::getMonth() const {
    struct tm localTime;

    if (!readLocalTime(localTime)) {
        return 0;
    }

    return localTime.tm_mon + 1;
}

int TimeService::getDay() const {
    struct tm localTime;

    if (!readLocalTime(localTime)) {
        return 0;
    }

    return localTime.tm_mday;
}

int TimeService::getYear() const {
    struct tm localTime;

    if (!readLocalTime(localTime)) {
        return 0;
    }

    return localTime.tm_year + 1900;
}
