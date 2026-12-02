// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "daisy_seed.h"
#include "unity.h"
#include "daisy-test-runner.hpp"

static daisy::DaisySeed hw;

void setUp() {
}

void tearDown() {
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
    hw.Init();

    OnDeviceTesting::runDaisyTests(hw, runTests);
}
