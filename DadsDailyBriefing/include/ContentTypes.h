
#pragma once

#include <Arduino.h>
#include <type_traits>

// Supported content categories.
enum class ContentType : uint8_t {
    DAD_JOKE,
    HISTORY,
    SPORTS,
    BIBLE,
    COUNT
};

// Current state of a content category.
enum class ContentState : uint8_t {
    EMPTY,
    LOADING,
    READY,
    ERROR
};

// Maximum sizes include the null terminator.
constexpr size_t CONTENT_TEXT_CAPACITY = 4096;
constexpr size_t CONTENT_ID_CAPACITY = 64;
constexpr size_t CONTENT_ERROR_CAPACITY = 160;

// Message sent from the UI to the worker.
struct ContentRequest {
    ContentType type;
    uint32_t dateKey;
};

// Message returned from the worker to the UI.
struct ContentResult {
    ContentType type;

    bool success;

    char id[CONTENT_ID_CAPACITY];
    char text[CONTENT_TEXT_CAPACITY];
    char error[CONTENT_ERROR_CAPACITY];

    uint32_t durationMs;
};

// Verify that these structures can safely
// be copied as raw bytes by FreeRTOS.
static_assert(
    std::is_trivially_copyable<ContentRequest>::value,
    "ContentRequest must be trivially copyable"
);

static_assert(
    std::is_trivially_copyable<ContentResult>::value,
    "ContentResult must be trivially copyable"
);
