
#pragma once

namespace NetworkConfig {

    // Name of the temporary Wi-Fi setup network.
    constexpr char AP_NAME[] = "DadsBriefing-Setup";

    // Temporary setup network password.
    // Replace before giving the device to Dad.
    constexpr char AP_PASSWORD[] = "GoVols2026";

    // Time allowed for an initial connection.
    constexpr unsigned long CONNECT_TIMEOUT_MS = 15000;

    // Time between reconnection attempts.
    constexpr unsigned long RECONNECT_INTERVAL_MS = 30000;

    // Maximum time the setup portal stays available.
    constexpr unsigned long PORTAL_TIMEOUT_MS = 300000;

    // NTP servers.
    constexpr char NTP_SERVER_1[] = "pool.ntp.org";
    constexpr char NTP_SERVER_2[] = "time.nist.gov";

    // US Central Time, including daylight saving.
    constexpr char TIME_ZONE[] =
        "CST6CDT,M3.2.0/2,M11.1.0/2";
}
