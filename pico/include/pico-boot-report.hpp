// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include "hardware/watchdog.h"
#include "hardware/structs/watchdog.h"
#include "pico/platform/sections.h"
#include "test-protocol.hpp"

namespace OnDeviceTesting {

inline constexpr unsigned StateRegister = 0;
inline constexpr unsigned TestNameRegister = 1;
inline constexpr unsigned FaultPcRegister = 2;
inline constexpr unsigned FaultStatusRegister = 3;

inline constexpr uint32_t TestRunningState = 0x0d7e5701;

inline constexpr uint32_t FaultSavedState = 0x0d7fa017;

inline constexpr uint32_t FaultDetailsMagic = 0x0d7de7a1;

inline constexpr size_t MaxTestNameLength = 128;

struct FaultDetails {
    uint32_t magic;
    uint32_t lr;
    uint32_t xpsr;
    uint32_t hfsr;
    uint32_t mmfar;
    uint32_t bfar;
};

inline FaultDetails __uninitialized_ram(faultDetails);

struct BootReport {
    bool hasFault = false;

    bool hasHang = false;

    const char* testName = nullptr;

    uint32_t pc = 0;
    uint32_t cfsr = 0;
    FaultDetails details = {};
};

inline BootReport bootReport;

inline bool isFlashString(const char* text) {
    uintptr_t address = reinterpret_cast<uintptr_t>(text);
    if (address < XIP_BASE || address >= XIP_BASE + PICO_FLASH_SIZE_BYTES - MaxTestNameLength) {
        return false;
    }

    for (size_t i = 0; i < MaxTestNameLength; i++) {
        if (text[i] == '\0') {
            return i > 0;
        }

        if (text[i] < ' ' || text[i] > '~') {
            return false;
        }
    }

    return false;
}

inline void captureBootReport() {
    uint32_t state = watchdog_hw->scratch[StateRegister];
    const char* name = reinterpret_cast<const char*>(watchdog_hw->scratch[TestNameRegister]);

    bootReport.testName = isFlashString(name) ? name : nullptr;

    if (state == FaultSavedState) {
        bootReport.hasFault = true;
        bootReport.pc = watchdog_hw->scratch[FaultPcRegister];
        bootReport.cfsr = watchdog_hw->scratch[FaultStatusRegister];

        if (faultDetails.magic == FaultDetailsMagic) {
            bootReport.details = faultDetails;
        }
    } else if (state == TestRunningState && watchdog_enable_caused_reboot()) {
        bootReport.hasHang = true;
    }

    faultDetails.magic = 0;
    watchdog_hw->scratch[StateRegister] = 0;
}

inline void printReportTestName() {
    printText(" test=");
    printText(bootReport.testName != nullptr ? bootReport.testName : "unknown");
}

inline void printBootReport() {
    if (bootReport.hasFault) {
        beginLine("FAULT");
        printReportTestName();
        printText(" pc=");
        printHex(bootReport.pc);
        printText(" cfsr=");
        printHex(bootReport.cfsr);

        if (bootReport.details.magic == FaultDetailsMagic) {
            printText(" lr=");
            printHex(bootReport.details.lr);
            printText(" xpsr=");
            printHex(bootReport.details.xpsr);
            printText(" hfsr=");
            printHex(bootReport.details.hfsr);
            printText(" mmfar=");
            printHex(bootReport.details.mmfar);
            printText(" bfar=");
            printHex(bootReport.details.bfar);
        }

        printText("\n");
    }

    if (bootReport.hasHang) {
        beginLine("HANG");
        printReportTestName();
        printText("\n");
    }

    bootReport = BootReport();
}

}
