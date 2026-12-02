// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#if defined(CYW43_WL_GPIO_LED_PIN) && __has_include("pico/cyw43_arch.h")
#define ON_DEVICE_TESTING_CYW43_LED 1
#include "pico/cyw43_arch.h"
#elif defined(PICO_DEFAULT_LED_PIN)
#include "hardware/gpio.h"
#endif

namespace OnDeviceTesting {

struct PicoLED {
    bool state = false;

    void init() {
#if defined(ON_DEVICE_TESTING_CYW43_LED)
        cyw43_arch_init();
#elif defined(PICO_DEFAULT_LED_PIN)
        gpio_init(PICO_DEFAULT_LED_PIN);
        gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
#endif
    }

    void set(bool isOn) {
        if (state == isOn) {
            return;
        }

        state = isOn;

#if defined(ON_DEVICE_TESTING_CYW43_LED)
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, isOn);
#elif defined(PICO_DEFAULT_LED_PIN)
        gpio_put(PICO_DEFAULT_LED_PIN, isOn);
#endif
    }

    void toggle() {
        set(!state);
    }
};

}
