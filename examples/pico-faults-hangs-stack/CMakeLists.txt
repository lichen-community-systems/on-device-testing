add_executable(pico-faults-hangs-stack main.cpp)

target_compile_definitions(pico-faults-hangs-stack PRIVATE
    ON_DEVICE_TESTING_BUILD_ID="pico-faults-hangs-stack"
    ON_DEVICE_TESTING_REPORT_STACK=1
)

target_link_libraries(pico-faults-hangs-stack
    pico_stdlib
    on_device_testing_pico
    unity
)

pico_enable_stdio_usb(pico-faults-hangs-stack 1)

pico_add_extra_outputs(pico-faults-hangs-stack)
