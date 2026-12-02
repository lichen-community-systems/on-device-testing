// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "pico/stdio.h"
#include "pico/stdio/driver.h"
#include "pico/time.h"
#include "tusb.h"

#ifndef ON_DEVICE_TESTING_CDC_INTERFACE
#define ON_DEVICE_TESTING_CDC_INTERFACE 0
#endif

#ifndef ON_DEVICE_TESTING_CDC_TIMEOUT_MS
#define ON_DEVICE_TESTING_CDC_TIMEOUT_MS 500
#endif

namespace OnDeviceTesting {

inline constexpr uint8_t CdcInterface = ON_DEVICE_TESTING_CDC_INTERFACE;

inline stdio_driver_t tinyUsbStdioDriver;

inline bool isTinyUsbHostConnected() {
    return tud_cdc_n_connected(CdcInterface);
}

inline void writeTinyUsbChars(const char* buffer, int length) {
    uint32_t remaining = static_cast<uint32_t>(length);
    absolute_time_t deadline = make_timeout_time_ms(ON_DEVICE_TESTING_CDC_TIMEOUT_MS);

    while (remaining > 0 && isTinyUsbHostConnected()) {
        uint32_t available = tud_cdc_n_write_available(CdcInterface);

        if (available > 0) {
            uint32_t count = remaining < available ? remaining : available;
            uint32_t written = tud_cdc_n_write(CdcInterface, buffer, count);
            buffer += written;
            remaining -= written;
            deadline = make_timeout_time_ms(ON_DEVICE_TESTING_CDC_TIMEOUT_MS);
        } else if (time_reached(deadline)) {
            return;
        }

        tud_task();
        tud_cdc_n_write_flush(CdcInterface);
    }
}

inline void flushTinyUsbChars() {
    absolute_time_t deadline = make_timeout_time_ms(ON_DEVICE_TESTING_CDC_TIMEOUT_MS);

    while (isTinyUsbHostConnected() && !time_reached(deadline)) {
        tud_task();
        if (tud_cdc_n_write_flush(CdcInterface) == 0) {
            return;
        }
    }
}

inline int readTinyUsbChars(char* buffer, int length) {
    tud_task();

    if (tud_cdc_n_available(CdcInterface) == 0) {
        return PICO_ERROR_NO_DATA;
    }

    return static_cast<int>(tud_cdc_n_read(CdcInterface, buffer, static_cast<uint32_t>(length)));
}

inline void enableTinyUsbStdio() {
    tinyUsbStdioDriver.out_chars = writeTinyUsbChars;
    tinyUsbStdioDriver.out_flush = flushTinyUsbChars;
    tinyUsbStdioDriver.in_chars = readTinyUsbChars;
#if PICO_STDIO_ENABLE_CRLF_SUPPORT
    tinyUsbStdioDriver.crlf_enabled = PICO_STDIO_DEFAULT_CRLF;
#endif
    stdio_set_driver_enabled(&tinyUsbStdioDriver, true);
}

}
