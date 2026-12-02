// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "daisy-test-output.hpp"

extern "C" int putchar(int c) {
    OnDeviceTesting::daisyTestOutput.write(static_cast<char>(c));

    return c;
}
