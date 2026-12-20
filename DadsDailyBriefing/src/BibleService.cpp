#include "BibleService.h"
#include "certificates.h"

#include <ArduinoJson.h>

namespace {
    constexpr char API_URL[] =
        "https://beta.ourmanna.com/api/v1/get"
        "?format=json&order=daily";
}

BibleService::BibleService(
    HttpService& httpService
)
    : http(httpService) {
}

BibleResult BibleService::fetch() {

    BibleResult result;

    Serial.println("[Bible] Requesting daily verse");

    // Initially reuse our existing trusted CA collection.
    HttpResponse response = http.get(
        API_URL,
        Certificates::DAD_JOKE_ROOT_CA
    );

    if (!response.success) {
        result.error = response.error;
        return result;
    }

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(doc, response.body);

    if (error) {
        result.error =
            String("JSON parsing failed: ") +
            error.c_str();

        return result;
    }

    JsonVariantConst details =
        doc["verse"]["details"];

    if (!details["text"].is<const char*>() ||
        !details["reference"].is<const char*>()) {

        result.error = "Invalid verse response";
        return result;
    }

    result.verse =
        details["text"].as<String>();

    result.reference =
        details["reference"].as<String>();

    result.version =
        details["version"] | "";

    result.attribution =
        doc["verse"]["notice"] | "OurManna.com";

    result.verse.trim();
    result.reference.trim();
    result.version.trim();

    if (result.verse.isEmpty() ||
        result.reference.isEmpty()) {

        result.error = "Empty verse response";
        return result;
    }

    result.success = true;

    Serial.printf(
        "[Bible] Retrieved %s (%s)\n",
        result.reference.c_str(),
        result.version.c_str()
    );

    return result;
}
