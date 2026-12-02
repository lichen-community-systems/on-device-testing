// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#include "pico/stdlib.h"
#include "unity_fixture.h"
#include "pico-test-runner.hpp"

TEST_GROUP(Arithmetic);

TEST_SETUP(Arithmetic) {
}

TEST_TEAR_DOWN(Arithmetic) {
}

TEST(Arithmetic, AddsSmallNumbers) {
    TEST_ASSERT_EQUAL_INT(4, 2 + 2);
}

TEST_GROUP_RUNNER(Arithmetic) {
    RUN_TEST_CASE(Arithmetic, AddsSmallNumbers);
}

TEST_GROUP(Strings);

TEST_SETUP(Strings) {
}

TEST_TEAR_DOWN(Strings) {
}

TEST(Strings, CountsTheTerminator) {
    TEST_ASSERT_EQUAL_size_t(5, sizeof("Pico"));
}

TEST_GROUP_RUNNER(Strings) {
    RUN_TEST_CASE(Strings, CountsTheTerminator);
}

static void runAllTests() {
    RUN_TEST_GROUP(Arithmetic);
    RUN_TEST_GROUP(Strings);
}

static int runTests(int argc, const char* argv[]) {
    return UnityMain(argc, argv, runAllTests);
}

int main() {
    stdio_init_all();
    OnDeviceTesting::runPicoTests(runTests);
}
