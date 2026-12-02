// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include <stdint.h>
#include <string.h>
#include "tusb.h"
#include "pico/unique_id.h"
#include "usb-reset-interface.h"

enum {
    InterfaceCdc = 0,
    InterfaceCdcData,
    InterfaceReset,
    InterfaceCount
};

enum {
    StringLanguage = 0,
    StringManufacturer,
    StringProduct,
    StringSerialNumber,
    StringCdc,
    StringReset,
    StringCount
};

#define ENDPOINT_CDC_NOTIFY 0x81
#define ENDPOINT_CDC_OUT 0x02
#define ENDPOINT_CDC_IN 0x82
#define CONFIGURATION_LENGTH (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + ON_DEVICE_TESTING_RESET_DESC_LEN)

#define MAX_STRING_LENGTH 31

static const tusb_desc_device_t deviceDescriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0xcafe,
    .idProduct = 0x4001,
    .bcdDevice = 0x0100,
    .iManufacturer = StringManufacturer,
    .iProduct = StringProduct,
    .iSerialNumber = StringSerialNumber,
    .bNumConfigurations = 1
};

static const uint8_t configurationDescriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, InterfaceCount, 0, CONFIGURATION_LENGTH, 0, 100),
    TUD_CDC_DESCRIPTOR(InterfaceCdc, StringCdc, ENDPOINT_CDC_NOTIFY, 8, ENDPOINT_CDC_OUT, ENDPOINT_CDC_IN, 64),
    ON_DEVICE_TESTING_RESET_DESCRIPTOR(InterfaceReset, StringReset)
};

static const char* const strings[StringCount] = {
    [StringManufacturer] = "Lichen Community Systems",
    [StringProduct] = "pico-tinyusb",
    [StringCdc] = "Test Output",
    [StringReset] = "Reset"
};

static uint16_t stringDescriptor[MAX_STRING_LENGTH + 1];

uint8_t const* tud_descriptor_device_cb(void) {
    return (uint8_t const*) &deviceDescriptor;
}

uint8_t const* tud_descriptor_configuration_cb(uint8_t index) {
    (void) index;

    return configurationDescriptor;
}

uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void) langid;

    char serialNumber[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    size_t length;

    if (index == StringLanguage) {
        stringDescriptor[1] = 0x0409;
        length = 1;
    } else {
        if (index >= StringCount) {
            return NULL;
        }

        const char* text = strings[index];
        if (index == StringSerialNumber) {
            pico_get_unique_board_id_string(serialNumber, sizeof(serialNumber));
            text = serialNumber;
        }

        length = strlen(text);
        if (length > MAX_STRING_LENGTH) {
            length = MAX_STRING_LENGTH;
        }

        for (size_t i = 0; i < length; i++) {
            stringDescriptor[1 + i] = (uint16_t) text[i];
        }
    }

    stringDescriptor[0] = (uint16_t) ((TUSB_DESC_STRING << 8) | (2 * length + 2));

    return stringDescriptor;
}
