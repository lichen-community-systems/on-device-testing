# On-Device Testing

A testing harness for running unit tests on Pico SDK or Daisy-based embedded hardware. 

Reports are in the [Unity](https://github.com/ThrowTheSwitch/Unity) test framework format.

## Requirements

- For Pico hardware: 
    - [picotool](https://github.com/raspberrypi/picotool)
    - [probe-rs](https://probe.rs) or OpenOCD with RP2350 support and a CMSIS-DAP debug probe.
- For Daisy hardware: 
    - [dfu-util](https://dfu-util.sourceforge.net) to flash over USB
    - OpenOCD and an ST-Link debugger

## CMake Integration

Add the test harness directory in `CMakeLists.txt` after `pico_sdk_init()` for Pico SDK devices, or after `default_build.cmake` on libDaisy devices.

```cmake
add_subdirectory(lib/on-device-testing on-device-testing)
```

Link your firmware to one of these libraries:

- `on_device_testing_pico`: Pico SDK firmware that uses `pico_stdio_usb`.
- `on_device_testing_pico_tinyusb`: Pico SDK firmware that runs TinyUSB.
- `on_device_testing_daisy`: libDaisy firmware. Link it with `PRIVATE`.

## Examples

### Pico SDK
- [USB stdio](examples/pico-stdio-usb)
- [Passing arguments to the test runner](examples/pico-test-arguments)
- [Faults, hangs, and stack use](examples/pico-faults-hangs-stack)
- [TinyUSB](examples/pico-tinyusb)

### Daisy
- [Daisy Seed](examples/daisy-seed)

## Running the Tests

```sh
lib/on-device-testing/pico/run-tests.sh --usb build/my-tests.elf
```

```sh
lib/on-device-testing/daisy/run-tests.sh --usb build/my-tests.elf
```

The `--help` flag lists script options. `pico/flash.sh` flashes the firmware without running the tests.

## License

This library is Copyright 2026, Lichen Community Systems Worker Cooperative Canada and is released under the [MIT license](LICENSE).
