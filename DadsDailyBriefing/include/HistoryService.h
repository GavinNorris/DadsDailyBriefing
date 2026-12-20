#pragma once

#include "HttpService.h"
#include "BriefingResult.h"

class HistoryService {
public:
    explicit HistoryService(HttpService& httpService);

    BriefingResult fetch(uint32_t dateKey);

private:
    HttpService& http;
};