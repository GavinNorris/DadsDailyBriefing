#pragma once

#include <Arduino.h>

struct BriefingResult {
    bool success = false;

    String id;
    String text;
    String error;
};