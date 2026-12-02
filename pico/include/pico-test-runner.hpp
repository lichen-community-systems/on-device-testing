// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "command-line.hpp"
#include "debugger.hpp"
#include "rtt.hpp"
#include "semihosting-output.hpp"
#include "test-protocol.hpp"
#include "pico-boot-report.hpp"
#include "pico-led.hpp"
#include "pico-rtt-stdio.hpp"

#ifndef ON_DEVICE_TESTING_TINYUSB_STDIO
#define ON_DEVICE_TESTING_TINYUSB_STDIO 0
#endif

#ifndef ON_DEVICE_TESTING_CALL_TUD_TASK
#if ON_DEVICE_TESTING_TINYUSB_STDIO || (defined(LIB_TINYUSB_DEVICE) && LIB_TINYUSB_DEVICE)
#define ON_DEVICE_TESTING_CALL_TUD_TASK 1
#else
#define ON_DEVICE_TESTING_CALL_TUD_TASK 0
#endif
#endif

#ifndef ON_DEVICE_TESTING_REPORT_STACK
#define ON_DEVICE_TESTING_REPORT_STACK 0
#endif

#if ON_DEVICE_TESTING_TINYUSB_STDIO
#include "pico-tinyusb-stdio.hpp"
#else
#include "pico/stdio_usb.h"
#endif

#if ON_DEVICE_TESTING_CALL_TUD_TASK
#include "tusb.h"
#endif

#if ON_DEVICE_TESTING_REPORT_STACK
#include "pico-stack-usage.hpp"
#endif

namespace OnDeviceTesting {

inline constexpr uint32_t PollInterval = 10;

inline constexpr uint32_t BlinkInterval = 100;

inline void serviceUsb() {
#if ON_DEVICE_TESTING_CALL_TUD_TASK
    tud_task();
#endif
}

inline bool isUsbHostConnected() {
#if ON_DEVICE_TESTING_TINYUSB_STDIO
    return isTinyUsbHostConnected();
#else
    return stdio_usb_connected();
#endif
}

inline bool enableOutputs() {
#if ON_DEVICE_TESTING_TINYUSB_STDIO
    enableTinyUsbStdio();
#endif

    if (!isDebuggerAttached()) {
        return false;
    }

    enableRttStdio();

    const char* ready = "ON-DEVICE-TESTING READY\n";
    writeRtt(ready, std::strlen(ready));

    return true;
}

template<typename TRunTests>
int runTestsOnce(TRunTests runTests, int argc, const char* argv[]) {
#if ON_DEVICE_TESTING_REPORT_STACK
    fillUnusedStack();
#endif

    printStartLine();
    int failures = runTests(argc, argv);
    printDoneLine(failures);

#if ON_DEVICE_TESTING_REPORT_STACK
    printStackLine();
#endif

    stdio_flush();

    return failures;
}

inline void discardInput(CommandLine& commandLine) {
    while (getchar_timeout_us(0) >= 0) {
    }

    commandLine.clear();
}

struct PicoTestSession {
    PicoLED led;
    CommandLine commandLine;
    bool isRttEnabled = false;
    bool hasReported = false;
    bool hasRunOverRtt = false;
    bool hasFailed = false;
    uint32_t elapsed = 0;
};

template<typename TRunTests>
int runTestsAndShowResult(PicoTestSession& session, TRunTests runTests, int argc, const char* argv[]) {
    session.led.set(false);
    int failures = runTestsOnce(runTests, argc, argv);
    session.hasFailed = failures != 0;
    session.led.set(!session.hasFailed);

    return failures;
}

inline void printBootReportOnConnect(PicoTestSession& session, bool isRttHostReading) {
    if (session.hasReported || !(isRttHostReading || isUsbHostConnected())) {
        return;
    }

    printBootReport();
    session.hasReported = true;
}

template<typename TRunTests>
void runTestsOverRttOnce(PicoTestSession& session, TRunTests runTests, bool isRttHostReading) {
    if (!isRttHostReading || session.hasRunOverRtt) {
        return;
    }

    session.hasRunOverRtt = true;

    const char* noArguments[] = {CommandLine::ProgramName, nullptr};
    int failures = runTestsAndShowResult(session, runTests, 1, noArguments);
    exitThroughSemihosting(static_cast<uint32_t>(failures));
}

template<typename TRunTests>
void handleCommands(PicoTestSession& session, TRunTests runTests) {
    for (int c = getchar_timeout_us(0); c >= 0; c = getchar_timeout_us(0)) {
        Command command = session.commandLine.add(static_cast<char>(c));

        if (command == Command::Bootsel) {
            reset_usb_boot(0, 0);
        }

        if (command == Command::Run) {
            runTestsAndShowResult(session, runTests, session.commandLine.argc, session.commandLine.argv);
            discardInput(session.commandLine);
        }
    }
}

inline void waitAndBlink(PicoTestSession& session) {
    sleep_ms(PollInterval);
    session.elapsed += PollInterval;

    if (session.hasFailed && session.elapsed >= BlinkInterval) {
        session.led.toggle();
        session.elapsed = 0;
    }
}

template<typename TRunTests>
[[noreturn]] void runPicoTestLoop(TRunTests runTests) {
    PicoTestSession session;
    session.led.init();
    captureBootReport();
    session.isRttEnabled = enableOutputs();

    while (true) {
        serviceUsb();
        bool isRttHostReading = session.isRttEnabled && hasRttHostRead();
        printBootReportOnConnect(session, isRttHostReading);
        runTestsOverRttOnce(session, runTests, isRttHostReading);
        handleCommands(session, runTests);
        waitAndBlink(session);
    }
}

[[noreturn]] inline void runPicoTests(int (*runTests)(int argc, const char* argv[])) {
    runPicoTestLoop(runTests);
}

[[noreturn]] inline void runPicoTests(int (*runTests)()) {
    runPicoTestLoop([runTests](int, const char*[]) {
        return runTests();
    });
}

}
