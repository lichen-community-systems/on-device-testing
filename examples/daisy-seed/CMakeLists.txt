cmake_minimum_required(VERSION 3.20)

set(FIRMWARE_NAME daisy-seed)
set(FIRMWARE_SOURCES main.cpp ../lib/unity/src/unity.c)

project(daisy-seed)

include(${LIBDAISY_DIR}/cmake/default_build.cmake)

set_target_properties(daisy-seed PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
target_include_directories(daisy-seed PRIVATE ../lib/unity/src)

add_subdirectory(../.. on-device-testing)
target_link_libraries(daisy-seed PRIVATE on_device_testing_daisy)
