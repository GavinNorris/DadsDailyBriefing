
#include "ContentWorker.h"

#include <string.h>

namespace {
    constexpr uint32_t WORKER_STACK_SIZE = 16384;
    constexpr UBaseType_t WORKER_PRIORITY = 1;
}

ContentWorker::ContentWorker()
    : dadJokeService(http) {
}

bool ContentWorker::begin() {

    if (taskHandle != nullptr) {
        return true;
    }

    // Only one request may be outstanding.
    requestQueue = xQueueCreate(
        1,
        sizeof(ContentRequest)
    );

    resultQueue = xQueueCreate(
        1,
        sizeof(ContentResult)
    );

    if (requestQueue == nullptr ||
        resultQueue == nullptr) {

        Serial.println(
            "[Worker] Failed to allocate queues"
        );

        if (requestQueue != nullptr) {
            vQueueDelete(requestQueue);
            requestQueue = nullptr;
        }

        if (resultQueue != nullptr) {
            vQueueDelete(resultQueue);
            resultQueue = nullptr;
        }

        return false;
    }

    BaseType_t created = xTaskCreate(
        taskEntry,
        "ContentWorker",
        WORKER_STACK_SIZE,
        this,
        WORKER_PRIORITY,
        &taskHandle
    );

    if (created != pdPASS) {

        Serial.println(
            "[Worker] Failed to create task"
        );

        vQueueDelete(requestQueue);
        vQueueDelete(resultQueue);

        requestQueue = nullptr;
        resultQueue = nullptr;
        taskHandle = nullptr;

        return false;
    }

    Serial.printf(
        "[Worker] Initialized | Free heap: %u\n",
        ESP.getFreeHeap()
    );

    return true;
}

bool ContentWorker::request(ContentType type) {

    if (!isReady() || busy) {
        return false;
    }

    ContentRequest message{};
    message.type = type;

    // Zero wait time prevents the UI from blocking.
    BaseType_t sent = xQueueSend(
        requestQueue,
        &message,
        0
    );

    if (sent != pdTRUE) {
        return false;
    }

    busy = true;

    Serial.printf(
        "[Worker] Request queued: %u\n",
        static_cast<unsigned int>(type)
    );

    return true;
}

bool ContentWorker::pollResult(
    ContentResult& result
) {

    if (!isReady()) {
        return false;
    }

    // Return immediately if there is no result.
    BaseType_t received = xQueueReceive(
        resultQueue,
        &result,
        0
    );

    if (received != pdTRUE) {
        return false;
    }

    busy = false;

    return true;
}

bool ContentWorker::isBusy() const {
    return busy;
}

bool ContentWorker::isReady() const {
    return taskHandle != nullptr;
}

void ContentWorker::taskEntry(void* parameter) {

    ContentWorker* worker =
        static_cast<ContentWorker*>(parameter);

    worker->run();
}

void ContentWorker::run() {

    Serial.printf(
        "[Worker] Task started on core %d\n",
        xPortGetCoreID()
    );

    ContentRequest request{};

    // Static storage avoids placing this large
    // result structure on the worker's stack.
    static ContentResult result;

    for (;;) {

        // Sleep until the UI submits a request.
        if (xQueueReceive(
                requestQueue,
                &request,
                portMAX_DELAY
            ) != pdTRUE) {

            continue;
        }

        Serial.printf(
            "[Worker] Processing content type %u\n",
            static_cast<unsigned int>(request.type)
        );

        memset(&result, 0, sizeof(result));

        result.type = request.type;

        unsigned long start = millis();

        processRequest(request, result);

        result.durationMs = millis() - start;

        Serial.printf(
            "[Worker] Request finished in %lu ms\n",
            static_cast<unsigned long>(
                result.durationMs
            )
        );

        Serial.printf(
            "[Worker] Stack high-water mark: %u\n",
            static_cast<unsigned int>(
                uxTaskGetStackHighWaterMark(nullptr)
            )
        );

        Serial.printf(
            "[Worker] Free heap: %u\n",
            ESP.getFreeHeap()
        );

        // A single outstanding request guarantees
        // that the result queue is normally empty.
        xQueueSend(
            resultQueue,
            &result,
            portMAX_DELAY
        );
    }
}

void ContentWorker::processRequest(
    const ContentRequest& request,
    ContentResult& result
) {

    switch (request.type) {

        case ContentType::DAD_JOKE: {

            DadJokeResult joke =
                dadJokeService.fetch();

            if (!joke.success) {

                strlcpy(
                    result.error,
                    joke.error.c_str(),
                    sizeof(result.error)
                );

                break;
            }

            // Avoid silently truncating content.
            if (joke.joke.length() >=
                    sizeof(result.text) ||
                joke.id.length() >=
                    sizeof(result.id)) {

                strlcpy(
                    result.error,
                    "Content exceeds storage capacity",
                    sizeof(result.error)
                );

                break;
            }

            strlcpy(
                result.id,
                joke.id.c_str(),
                sizeof(result.id)
            );

            strlcpy(
                result.text,
                joke.joke.c_str(),
                sizeof(result.text)
            );

            result.success = true;

            break;
        }

        case ContentType::HISTORY:
        case ContentType::SPORTS:
        case ContentType::BIBLE:
        default:

            strlcpy(
                result.error,
                "Content service not implemented",
                sizeof(result.error)
            );

            break;
    }
}
