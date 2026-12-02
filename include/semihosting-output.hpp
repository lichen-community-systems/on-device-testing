// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>

namespace OnDeviceTesting {

inline constexpr uint32_t SemihostingWrite0 = 0x04;

inline constexpr uint32_t SemihostingExitExtended = 0x20;

inline constexpr uint32_t SemihostingApplicationExit = 0x20026;

inline uint32_t callSemihosting(uint32_t operation, const void* argument) {
    uint32_t result;

    __asm__ volatile (
        "mov r0, %[operation]\n"
        "mov r1, %[argument]\n"
        "bkpt #0xab\n"
        "mov %[result], r0\n"
        : [result] "=r"(result)
        : [operation] "r"(operation), [argument] "r"(argument)
        : "r0", "r1", "memory"
    );

    return result;
}

inline void exitThroughSemihosting(uint32_t status) {
    const uint32_t block[2] = {SemihostingApplicationExit, status};
    callSemihosting(SemihostingExitExtended, block);
}

struct SemihostingOutput {
    char buffer[256];

    size_t position = 0;

    void flush() {
        if (position == 0) {
            return;
        }

        buffer[position] = '\0';
        callSemihosting(SemihostingWrite0, buffer);
        position = 0;
    }

    void write(char c) {
        buffer[position++] = c;

        if (c == '\n' || position >= sizeof(buffer) - 1) {
            flush();
        }
    }
};

}
