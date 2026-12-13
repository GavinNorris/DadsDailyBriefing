
#include "ContentStore.h"

ContentEntry& ContentStore::get(
    ContentType type
) {
    return entries[
        static_cast<size_t>(type)
    ];
}

const ContentEntry& ContentStore::get(
    ContentType type
) const {
    return entries[
        static_cast<size_t>(type)
    ];
}

void ContentStore::setLoading(
    ContentType type
) {
    ContentEntry& entry = get(type);

    entry.state = ContentState::LOADING;
    entry.error = "";
    entry.lastRequestAt = millis();

    // Preserve previously retrieved content.
}

void ContentStore::setError(
    ContentType type,
    const String& error
) {
    ContentEntry& entry = get(type);

    entry.state = ContentState::ERROR;
    entry.error = error;

    // Do not discard previously cached content.
}

void ContentStore::applyResult(
    const ContentResult& result
) {
    ContentEntry& entry = get(result.type);

    entry.durationMs = result.durationMs;

    if (result.success) {

        entry.id = result.id;
        entry.text = result.text;
        entry.error = "";

        entry.state = ContentState::READY;
        entry.fetchedAt = millis();

    } else {

        entry.error = result.error;
        entry.state = ContentState::ERROR;

        // Keep any existing cached content.
    }
}
