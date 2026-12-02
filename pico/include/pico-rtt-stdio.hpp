// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "pico/stdio.h"
#include "pico/stdio/driver.h"
#include "pico/time.h"
#include "debugger.hpp"
#include "rtt.hpp"

#ifndef ON_DEVICE_TESTING_RTT_TIMEOUT_MS
#define ON_DEVICE_TESTING_RTT_TIMEOUT_MS 3000
#endif

namespace OnDeviceTesting {

struct PicoRttStdio {
    stdio_driver_t driver;

    bool isHostReading = false;

    bool isHostStalled = false;

    uint32_t lastReadPosition = 0;
};

inline PicoRttStdio picoRttStdio;

inline bool hasRttHostProgressed() {
    uint32_t position = rttReadPosition();
    if (position == picoRttStdio.lastReadPosition) {
        return false;
    }

    picoRttStdio.lastReadPosition = position;
    picoRttStdio.isHostReading = true;
    picoRttStdio.isHostStalled = false;

    return true;
}

inline void writeRttChars(const char* buffer, int length) {
    size_t remaining = static_cast<size_t>(length);
    absolute_time_t deadline = make_timeout_time_ms(ON_DEVICE_TESTING_RTT_TIMEOUT_MS);

    hasRttHostProgressed();

    while (remaining > 0) {
        size_t written = writeRtt(buffer, remaining);
        buffer += written;
        remaining -= written;

        if (remaining == 0) {
            return;
        }

        bool canWait = picoRttStdio.isHostReading && !picoRttStdio.isHostStalled && isDebuggerAttached();
        if (!canWait) {
            return;
        }

        if (hasRttHostProgressed()) {
            deadline = make_timeout_time_ms(ON_DEVICE_TESTING_RTT_TIMEOUT_MS);
        } else if (time_reached(deadline)) {
            picoRttStdio.isHostStalled = true;
            return;
        }
    }
}

inline int readRttChars(char* buffer, int length) {
    size_t count = readRtt(buffer, static_cast<size_t>(length));

    return count == 0 ? PICO_ERROR_NO_DATA : static_cast<int>(count);
}

inline void enableRttStdio() {
    initRtt();

    picoRttStdio.driver.out_chars = writeRttChars;
    picoRttStdio.driver.in_chars = readRttChars;
    stdio_set_driver_enabled(&picoRttStdio.driver, true);
}

}
