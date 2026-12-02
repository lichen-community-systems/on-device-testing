// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include "semihosting-output.hpp"
#include "daisy-usb-serial-output.hpp"

namespace OnDeviceTesting {

struct DaisyTestOutput {
    bool useSemihosting = false;

    SemihostingOutput semihosting;
    DaisyUsbSerialOutput usb;

    void write(char c) {
        if (useSemihosting) {
            semihosting.write(c);
        } else {
            usb.write(c);
        }
    }
};

inline DaisyTestOutput daisyTestOutput;

}
