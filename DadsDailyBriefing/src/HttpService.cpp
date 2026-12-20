
#include "HttpService.h"
#include "certificates.h"
#include "letsencrypt_certificates.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

namespace {
    constexpr uint16_t HTTP_TIMEOUT_MS = 10000;
    constexpr int32_t CONNECT_TIMEOUT_MS = 5000;
    constexpr size_t MAX_RESPONSE_BYTES = 4096;

    constexpr size_t MAX_STREAM_BYTES = 2 * 1024 * 1024;
    constexpr unsigned long STREAM_TIMEOUT_MS = 30000;
    constexpr unsigned long STREAM_IDLE_TIMEOUT_MS = 10000;

    class BoundedHttpReader {
    public:
        explicit BoundedHttpReader(WiFiClient& client)
            : client(client), startedAt(millis()), lastDataAt(millis()) {
        }

        int read() {
            if (millis() - startedAt >= STREAM_TIMEOUT_MS) {
                failure = "Response deadline exceeded";
                return -1;
            }

            if (position < length) {
                return buffer[position++];
            }

            if (bytesReceived >= MAX_STREAM_BYTES) {
                failure = "Response exceeds stream limit";
                return -1;
            }

            while (millis() - startedAt < STREAM_TIMEOUT_MS) {
                int available = client.available();

                if (available > 0) {
                    size_t wanted = static_cast<size_t>(available);
                    size_t remaining = MAX_STREAM_BYTES - bytesReceived;

                    if (wanted > sizeof(buffer)) wanted = sizeof(buffer);
                    if (wanted > remaining) wanted = remaining;

                    int received = client.read(buffer, wanted);

                    if (received > 0) {
                        bytesReceived += received;
                        lastDataAt = millis();

                        position = 1;
                        length = received;

                        return buffer[0];
                    }
                } else if (!client.connected()) {
                    return -1;
                }

                if (millis() - lastDataAt >= STREAM_IDLE_TIMEOUT_MS) {
                    failure = "Response read timeout";
                    return -1;
                }

                delay(1);
            }

            failure = "Response deadline exceeded";
            return -1;
        }

        size_t readBytes(char* destination, size_t requested) {
            size_t count = 0;

            while (count < requested) {
                int value = read();

                if (value < 0) break;

                destination[count++] = static_cast<char>(value);
            }

            return count;
        }

        size_t getBytesReceived() const {
            return bytesReceived;
        }

        const char* getFailure() const {
            return failure;
        }

    private:
        WiFiClient& client;

        uint8_t buffer[256];

        size_t position = 0;
        size_t length = 0;
        size_t bytesReceived = 0;

        unsigned long startedAt;
        unsigned long lastDataAt;

        const char* failure = nullptr;
    };
}

HttpResponse HttpService::get(const String& url, const char* rootCertificate) {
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

strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S UTC", &utcTime);

Serial.printf("[TLS] Current UTC time: %s\n", timeBuffer);

Serial.printf("[TLS] CA data size: %u bytes\n", static_cast<unsigned int>(strlen(rootCertificate)));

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

    http.addHeader("Accept", "application/json");

    http.addHeader("Accept-Encoding", "identity");

    response.statusCode = http.GET();

    Serial.printf("[HTTP] Status: %d\n", response.statusCode);

    if (response.statusCode != HTTP_CODE_OK) {

        if (response.statusCode < 0) {
            response.error = HTTPClient::errorToString(
                response.statusCode
            );
        } else {
            response.error = String("HTTP status ") + response.statusCode;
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

            if (!response.body.concat(static_cast<char>(value))) {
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

    Serial.printf("[HTTP] Response size: %u bytes\n", static_cast<unsigned int>(bytesRead));

    return response;
}

HttpResponse HttpService::getFilteredJson(const String& url, const char* rootCertificate, const JsonDocument& filter, JsonDocument& output) {
    HttpResponse response;
    output.clear();

    if (WiFi.status() != WL_CONNECTED) {
        response.error = "Wi-Fi not connected";
        return response;
    }

    if (time(nullptr) < 1704067200) {
        response.error = "System clock not synchronized";
        return response;
    }

    if (!url.startsWith("https://")) {
        response.error = "HTTPS required";
        return response;
    }

    if (filter.overflowed()) {
        response.error = "Unable to allocate JSON filter";
        return response;
    }

    Serial.printf("[HTTP] Filtered GET %s\n", url.c_str());
    Serial.printf("[HTTP] Free heap before request: %u\n", ESP.getFreeHeap());

    WiFiClientSecure client;
    client.setCACert(Certificates::LETS_ENCRYPT_ROOT_CA);
    client.setHandshakeTimeout(10);
    Serial.printf("[TLS] CA data size: %u bytes\n", (unsigned int)sizeof(Certificates::LETS_ENCRYPT_ROOT_CA));

    HTTPClient http;

    http.setConnectTimeout(CONNECT_TIMEOUT_MS);
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.setReuse(false);
    http.useHTTP10(true);

    if (!http.begin(client, url)) {
        response.error = "Failed to initialize HTTP request";
        return response;
    }

    http.setUserAgent("DadsDailyBriefing/0.5.0 (https://github.com/GavinNorris/DadsDailyBriefing)");

    http.addHeader("Accept", "application/json");
    http.addHeader("Accept-Encoding", "identity");

    const char* headers[] = {
        "Transfer-Encoding",
        "Content-Encoding"
    };

    http.collectHeaders(headers, 2);

    response.statusCode = http.GET();

    Serial.printf("[HTTP] Status: %d\n", response.statusCode);

    if (response.statusCode != HTTP_CODE_OK) {
        if (response.statusCode < 0) {
            char tlsError[256] = {};
            int errorCode = client.lastError(tlsError, sizeof(tlsError));

            Serial.printf("[TLS] Error %d: %s\n", errorCode, tlsError);

            response.error = HTTPClient::errorToString(response.statusCode);
        } else {
            response.error = String("HTTP status ") + response.statusCode;
        }

        http.end();
        return response;
    }

    int contentLength = http.getSize();

    Serial.printf("[HTTP] Content length: %d bytes\n", contentLength);

    if (contentLength > static_cast<int>(MAX_STREAM_BYTES)) {
        response.error = "Response exceeds stream limit";
        http.end();
        return response;
    }

    String transferEncoding = http.header("Transfer-Encoding");
    String contentEncoding = http.header("Content-Encoding");

    if ((!transferEncoding.isEmpty() && !transferEncoding.equalsIgnoreCase("identity")) ||
        (!contentEncoding.isEmpty() && !contentEncoding.equalsIgnoreCase("identity"))) {
        response.error = "Unsupported response encoding";
        http.end();
        return response;
    }

    WiFiClient& stream = http.getStream();

    BoundedHttpReader reader(stream);

    DeserializationError error = deserializeJson(output, reader, DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(20));

    const char* readFailure = reader.getFailure();

    Serial.printf("[HTTP] Stream bytes received: %u\n", static_cast<unsigned int>(reader.getBytesReceived()));

    http.end();

    if (readFailure != nullptr || error || output.overflowed()) {
        if (readFailure != nullptr) {
            response.error = readFailure;
        } else if (error) {
            response.error = String("JSON parsing failed: ") + error.c_str();
        } else {
            response.error = "Filtered JSON exceeds available memory";
        }
        output.clear();
        return response;
    }

    response.success = true;
    Serial.printf("[HTTP] Filtered JSON size: %u bytes\n", static_cast<unsigned int>(measureJson(output)));
    Serial.printf("[HTTP] Free heap after parsing: %u\n", ESP.getFreeHeap());

    return response;
}