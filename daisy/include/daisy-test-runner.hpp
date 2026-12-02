// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include "sys/system.h"
#include "command-line.hpp"
#include "debugger.hpp"
#include "test-protocol.hpp"
#include "daisy-led.hpp"
#include "daisy-test-output.hpp"

namespace OnDeviceTesting {

template<typename TRunTests>
int runDaisyTestsOnce(TRunTests runTests, int argc, const char* argv[]) {
    printStartLine();
    int failures = runTests(argc, argv);
    printDoneLine(failures);

    return failures;
}

template<typename TBoard, typename TRunTests>
void handleUsbCommands(DaisyLED<TBoard>& led, CommandLine& commandLine, TRunTests runTests, bool& hasFailed) {
    DaisyUsbSerialOutput& usb = daisyTestOutput.usb;

    for (int c = usb.readCharacter(); c >= 0; c = usb.readCharacter()) {
        Command command = commandLine.add(static_cast<char>(c));

        if (command == Command::Bootsel) {
            daisy::System::ResetToBootloader();
        }

        if (command == Command::Run) {
            led.set(false);
            usb.isConnected = true;
            hasFailed = runDaisyTestsOnce(runTests, commandLine.argc, commandLine.argv) != 0;
            usb.flush();
            led.set(!hasFailed);

            usb.discardInput();
            commandLine.clear();
        }
    }
}

template<typename TBoard, typename TRunTests>
[[noreturn]] void runDaisyTestLoop(TBoard& board, TRunTests runTests) {
    DaisyLED<TBoard> led;
    led.init(&board);

    bool hasFailed = false;
    CommandLine commandLine;
    const char* noArguments[] = {CommandLine::ProgramName, nullptr};

    daisyTestOutput.useSemihosting = isDebuggerAttached();

    if (daisyTestOutput.useSemihosting) {
        hasFailed = runDaisyTestsOnce(runTests, 1, noArguments) != 0;
        led.set(!hasFailed);
    } else {
        daisyTestOutput.usb.init();
    }

    while (true) {
        daisy::System::Delay(100);

        if (!daisyTestOutput.useSemihosting) {
            handleUsbCommands(led, commandLine, runTests, hasFailed);
        }

        if (hasFailed) {
            led.toggle();
        }
    }
}

template<typename TBoard>
[[noreturn]] void runDaisyTests(TBoard& board, int (*runTests)(int argc, const char* argv[])) {
    runDaisyTestLoop(board, runTests);
}

template<typename TBoard>
[[noreturn]] void runDaisyTests(TBoard& board, int (*runTests)()) {
    runDaisyTestLoop(board, [runTests](int, const char*[]) {
        return runTests();
    });
}

}
