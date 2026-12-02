// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include "hid/usb.h"
#include "sys/system.h"

namespace OnDeviceTesting {

struct DaisyUsbSerialOutput {
    static constexpr uint32_t SendTimeout = 1000;
    static constexpr size_t BufferSize = 256;
    static constexpr uint32_t ReceiveQueueSize = 256;
    static inline char receiveQueue[ReceiveQueueSize];
    static inline std::atomic<uint32_t> receivedCount{0};
    static inline std::atomic<uint32_t> readCount{0};

    daisy::UsbHandle usb;
    char buffers[2][BufferSize];
    size_t activeBuffer = 0;
    size_t position = 0;
    bool isConnected = false;

    void init() {
        usb.Init(daisy::UsbHandle::FS_INTERNAL);
        usb.SetReceiveCallback(receive, daisy::UsbHandle::FS_INTERNAL);
    }

    static void receive(uint8_t* data, uint32_t* size) {
        uint32_t received = receivedCount.load(std::memory_order_relaxed);

        for (uint32_t i = 0; i < *size; i++) {
            if (received - readCount.load(std::memory_order_acquire) == ReceiveQueueSize) {
                break;
            }

            receiveQueue[received % ReceiveQueueSize] = static_cast<char>(data[i]);
            received++;
        }

        receivedCount.store(received, std::memory_order_release);
    }

    int readCharacter() {
        uint32_t alreadyRead = readCount.load(std::memory_order_relaxed);
        if (alreadyRead == receivedCount.load(std::memory_order_acquire)) {
            return -1;
        }

        char c = receiveQueue[alreadyRead % ReceiveQueueSize];
        readCount.store(alreadyRead + 1, std::memory_order_release);

        return static_cast<unsigned char>(c);
    }

    void discardInput() {
        readCount.store(receivedCount.load(std::memory_order_acquire), std::memory_order_release);
    }

    void write(char c) {
        if (!isConnected) {
            return;
        }

        if (c == '\n') {
            append('\r');
        }

        append(c);

        if (c == '\n') {
            flush();
        }
    }

    void append(char c) {
        buffers[activeBuffer][position++] = c;

        if (position == BufferSize) {
            flush();
        }
    }

    void flush() {
        if (position == 0) {
            return;
        }

        if (send(buffers[activeBuffer], position)) {
            activeBuffer = 1 - activeBuffer;
        } else {
            isConnected = false;
        }

        position = 0;
    }

    [[nodiscard]] bool send(char* data, size_t size) {
        uint32_t start = daisy::System::GetNow();

        while (usb.TransmitInternal(reinterpret_cast<uint8_t*>(data), size) != daisy::UsbHandle::Result::OK) {
            if (daisy::System::GetNow() - start >= SendTimeout) {
                return false;
            }
        }

        return true;
    }
};

}
