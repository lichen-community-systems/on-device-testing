// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#ifndef ON_DEVICE_TESTING_USB_RESET_INTERFACE_H
#define ON_DEVICE_TESTING_USB_RESET_INTERFACE_H

#include <stdbool.h>
#include <stdint.h>
#include "tusb.h"
#include "device/usbd_pvt.h"
#include "pico/usb_reset_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ON_DEVICE_TESTING_RESET_DESC_LEN 9

#define ON_DEVICE_TESTING_RESET_DESCRIPTOR(_itfnum, _stridx) \
    9, TUSB_DESC_INTERFACE, _itfnum, 0, 0, TUSB_CLASS_VENDOR_SPECIFIC, \
    RESET_INTERFACE_SUBCLASS, RESET_INTERFACE_PROTOCOL, _stridx

#define ON_DEVICE_TESTING_RESET_BAUD_RATE 1200

#ifndef ON_DEVICE_TESTING_RESET_TO_FLASH_DELAY_MS
#define ON_DEVICE_TESTING_RESET_TO_FLASH_DELAY_MS 100
#endif

extern const usbd_class_driver_t onDeviceTestingResetDriver;

bool onDeviceTestingHandleLineCoding(uint8_t itf, const cdc_line_coding_t* coding);

#ifdef __cplusplus
}
#endif

#endif
