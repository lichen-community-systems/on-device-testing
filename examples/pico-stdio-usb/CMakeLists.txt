add_executable(pico-stdio-usb main.cpp)

target_link_libraries(pico-stdio-usb
    pico_stdlib
    on_device_testing_pico
    unity
)

pico_enable_stdio_usb(pico-stdio-usb 1)

pico_add_extra_outputs(pico-stdio-usb)
