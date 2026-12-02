cmake_minimum_required(VERSION 3.13)

set(PICO_PLATFORM rp2350)
set(PICO_BOARD pico2)

if(DEFINED ENV{PICO_TOOLCHAIN_PATH})
    set(CMAKE_C_COMPILER "$ENV{PICO_TOOLCHAIN_PATH}/bin/arm-none-eabi-gcc")
    set(CMAKE_CXX_COMPILER "$ENV{PICO_TOOLCHAIN_PATH}/bin/arm-none-eabi-g++")
endif()

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(on-device-testing-examples C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)

pico_sdk_init()

add_subdirectory(.. on-device-testing)

add_library(unity STATIC
    lib/unity/src/unity.c
    lib/unity/extras/fixture/src/unity_fixture.c
    lib/unity/extras/memory/src/unity_memory.c
)
target_include_directories(unity SYSTEM PUBLIC
    lib/unity/src
    lib/unity/extras/fixture/src
    lib/unity/extras/memory/src
)

add_subdirectory(pico-stdio-usb)
add_subdirectory(pico-test-arguments)
add_subdirectory(pico-faults-hangs-stack)
add_subdirectory(pico-tinyusb)
