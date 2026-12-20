#include "SportsService.h"
#include "certificates.h"

namespace {
    constexpr char API_URL[] =
        "https://site.api.espn.com/apis/site/v2/sports/football/college-football/teams/2633";
}

SportsService::SportsService(HttpService& httpService)
    : http(httpService) {
}

BriefingResult SportsService::fetch() {
    BriefingResult result;

    Serial.println("[Sports] Requesting Tennessee football information");

    JsonDocument filter;

    filter["team"]["id"] = true;
    filter["team"]["displayName"] = true;
    filter["team"]["standingSummary"] = true;

    filter["team"]["record"]["items"][0]["name"] = true;
    filter["team"]["record"]["items"][0]["type"] = true;
    filter["team"]["record"]["items"][0]["summary"] = true;

    filter["team"]["nextEvent"][0]["name"] = true;
    filter["team"]["nextEvent"][0]["shortName"] = true;
    filter["team"]["nextEvent"][0]["date"] = true;

    filter["team"]["nextEvent"][0]["competitions"][0]["status"]["type"]["state"] = true;
    filter["team"]["nextEvent"][0]["competitions"][0]["status"]["type"]["detail"] = true;
    filter["team"]["nextEvent"][0]["competitions"][0]["status"]["type"]["shortDetail"] = true;

    JsonDocument doc;

    HttpResponse response = http.getFilteredJson(
        API_URL, Certificates::DAD_JOKE_ROOT_CA, filter, doc
    );

    if (!response.success) {
        result.error = response.error;
        return result;
    }

    JsonObjectConst team = doc["team"].as<JsonObjectConst>();

    if (team.isNull()) {
        result.error = "Invalid team response";
        return result;
    }

    String teamName = team["displayName"] | "";

    if (!teamName.equalsIgnoreCase("Tennessee Volunteers")) {
        result.error = "Unexpected team in response";
        return result;
    }

    String content = teamName;

    bool hasTeamInfo = false;
    String record;

    // Find the team's overall record.
    JsonArrayConst records = team["record"]["items"].as<JsonArrayConst>();

    for (JsonObjectConst item : records) {
        String type = item["type"] | "";
        String name = item["name"] | "";

        if (type == "total" || type == "overall" || name.equalsIgnoreCase("overall")) {
            record = item["summary"] | "";

            if (!record.isEmpty()) {
                break;
            }
        }
    }

    if (!record.isEmpty()) {
        content += "\n\nRecord: " + record;
        hasTeamInfo = true;
    }

    // Conference standing.
    String standing = team["standingSummary"] | "";

    if (!standing.isEmpty()) {
        content += "\n" + standing;
        hasTeamInfo = true;
    }

    // Next game, if ESPN provides one.
    JsonObjectConst nextEvent = team["nextEvent"][0].as<JsonObjectConst>();

    if (!nextEvent.isNull()) {
        String game = nextEvent["name"] | "";

        if (game.isEmpty()) {
            game = nextEvent["shortName"] | "";
        }

        String gameDate = nextEvent["date"] | "";

        JsonVariantConst status = nextEvent["competitions"][0]["status"]["type"];

        String gameStatus = status["detail"] | "";

        if (gameStatus.isEmpty()) {
            gameStatus = status["shortDetail"] | "";
        }

        if (!game.isEmpty()) {
            content += "\n\nNext listed game:\n" + game;
            hasTeamInfo = true;

            if (!gameStatus.isEmpty()) {
                content += "\n" + gameStatus;
            } else if (gameDate.length() >= 10 && gameDate.endsWith("Z")) {
                content += "\nUTC date: " + gameDate.substring(0, 10);
            }
        }
    } else {
        content += "\n\nNext game not listed.";
    }

    if (!hasTeamInfo) {
        result.error = "Team information unavailable";
        return result;
    }

    content += "\n\nSource: ESPN";

    result.id = "2633";
    result.text = content;
    result.success = true;

    Serial.println("[Sports] Team information retrieved");
    Serial.println(result.text);

    return result;
}