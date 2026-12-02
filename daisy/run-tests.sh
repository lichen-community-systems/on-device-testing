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

DFU_DEVICE="0483:df11"
BOOTLOADER_TIMEOUT=60

RUN_COMMAND="run"
BOOTLOADER_COMMAND="bootsel"

usage() {
    echo "Usage: $0 [options] FIRMWARE.elf"
    echo "Flashes the test firmware to a Daisy, and prints the test results."
    echo ""
    echo "Options:"
    echo "  --usb                  Flash over USB DFU and read the results over USB serial, instead of using an ST-Link."
    echo "                         Flashes the .bin file next to FIRMWARE.elf."
    echo "  --timeout SECONDS      The time to wait for the tests to finish. Defaults to 300."
    echo "  --dfu-address ADDRESS  The address to flash over DFU. Defaults to 0x08000000, the start of internal flash."
    echo ""
    echo "Environment variables:"
    echo "  DAISY_SERIAL_PORT      The Daisy's serial port, if more than one port has libDaisy's USB IDs."
}

USE_USB=false
TEST_TIMEOUT=300
DFU_ADDRESS=0x08000000
FIRMWARE=""

require_value() {
    if (( $2 < 2 )); then
        echo "ERROR: $1 needs a value."
        usage
        exit 1
    fi
}

while (( $# > 0 )); do
    case $1 in
        --usb) USE_USB=true ;;
        --timeout) require_value "$1" $#; TEST_TIMEOUT=$2; shift ;;
        --dfu-address) require_value "$1" $#; DFU_ADDRESS=$2; shift ;;
        -h|--help) usage; exit 0 ;;
        -*) usage; exit 1 ;;
        *) FIRMWARE=$1 ;;
    esac
    shift
done

if [[ -z $FIRMWARE ]]; then
    usage
    exit 1
fi

require_seconds "$TEST_TIMEOUT" --timeout

FIRMWARE_BIN="${FIRMWARE%.elf}.bin"

TEST_USB_IDS=(0483:5740)
BOARD_SERIAL=""
SERIAL_PORT_OVERRIDE=${DAISY_SERIAL_PORT:-}
SERIAL_PORT_VARIABLE=DAISY_SERIAL_PORT
SERIAL_PORT_TIMEOUT=15

# shellcheck disable=SC2329
cleanup() {
    if [[ -n "${OPENOCD_PID:-}" ]]; then
        kill "$OPENOCD_PID" 2>/dev/null || true
    fi
    if [[ -n "${LOG_FILE:-}" ]]; then
        rm -f "$LOG_FILE"
    fi
    exec 3>&-
}
# shellcheck disable=SC2329
abort() {
    echo "Interrupted."
    exit 130
}
trap abort INT TERM
trap cleanup EXIT

run_over_stlink() {
    if [[ ! -f "$FIRMWARE" ]]; then
        echo "ERROR: Firmware not found: $FIRMWARE"
        exit 1
    fi

    LOG_FILE=$(mktemp /tmp/daisy-test-XXXX.log)

    echo "Flashing firmware via STLink..."
    openocd \
        -f interface/stlink.cfg \
        -f target/stm32h7x.cfg \
        -c "program $FIRMWARE verify reset exit" \
        2>&1 | grep -v "^$" || true

    echo "Starting semihosting capture..."

    openocd \
        -f interface/stlink.cfg \
        -f target/stm32h7x.cfg \
        -c "init; arm semihosting enable; reset run" \
        &> "$LOG_FILE" &
    OPENOCD_PID=$!

    echo "Waiting for tests to complete..."
    local start
    start=$(date +%s)
    local lines_printed=0
    local total_lines

    while true; do
        if (( $(date +%s) - start > TEST_TIMEOUT )); then
            echo ""
            echo "ERROR: Timed out after ${TEST_TIMEOUT}s"
            cat "$LOG_FILE"
            exit 1
        fi

        if [[ -f "$LOG_FILE" ]]; then
            total_lines=$(grep -cE "PASS|FAIL|Tests.*Failures|------|OK$" "$LOG_FILE" 2>/dev/null || true)
            total_lines=${total_lines:-0}
            if [[ $total_lines -gt $lines_printed ]]; then
                grep -E "PASS|FAIL|Tests.*Failures|------|OK$" "$LOG_FILE" | tail -n +$((lines_printed + 1))
                lines_printed=$total_lines
            fi
        fi

        if grep -qE "Tests [0-9]+ Failures [0-9]+ Ignored" "$LOG_FILE" 2>/dev/null; then
            sleep 0.5
            break
        fi

        if [[ -f "$LOG_FILE" ]] && grep -q "HardFault" "$LOG_FILE" 2>/dev/null; then
            echo ""
            echo "ERROR: Firmware hit HardFault -- semihosting debug session not working"
            echo "Full log:"
            cat "$LOG_FILE"
            exit 1
        fi

        sleep 0.5
    done

    echo ""

    if grep -qE " 0 Failures" "$LOG_FILE"; then
        echo "All tests passed."
        exit 0
    else
        echo "Some tests FAILED."
        exit 1
    fi
}

is_in_bootloader() {
    dfu-util -l 2>/dev/null | grep -q "Found DFU: \[$DFU_DEVICE\]"
}

enter_bootloader() {
    if is_in_bootloader; then
        return
    fi

    choose_test_serial_port

    if [[ -n $PORT ]]; then
        echo "Asking the firmware on $PORT to restart the Daisy in its bootloader..."
        open_serial_port "$PORT"
        printf '%s\n' "$BOOTLOADER_COMMAND" >&3
        exec 3>&-

        if wait_until 5 is_in_bootloader; then
            return
        fi
    else
        echo "The script found no serial port with libDaisy's USB IDs (${TEST_USB_IDS[*]})."
    fi

    echo "Put the Daisy in its bootloader: hold BOOT, press and release RESET, and then release BOOT."

    if ! wait_until "$BOOTLOADER_TIMEOUT" is_in_bootloader; then
        echo "ERROR: The Daisy's DFU bootloader did not appear within ${BOOTLOADER_TIMEOUT}s."
        exit 1
    fi
}

flash_over_dfu() {
    echo "Flashing firmware over USB DFU..."

    if ! dfu-util -a 0 -s "$DFU_ADDRESS:leave" -D "$FIRMWARE_BIN" -d ",$DFU_DEVICE"; then
        echo "dfu-util reported an error. Waiting to see whether the test firmware starts..."
    fi
}

run_over_usb() {
    if ! command -v dfu-util > /dev/null; then
        echo "ERROR: dfu-util not found. Install it with your package manager, for example: brew install dfu-util"
        exit 1
    fi

    if [[ ! -f "$FIRMWARE_BIN" ]]; then
        echo "ERROR: Firmware not found: $FIRMWARE_BIN"
        exit 1
    fi

    enter_bootloader
    flash_over_dfu
    wait_for_test_serial_port

    local status=0
    run_tests_over_serial "$PORT" "$RUN_COMMAND" || status=1
    exit "$status"
}

if [[ "$USE_USB" == true ]]; then
    run_over_usb
else
    run_over_stlink
fi
