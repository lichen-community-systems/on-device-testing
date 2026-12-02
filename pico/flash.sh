#!/bin/bash
# Copyright 2026, Lichen Community Systems Worker Cooperative Canada
# SPDX-License-Identifier: MIT

# shellcheck source-path=SCRIPTDIR
set -e

HARNESS_DIR=$(cd "$(dirname "$0")/.." && pwd)

# shellcheck source=../host/usb-serial-ports.sh
source "$HARNESS_DIR/host/usb-serial-ports.sh"
# shellcheck source=../host/test-results.sh
source "$HARNESS_DIR/host/test-results.sh"
# shellcheck source=pico-usb.sh
source "$HARNESS_DIR/pico/pico-usb.sh"
# shellcheck source=pico-options.sh
source "$HARNESS_DIR/pico/pico-options.sh"

usage() {
    echo "Usage: $0 [options] FIRMWARE"
    echo "Flashes firmware to an RP2350 or RP2040 board and starts it, without running tests."
    echo "With --usb-id, waits for the new firmware's serial port. Prints PORT=<port> and SERIAL=<serial>"
    echo "lines on standard output, and its other messages on standard error."
    echo ""
    echo "Options:"
    print_pico_options_usage
    echo ""
    echo "Environment variables:"
    print_pico_environment_usage
}

while (( $# > 0 )); do
    parse_pico_option "$@"

    if (( OPTION_SHIFT > 0 )); then
        shift "$OPTION_SHIFT"
        continue
    fi

    case $1 in
        -h|--help) usage; exit 0 ;;
        *) usage >&2; exit 1 ;;
    esac
done

exec 4>&1 1>&2

finish_pico_options

case $FLASH_METHOD in
    usb) flash_with_picotool ;;
    openocd) flash_with_openocd ;;
    probe-rs) flash_with_probe_rs ;;
esac

if [[ $USB_ID_GIVEN == true ]]; then
    wait_for_test_serial_port
    echo "PORT=$PORT" >&4

    if [[ -n $PORT_SERIAL ]]; then
        echo "SERIAL=$PORT_SERIAL" >&4
    fi
elif [[ -n $BOARD_SERIAL ]]; then
    echo "SERIAL=$BOARD_SERIAL" >&4
fi
