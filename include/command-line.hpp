// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstring>

namespace OnDeviceTesting {

enum class Command {
    None,

    Run,

    Bootsel
};

struct CommandLine {
    static constexpr size_t MaxLength = 160;
    static constexpr int MaxArguments = 16;

    static constexpr const char* ProgramName = "on-device-tests";

    char line[MaxLength + 1];

    size_t length = 0;

    bool isDiscarding = false;

    int argc = 0;

    const char* argv[MaxArguments + 1];

    void clear() {
        length = 0;
        isDiscarding = false;
    }

    Command add(char c) {
        if (c == '\r' || c == '\n') {
            bool wasDiscarding = isDiscarding;
            line[length] = '\0';
            clear();

            return wasDiscarding ? Command::None : parse();
        }

        if (length == MaxLength) {
            isDiscarding = true;
            return Command::None;
        }

        line[length++] = c;

        return Command::None;
    }

    Command parse() {
        argc = 0;
        argv[argc++] = ProgramName;
        argv[argc] = nullptr;

        char* end = line + std::strlen(line);
        char* position = line;
        char* command = nextWord(position, end);

        if (command == nullptr) {
            return Command::None;
        }

        if (std::strcmp(command, "bootsel") == 0 || std::strcmp(command, "b") == 0) {
            return Command::Bootsel;
        }

        if (std::strcmp(command, "run") != 0 && std::strcmp(command, "r") != 0) {
            return Command::None;
        }

        char* word = nextWord(position, end);
        while (word != nullptr && argc < MaxArguments) {
            argv[argc++] = word;
            word = nextWord(position, end);
        }

        argv[argc] = nullptr;

        return Command::Run;
    }

    static char* nextWord(char*& position, char* end) {
        while (position < end && *position == ' ') {
            position++;
        }

        if (position >= end) {
            return nullptr;
        }

        char* word = position;
        while (position < end && *position != ' ') {
            position++;
        }

        if (position < end) {
            *position = '\0';
            position++;
        }

        return word;
    }
};

}
