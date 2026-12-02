// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "pico/stdlib.h"
#include "unity.h"
#include "pico-fault-reporting.hpp"
#include "pico-test-runner.hpp"

void setUp() {
    OnDeviceTesting::beginTest();
}

void tearDown() {
    OnDeviceTesting::endTest();
}

static void testAddition() {
    TEST_ASSERT_EQUAL_INT(4, 2 + 2);
}

static int runTests() {
    UNITY_BEGIN();
    RUN_TEST(testAddition);

    return UNITY_END();
}

int main() {
    stdio_init_all();
    OnDeviceTesting::installFaultReporting();
    OnDeviceTesting::runPicoTests(runTests);
}
