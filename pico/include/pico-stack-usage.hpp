// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "test-protocol.hpp"

extern "C" {
extern uint32_t __StackLimit[];
extern uint32_t __StackTop[];
extern uint32_t __StackOneBottom[];
extern uint32_t __StackOneTop[];
}

namespace OnDeviceTesting {

inline constexpr uint32_t StackPattern = 0x5ca1ab1e;

inline constexpr uintptr_t StackFillMargin = 256;

inline uintptr_t currentStackPointer() {
    uintptr_t stackPointer;
    __asm__ volatile ("mov %0, sp" : "=r"(stackPointer));

    return stackPointer;
}

inline void fillUnusedStack() {
    uint32_t* end = reinterpret_cast<uint32_t*>(currentStackPointer() - StackFillMargin);

    for (volatile uint32_t* word = __StackLimit; word < end; word++) {
        *word = StackPattern;
    }
}

inline uint32_t measureStackUse(const uint32_t* bottom, const uint32_t* top) {
    const volatile uint32_t* word = bottom;

    while (word < top && *word == StackPattern) {
        word++;
    }

    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(top) - reinterpret_cast<uintptr_t>(word));
}

inline void printStackLine() {
    beginLine("STACK core0=");
    const uint32_t* core1Bottom = __StackOneBottom;
    const uint32_t* core1Top = __StackOneTop;
    const uint32_t* core0Bottom = core1Bottom == core1Top ? __StackLimit : __StackOneTop;
    printDecimal(measureStackUse(core0Bottom, __StackTop));

    uint32_t core1 = measureStackUse(__StackOneBottom, __StackOneTop);
    if (core1 > 0) {
        printText(" core1=");
        printDecimal(core1);
    }

    printText("\n");
}

}
