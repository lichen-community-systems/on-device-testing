// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "hardware/exception.h"
#include "hardware/watchdog.h"
#include "hardware/structs/watchdog.h"
#include "unity.h"
#include "pico-boot-report.hpp"

#if !defined(__arm__)
#error "pico-fault-reporting.hpp supports only the Arm cores."
#endif

#ifndef ON_DEVICE_TESTING_TEST_TIMEOUT_MS
#define ON_DEVICE_TESTING_TEST_TIMEOUT_MS 8000
#endif

namespace OnDeviceTesting {

inline constexpr uintptr_t CfsrAddress = 0xE000ED28;
inline constexpr uintptr_t HfsrAddress = 0xE000ED2C;
inline constexpr uintptr_t MmfarAddress = 0xE000ED34;
inline constexpr uintptr_t BfarAddress = 0xE000ED38;

inline constexpr unsigned StackedLr = 5;
inline constexpr unsigned StackedPc = 6;
inline constexpr unsigned StackedXpsr = 7;

inline uint32_t readRegister(uintptr_t address) {
    return *reinterpret_cast<volatile uint32_t*>(address);
}

inline const char* currentTestName() {
    return Unity.CurrentTestName;
}

inline void beginTest(uint32_t timeout = ON_DEVICE_TESTING_TEST_TIMEOUT_MS) {
    watchdog_hw->scratch[TestNameRegister] = reinterpret_cast<uintptr_t>(currentTestName());
    watchdog_hw->scratch[StateRegister] = TestRunningState;
    watchdog_enable(timeout, true);
}

inline void endTest() {
    watchdog_disable();
    watchdog_hw->scratch[StateRegister] = 0;
}

}

extern "C" {

[[gnu::used, noreturn]] inline void onDeviceTestingSaveFault(const uint32_t* frame) {
    using namespace OnDeviceTesting;

    faultDetails.lr = frame[StackedLr];
    faultDetails.xpsr = frame[StackedXpsr];
    faultDetails.hfsr = readRegister(HfsrAddress);
    faultDetails.mmfar = readRegister(MmfarAddress);
    faultDetails.bfar = readRegister(BfarAddress);
    faultDetails.magic = FaultDetailsMagic;

    watchdog_hw->scratch[TestNameRegister] = reinterpret_cast<uintptr_t>(currentTestName());
    watchdog_hw->scratch[FaultPcRegister] = frame[StackedPc];
    watchdog_hw->scratch[FaultStatusRegister] = readRegister(CfsrAddress);
    watchdog_hw->scratch[StateRegister] = FaultSavedState;

    watchdog_reboot(0, 0, 0);

    while (true) {
    }
}

}

namespace OnDeviceTesting {

[[gnu::naked]] inline void handleHardFault() {
    __asm__ volatile (
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "ldr r1, =onDeviceTestingSaveFault\n"
        "bx r1\n"
        ".ltorg\n"
    );
}

inline void installFaultReporting() {
    exception_set_exclusive_handler(HARDFAULT_EXCEPTION, handleHardFault);
}

}
