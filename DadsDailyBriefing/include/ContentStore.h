
#pragma once

#include <Arduino.h>

#include "ContentTypes.h"

struct ContentEntry {
    ContentState state = ContentState::EMPTY;

    String id;
    String text;
    String error;

    unsigned long fetchedAt = 0;
    unsigned long lastRequestAt = 0;

    uint32_t durationMs = 0;
    uint32_t fetchedDateKey = 0;

    bool hasContent() const {
        return text.length() > 0;
    }
};

class ContentStore {
public:
    ContentEntry& get(ContentType type);

    const ContentEntry& get(
        ContentType type
    ) const;

    void setLoading(ContentType type);

    void setError(
        ContentType type,
        const String& error
    );

    void applyResult(
        const ContentResult& result
    );

private:
    ContentEntry entries[
        static_cast<size_t>(ContentType::COUNT)
    ];
};
