
#pragma once

#include <Arduino.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

#include "ContentTypes.h"
#include "HttpService.h"
#include "DadJokeService.h"
#include "BibleService.h"
#include "HistoryService.h"
#include "SportsService.h"

class ContentWorker {
public:
    ContentWorker();

    // Initialize queues and background task.
    bool begin();

    // Submit a request without blocking the UI.
    bool request(ContentType type, uint32_t dateKey);

    // Check for a completed result.
    bool pollResult(ContentResult& result);

    bool isBusy() const;
    bool isReady() const;

private:
    QueueHandle_t requestQueue = nullptr;
    QueueHandle_t resultQueue = nullptr;

    TaskHandle_t taskHandle = nullptr;

    // Accessed exclusively by the main task.
    bool busy = false;

    // Used exclusively by the worker task.
    HttpService http;
    DadJokeService dadJokeService;
    BibleService bibleService;
    HistoryService historyService;
    SportsService sportsService;

    static void taskEntry(void* parameter);

    void run();

    void processRequest(
        const ContentRequest& request,
        ContentResult& result
    );
};
