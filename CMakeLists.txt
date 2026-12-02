cmake_minimum_required(VERSION 3.13)

add_library(on_device_testing INTERFACE)
target_include_directories(on_device_testing INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/include
)

add_library(on_device_testing_pico_common INTERFACE)
target_include_directories(on_device_testing_pico_common INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/pico/include
)
target_link_libraries(on_device_testing_pico_common INTERFACE
    on_device_testing
    pico_stdlib
    pico_bootrom
    hardware_exception
    hardware_watchdog
)

add_library(on_device_testing_pico INTERFACE)
target_link_libraries(on_device_testing_pico INTERFACE
    on_device_testing_pico_common
    pico_stdio_usb
)

add_library(on_device_testing_pico_tinyusb INTERFACE)
target_link_libraries(on_device_testing_pico_tinyusb INTERFACE
    on_device_testing_pico_common
    tinyusb_device
)
target_compile_definitions(on_device_testing_pico_tinyusb INTERFACE
    ON_DEVICE_TESTING_TINYUSB_STDIO=1
)

add_library(on_device_testing_pico_usb_reset INTERFACE)
target_include_directories(on_device_testing_pico_usb_reset INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/pico/include
)
target_sources(on_device_testing_pico_usb_reset INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/pico/src/usb-reset-interface.c
)
target_link_libraries(on_device_testing_pico_usb_reset INTERFACE
    tinyusb_device
    pico_usb_reset_interface_headers
    pico_bootrom
    hardware_watchdog
)

add_library(on_device_testing_daisy INTERFACE)
target_include_directories(on_device_testing_daisy INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/daisy/include
)
target_sources(on_device_testing_daisy INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/daisy/src/daisy-putchar.cpp
)
target_link_libraries(on_device_testing_daisy INTERFACE
    on_device_testing
)
