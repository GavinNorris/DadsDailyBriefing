#pragma once

#include <Arduino.h>
#include "HttpService.h"

struct BibleResult {
    bool success = false;

    String reference;
    String verse;
    String version;
    String attribution;
    String error;
};

class BibleService {
public:
    explicit BibleService(HttpService& httpService);

    BibleResult fetch();

private:
    HttpService& http;
};
