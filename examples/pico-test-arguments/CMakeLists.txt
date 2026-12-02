add_executable(pico-test-arguments main.cpp)

target_link_libraries(pico-test-arguments
    pico_stdlib
    on_device_testing_pico
    unity
)

pico_enable_stdio_usb(pico-test-arguments 1)

pico_add_extra_outputs(pico-test-arguments)
