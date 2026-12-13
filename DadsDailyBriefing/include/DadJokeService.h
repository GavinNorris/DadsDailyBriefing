
#pragma once

#include <Arduino.h>
#include "HttpService.h"

struct DadJokeResult {
    bool success = false;

    String id;
    String joke;
    String error;
};

class DadJokeService {
public:
    explicit DadJokeService(
        HttpService& httpService
    );

    DadJokeResult fetch();

private:
    HttpService& http;
};
