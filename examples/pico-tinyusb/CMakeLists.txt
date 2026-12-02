add_executable(pico-tinyusb main.cpp usb_descriptors.c)

target_include_directories(pico-tinyusb PRIVATE ${CMAKE_CURRENT_LIST_DIR})

target_link_libraries(pico-tinyusb
    pico_stdlib
    pico_unique_id
    tinyusb_device
    on_device_testing_pico_tinyusb
    on_device_testing_pico_usb_reset
    unity
)

pico_add_extra_outputs(pico-tinyusb)
