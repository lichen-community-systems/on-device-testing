// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "pico/stdlib.h"
#include "tusb.h"
#include "unity.h"
#include "pico-test-runner.hpp"

void setUp() {
}

void tearDown() {
}

static void testDeviceStackIsRunning() {
    TEST_ASSERT_TRUE(tud_inited());
}

static int runTests() {
    UNITY_BEGIN();
    RUN_TEST(testDeviceStackIsRunning);

    return UNITY_END();
}

int main() {
    tud_init(0);
    stdio_init_all();
    OnDeviceTesting::runPicoTests(runTests);
}
