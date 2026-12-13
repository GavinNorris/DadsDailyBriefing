
#pragma once

#include <Arduino.h>

struct HttpResponse {
    bool success = false;

    int statusCode = 0;

    String body;
    String error;
};

class HttpService {
public:
    HttpResponse get(
        const String& url,
        const char* rootCertificate
    );
};
