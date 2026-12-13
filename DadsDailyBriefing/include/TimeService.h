
#pragma once

#include <Arduino.h>
#include <time.h>

class TimeService {
public:
    void update(bool networkConnected);

    bool isSynchronized() const;

    String getDate() const;
    String getTime() const;

    int getMonth() const;
    int getDay() const;
    int getYear() const;

private:
    bool wasConnected = false;
    bool synchronizationReported = false;

    void synchronize();

    bool readLocalTime(struct tm& result) const;
};
