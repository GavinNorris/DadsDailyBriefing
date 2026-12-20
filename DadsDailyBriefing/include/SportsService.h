#pragma once

#include "HttpService.h"
#include "BriefingResult.h"

class SportsService {
public:
    explicit SportsService(HttpService& httpService);

    BriefingResult fetch();

private:
    HttpService& http;
};