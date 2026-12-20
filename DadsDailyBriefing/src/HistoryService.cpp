#include "HistoryService.h"
#include "certificates.h"

namespace {
    constexpr char API_URL[] =
        "https://en.wikipedia.org/api/rest_v1/feed/onthisday/selected/";
}

HistoryService::HistoryService(HttpService& httpService)
    : http(httpService) {
}

BriefingResult HistoryService::fetch(uint32_t dateKey) {
    BriefingResult result;

    unsigned int month = (dateKey / 100) % 100;
    unsigned int day = dateKey % 100;

    if (dateKey == 0 || month < 1 || month > 12 || day < 1 || day > 31) {
        result.error = "Invalid history date";
        return result;
    }

    char datePath[6];

    snprintf(datePath, sizeof(datePath), "%02u/%02u", month, day);

    String url = String(API_URL) + datePath;

    Serial.printf("[History] Requesting events for %s\n", datePath);

    // Retain only relevant historical information.
    JsonDocument filter;

    filter["selected"][0]["year"] = true;
    filter["selected"][0]["text"] = true;
    filter["selected"][0]["pages"][0]["title"] = true;
    filter["selected"][0]["pages"][0]["content_urls"]["desktop"]["page"] = true;

    JsonDocument doc;

    HttpResponse response = http.getFilteredJson(
        url, Certificates::DAD_JOKE_ROOT_CA, filter, doc
    );

    if (!response.success) {
        result.error = response.error;
        return result;
    }

    JsonArrayConst events = doc["selected"].as<JsonArrayConst>();

    if (events.isNull() || events.size() == 0) {
        result.error = "No historical events found";
        return result;
    }

    Serial.printf("[History] Events available: %u\n",
                  static_cast<unsigned int>(events.size()));

    // Choose the first valid selected event.
    for (JsonObjectConst event : events) {
        if (!event["text"].is<const char*>() || !event["year"].is<int>()) {
            continue;
        }

        String description = event["text"].as<String>();
        description.trim();

        if (description.isEmpty()) {
            continue;
        }

        int year = event["year"].as<int>();

        String yearText = year < 0
            ? String(-year) + " BCE"
            : String(year);

        String articleTitle = event["pages"][0]["title"] | "";
        String articleUrl = event["pages"][0]["content_urls"]["desktop"]["page"] | "";

        articleTitle.replace("_", " ");

        result.id = String(dateKey) + "-" + String(year);

        result.text = yearText + "\n\n" + description;

        result.text += "\n\nSource: Wikipedia (CC BY-SA 4.0)";

        if (!articleTitle.isEmpty()) {
            result.text += "\n" + articleTitle;
        }

        if (!articleUrl.isEmpty()) {
            Serial.printf("[History] Source: %s\n", articleUrl.c_str());
        }

        result.success = true;

        Serial.printf("[History] Selected event from %s\n", yearText.c_str());

        return result;
    }

    result.error = "No valid historical event found";

    return result;
}