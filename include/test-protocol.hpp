// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <cstdio>

#ifndef ON_DEVICE_TESTING_BUILD_ID
#define ON_DEVICE_TESTING_BUILD_ID "unknown"
#endif

namespace OnDeviceTesting {

inline constexpr const char* LinePrefix = "ON-DEVICE-TESTING ";

inline void printText(const char* text) {
    while (*text != '\0') {
        std::putchar(*text);
        text++;
    }
}

inline void printDecimal(uint32_t value) {
    char digits[11];
    int count = 0;

    do {
        digits[count++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);

    while (count > 0) {
        std::putchar(digits[--count]);
    }
}

inline void printHex(uint32_t value) {
    static const char HexDigits[] = "0123456789abcdef";

    printText("0x");

    for (int shift = 28; shift >= 0; shift -= 4) {
        std::putchar(HexDigits[(value >> shift) & 0xfu]);
    }
}

inline void beginLine(const char* kind) {
    printText(LinePrefix);
    printText(kind);
}

inline void printStartLine() {
    beginLine("START ");
    printText(ON_DEVICE_TESTING_BUILD_ID);
    printText("\n");
}

inline void printDoneLine(int failures) {
    beginLine("DONE ");
    printDecimal(static_cast<uint32_t>(failures));
    printText("\n");
}

}
