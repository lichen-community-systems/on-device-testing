// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "usb-reset-interface.h"

namespace OnDeviceTesting {

inline const usbd_class_driver_t& resetDriver() {
    return onDeviceTestingResetDriver;
}

inline bool handleLineCoding(uint8_t itf, const cdc_line_coding_t* coding) {
    return onDeviceTestingHandleLineCoding(itf, coding);
}

}
