// Copyright 2026, Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#ifndef ON_DEVICE_TESTING_RTT_UP_BUFFER_SIZE
#define ON_DEVICE_TESTING_RTT_UP_BUFFER_SIZE 1024
#endif

#ifndef ON_DEVICE_TESTING_RTT_DOWN_BUFFER_SIZE
#define ON_DEVICE_TESTING_RTT_DOWN_BUFFER_SIZE 64
#endif

namespace OnDeviceTesting {

struct RttBuffer {
    const char* name;
    char* buffer;
    uint32_t size;

    volatile uint32_t writeOffset;

    volatile uint32_t readOffset;

    uint32_t flags;
};

struct RttControlBlock {
    char id[16];
    int32_t maxUpBuffers;
    int32_t maxDownBuffers;
    RttBuffer up[1];
    RttBuffer down[1];
};

inline char rttUpData[ON_DEVICE_TESTING_RTT_UP_BUFFER_SIZE];
inline char rttDownData[ON_DEVICE_TESTING_RTT_DOWN_BUFFER_SIZE];

}

extern "C" {

inline OnDeviceTesting::RttControlBlock _SEGGER_RTT;

}

namespace OnDeviceTesting {

inline void rttMemoryBarrier() {
    __asm__ volatile ("dmb" ::: "memory");
}

inline void initRtt() {
    RttControlBlock& block = _SEGGER_RTT;

    block.maxUpBuffers = 1;
    block.maxDownBuffers = 1;

    block.up[0].name = "Terminal";
    block.up[0].buffer = rttUpData;
    block.up[0].size = sizeof(rttUpData);
    block.up[0].writeOffset = 0;
    block.up[0].readOffset = 0;
    block.up[0].flags = 0;

    block.down[0].name = "Terminal";
    block.down[0].buffer = rttDownData;
    block.down[0].size = sizeof(rttDownData);
    block.down[0].writeOffset = 0;
    block.down[0].readOffset = 0;
    block.down[0].flags = 0;

    rttMemoryBarrier();

    std::memset(block.id, 0, sizeof(block.id));
    std::memcpy(block.id + 7, "RTT", 3);
    rttMemoryBarrier();
    std::memcpy(block.id, "SEGGER ", 7);
    rttMemoryBarrier();
}

inline size_t writeRtt(const char* data, size_t length) {
    RttBuffer& up = _SEGGER_RTT.up[0];
    uint32_t writeOffset = up.writeOffset;
    uint32_t readOffset = up.readOffset;
    size_t written = 0;

    while (written < length) {
        uint32_t next = writeOffset + 1 == up.size ? 0 : writeOffset + 1;
        if (next == readOffset) {
            break;
        }

        up.buffer[writeOffset] = data[written];
        writeOffset = next;
        written++;
    }

    rttMemoryBarrier();
    up.writeOffset = writeOffset;

    return written;
}

inline size_t readRtt(char* data, size_t length) {
    RttBuffer& down = _SEGGER_RTT.down[0];
    uint32_t writeOffset = down.writeOffset;
    uint32_t readOffset = down.readOffset;
    size_t count = 0;

    rttMemoryBarrier();

    while (count < length && readOffset != writeOffset) {
        data[count] = down.buffer[readOffset];
        readOffset = readOffset + 1 == down.size ? 0 : readOffset + 1;
        count++;
    }

    rttMemoryBarrier();
    down.readOffset = readOffset;

    return count;
}

inline bool hasRttHostRead() {
    return _SEGGER_RTT.up[0].readOffset != 0;
}

inline uint32_t rttReadPosition() {
    return _SEGGER_RTT.up[0].readOffset;
}

}
