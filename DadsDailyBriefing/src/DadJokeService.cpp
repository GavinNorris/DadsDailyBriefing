
#include "DadJokeService.h"
#include "certificates.h"

#include <ArduinoJson.h>

namespace {
    constexpr char API_URL[] =
        "https://icanhazdadjoke.com/";
}

DadJokeService::DadJokeService(
    HttpService& httpService
)
    : http(httpService) {
}

DadJokeResult DadJokeService::fetch() {
    DadJokeResult result;

    Serial.println("[DadJoke] Requesting joke");

    HttpResponse response = http.get(
        API_URL,
        Certificates::DAD_JOKE_ROOT_CA
    );

    if (!response.success) {
        result.error = response.error;
        return result;
    }

    // Deserialize the JSON response.
    JsonDocument doc;

    DeserializationError error = deserializeJson(
        doc,
        response.body
    );

    if (error) {
        result.error =
            String("JSON parsing failed: ") +
            error.c_str();

        return result;
    }

    // Validate the response structure.
    if (!doc["joke"].is<const char*>()) {
        result.error = "Missing joke in response";
        return result;
    }

    result.id = doc["id"] | "";
    result.joke = doc["joke"].as<String>();

    result.joke.trim();

    if (result.joke.isEmpty()) {
        result.error = "Received an empty joke";
        return result;
    }

    result.success = true;

    Serial.println("[DadJoke] Joke retrieved");

    return result;
}
