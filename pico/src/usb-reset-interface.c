// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "usb-reset-interface.h"
#include "hardware/watchdog.h"
#include "pico/bootrom.h"

#ifndef ON_DEVICE_TESTING_DEFINE_APP_DRIVER_CB
#define ON_DEVICE_TESTING_DEFINE_APP_DRIVER_CB 1
#endif

#ifndef ON_DEVICE_TESTING_DEFINE_LINE_CODING_CB
#define ON_DEVICE_TESTING_DEFINE_LINE_CODING_CB 1
#endif

#define RESET_INTERFACE_DISABLE_MASK 0x7fu
#define RESET_ACTIVITY_LED_ACTIVE_LOW 0x80u
#define RESET_ACTIVITY_LED_ENABLE 0x100u
#define RESET_ACTIVITY_LED_GPIO_SHIFT 9u

static uint8_t resetInterfaceNumber;

static void resetDriverInit(void) {
}

static void resetDriverReset(uint8_t rhport) {
    (void) rhport;
    resetInterfaceNumber = 0;
}

static uint16_t resetDriverOpen(uint8_t rhport, const tusb_desc_interface_t* descriptor, uint16_t maxLength) {
    (void) rhport;

    bool isResetInterface = descriptor->bInterfaceClass == TUSB_CLASS_VENDOR_SPECIFIC &&
        descriptor->bInterfaceSubClass == RESET_INTERFACE_SUBCLASS &&
        descriptor->bInterfaceProtocol == RESET_INTERFACE_PROTOCOL;

    uint16_t length = sizeof(tusb_desc_interface_t);

    if (!isResetInterface || maxLength < length) {
        return 0;
    }

    resetInterfaceNumber = descriptor->bInterfaceNumber;

    return length;
}

static void restartInBootsel(uint16_t value) {
    int gpio = -1;
    if ((value & RESET_ACTIVITY_LED_ENABLE) != 0) {
        gpio = (int) (value >> RESET_ACTIVITY_LED_GPIO_SHIFT);
    }

    bool isActiveLow = (value & RESET_ACTIVITY_LED_ACTIVE_LOW) != 0;

    rom_reset_usb_boot_extra(gpio, value & RESET_INTERFACE_DISABLE_MASK, isActiveLow);
}

static bool resetDriverControlTransfer(uint8_t rhport, uint8_t stage, const tusb_control_request_t* request) {
    (void) rhport;

    if (stage != CONTROL_STAGE_SETUP) {
        return true;
    }

    if (request->wIndex != resetInterfaceNumber) {
        return false;
    }

    if (request->bRequest == RESET_REQUEST_BOOTSEL) {
        restartInBootsel(request->wValue);
    }

    if (request->bRequest == RESET_REQUEST_FLASH) {
        watchdog_reboot(0, 0, ON_DEVICE_TESTING_RESET_TO_FLASH_DELAY_MS);
        return true;
    }

    return false;
}

static bool resetDriverTransfer(uint8_t rhport, uint8_t endpoint, xfer_result_t result, uint32_t length) {
    (void) rhport;
    (void) endpoint;
    (void) result;
    (void) length;

    return true;
}

const usbd_class_driver_t onDeviceTestingResetDriver = {
    .name = "RESET",
    .init = resetDriverInit,
    .reset = resetDriverReset,
    .open = resetDriverOpen,
    .control_xfer_cb = resetDriverControlTransfer,
    .xfer_cb = resetDriverTransfer,
};

bool onDeviceTestingHandleLineCoding(uint8_t itf, const cdc_line_coding_t* coding) {
    (void) itf;

    if (coding->bit_rate != ON_DEVICE_TESTING_RESET_BAUD_RATE) {
        return false;
    }

    reset_usb_boot(0, 0);
}

#if ON_DEVICE_TESTING_DEFINE_APP_DRIVER_CB
usbd_class_driver_t const* usbd_app_driver_get_cb(uint8_t* driver_count) {
    *driver_count = 1;

    return &onDeviceTestingResetDriver;
}
#endif

#if ON_DEVICE_TESTING_DEFINE_LINE_CODING_CB && CFG_TUD_CDC
void tud_cdc_line_coding_cb(uint8_t itf, cdc_line_coding_t const* p_line_coding) {
    onDeviceTestingHandleLineCoding(itf, p_line_coding);
}
#endif
