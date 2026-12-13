
#include "HttpService.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

namespace {
    constexpr uint16_t HTTP_TIMEOUT_MS = 10000;
    constexpr int32_t CONNECT_TIMEOUT_MS = 5000;
    constexpr size_t MAX_RESPONSE_BYTES = 4096;
}

HttpResponse HttpService::get(
    const String& url,
    const char* rootCertificate
) {
    HttpResponse response;

    // Verify network availability.
    if (WiFi.status() != WL_CONNECTED) {
        response.error = "Wi-Fi not connected";
        return response;
    }

    // Certificate validation requires a valid clock.
    if (time(nullptr) < 1704067200) {
        response.error = "System clock not synchronized";
        return response;
    }

    if (!url.startsWith("https://")) {
        response.error = "HTTPS required";
        return response;
    }

    Serial.printf(
        "[HTTP] GET %s\n",
        url.c_str()
    );

    Serial.printf(
        "[HTTP] Free heap before request: %u\n",
        ESP.getFreeHeap()
    );

time_t now = time(nullptr);

struct tm utcTime;

gmtime_r(&now, &utcTime);

char timeBuffer[40];

strftime(
    timeBuffer,
    sizeof(timeBuffer),
    "%Y-%m-%d %H:%M:%S UTC",
    &utcTime
);

Serial.printf(
    "[TLS] Current UTC time: %s\n",
    timeBuffer
);

Serial.printf(
    "[TLS] CA data size: %u bytes\n",
    static_cast<unsigned int>(
        strlen(rootCertificate)
    )
);

    // Configure encrypted, authenticated transport.
    WiFiClientSecure client;

    client.setCACert(rootCertificate);
    client.setHandshakeTimeout(10);

    HTTPClient http;

    http.setConnectTimeout(CONNECT_TIMEOUT_MS);
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.setReuse(false);

    // Simplify response framing for this first integration.
    http.useHTTP10(true);

    if (!http.begin(client, url)) {
        response.error = "Failed to initialize HTTP request";
        return response;
    }

    http.setUserAgent("DadsDailyBriefing/0.2.0");

    http.addHeader(
        "Accept",
        "application/json"
    );

    http.addHeader(
        "Accept-Encoding",
        "identity"
    );

    response.statusCode = http.GET();

    Serial.printf(
        "[HTTP] Status: %d\n",
        response.statusCode
    );

    if (response.statusCode != HTTP_CODE_OK) {

        if (response.statusCode < 0) {
            response.error = HTTPClient::errorToString(
                response.statusCode
            );
        } else {
            response.error =
                String("HTTP status ") +
                response.statusCode;
        }

        http.end();
        return response;
    }

    int contentLength = http.getSize();

    // Reject oversized responses when their length is known.
    if (contentLength > static_cast<int>(MAX_RESPONSE_BYTES)) {
        response.error = "Response too large";
        http.end();
        return response;
    }

    // Read into a bounded buffer.
    WiFiClient& stream = http.getStream();

    unsigned long lastData = millis();
    size_t bytesRead = 0;

    while (contentLength != 0) {

        int available = stream.available();

        if (available > 0) {
            int value = stream.read();

            if (value < 0) {
                continue;
            }

            if (bytesRead >= MAX_RESPONSE_BYTES) {
                response.error = "Response too large";
                response.body = "";
                http.end();
                return response;
            }

            if (!response.body.concat(
                    static_cast<char>(value))) {
                response.error = "Insufficient memory";
                response.body = "";
                http.end();
                return response;
            }

            bytesRead++;

            if (contentLength > 0) {
                contentLength--;
            }

            lastData = millis();
        }
        else if (!stream.connected()) {

            if (contentLength > 0) {
                response.error = "Incomplete response";
                response.body = "";
                http.end();
                return response;
            }

            break;
        }
        else {
            if (millis() - lastData >= HTTP_TIMEOUT_MS) {
                response.error = "Response read timeout";
                response.body = "";
                http.end();
                return response;
            }

            delay(1);
        }
    }

    http.end();

    response.success = true;

    Serial.printf(
        "[HTTP] Response size: %u bytes\n",
        static_cast<unsigned int>(bytesRead)
    );

    return response;
}
