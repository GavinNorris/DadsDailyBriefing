#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

struct HttpResponse {
    bool success = false;
    int statusCode = 0;
    String body;
    String error;
};

class HttpService {
public:
    HttpResponse get(const String& url, const char* rootCertificate);

    HttpResponse getFilteredJson(const String& url, const char* rootCertificate, const JsonDocument& filter, JsonDocument& output);
};