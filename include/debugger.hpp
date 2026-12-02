// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace OnDeviceTesting {

inline bool isDebuggerAttached() {
    const uintptr_t DhcsrAddress = 0xE000EDF0;
    const uint32_t DebugEnabledBit = 1;

    return (*reinterpret_cast<volatile uint32_t*>(DhcsrAddress) & DebugEnabledBit) != 0;
}

}
