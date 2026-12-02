// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

namespace OnDeviceTesting {

template<typename TBoard>
struct DaisyLED {
    bool state = false;
    TBoard* board = nullptr;

    void init(TBoard* board) {
        this->board = board;
    }

    void set(bool isOn) {
        if (state == isOn) {
            return;
        }

        state = isOn;

        board->SetLed(isOn);
    }

    void toggle() {
        set(!state);
    }
};

}
