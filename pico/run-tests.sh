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

PROBE_RS_EXIT_TIMEOUT=10

usage() {
    echo "Usage: $0 [options] FIRMWARE"
    echo "Flashes the test firmware to an RP2350 or RP2040 board, runs the tests, and prints the results."
    echo ""
    echo "Options:"
    print_pico_options_usage
    echo "  --timeout SECONDS      The time to wait for the tests to finish. Defaults to 120."
    echo "  --args \"ARGUMENTS\"     Arguments for the tests, such as Unity's \"-g group\". Not available with --probe-rs."
    echo ""
    echo "Environment variables:"
    print_pico_environment_usage
}

TEST_TIMEOUT=120
TEST_ARGUMENTS=""
PROBE_RS_PID=""
PROBE_RS_FIFO=""

while (( $# > 0 )); do
    parse_pico_option "$@"

    if (( OPTION_SHIFT > 0 )); then
        shift "$OPTION_SHIFT"
        continue
    fi

    case $1 in
        --timeout) require_value "$1" $#; TEST_TIMEOUT=$2; shift 2 ;;
        --args) require_value "$1" $#; TEST_ARGUMENTS=$2; shift 2 ;;
        -h|--help) usage; exit 0 ;;
        *) usage; exit 1 ;;
    esac
done

finish_pico_options
require_seconds "$TEST_TIMEOUT" --timeout

# shellcheck disable=SC2329
cleanup() {
    exec 3>&-

    if [[ -n $PROBE_RS_PID ]]; then
        kill "$PROBE_RS_PID" 2>/dev/null || true
    fi

    if [[ -n $PROBE_RS_FIFO ]]; then
        rm -f "$PROBE_RS_FIFO"
    fi
}
# shellcheck disable=SC2329
abort() {
    echo "Interrupted."
    exit 130
}
trap abort INT TERM
trap cleanup EXIT

print_run_command() {
    if [[ -n $TEST_ARGUMENTS ]]; then
        echo "run $TEST_ARGUMENTS"
    else
        echo "run"
    fi
}

read_probe_rs_exit() {
    local deadline=$1
    local exit_code_pattern='Unknown exit code ([0-9]+)'
    local remaining
    local line

    PROBE_RS_EXIT_CODE=""

    while true; do
        remaining=$(( deadline - $(date +%s) ))
        if (( remaining <= 0 )) || ! IFS= read -r -t "$remaining" line <&3; then
            return
        fi

        echo "$line"

        if [[ $line == *"Firmware exited successfully"* ]]; then
            PROBE_RS_EXIT_CODE=0
        elif [[ $line =~ $exit_code_pattern ]]; then
            PROBE_RS_EXIT_CODE=${BASH_REMATCH[1]}
        fi
    done
}

stop_probe_rs() {
    local was_running=false
    local status=0

    if kill -0 "$PROBE_RS_PID" 2>/dev/null; then
        kill "$PROBE_RS_PID" 2>/dev/null || true
        was_running=true
    fi

    exec 3<&-
    wait "$PROBE_RS_PID" 2>/dev/null || status=$?
    PROBE_RS_PID=""

    if [[ $was_running == true ]]; then
        PROBE_RS_STATUS=stopped
    else
        PROBE_RS_STATUS=$status
    fi
}

check_probe_rs_exit() {
    local expected_status=0
    if (( DONE_FAILURES > 0 )); then
        expected_status=1
    fi

    if [[ $PROBE_RS_STATUS != "$expected_status" ]]; then
        echo "ERROR: probe-rs exited with status $PROBE_RS_STATUS, but the DONE line reported $DONE_FAILURES failures."
        return 1
    fi

    if [[ -n $PROBE_RS_EXIT_CODE && $PROBE_RS_EXIT_CODE != "$DONE_FAILURES" ]]; then
        echo "ERROR: The firmware reported $PROBE_RS_EXIT_CODE failures through semihosting, but the DONE line reported $DONE_FAILURES."
        return 1
    fi
}

run_tests_with_probe_rs() {
    if [[ -n $TEST_ARGUMENTS ]]; then
        echo "ERROR: probe-rs can not send input to the board, so --args works only with --usb and --openocd."
        exit 1
    fi

    set_probe_rs_options
    PROBE_RS_FIFO=$(mktemp -u "${TMPDIR:-/tmp}/on-device-testing.XXXXXX")
    mkfifo "$PROBE_RS_FIFO"

    echo "Flashing firmware and running tests with probe-rs..."
    "$PROBE_RS" run "${PROBE_RS_OPTIONS[@]}" --no-timestamps "$FIRMWARE" > "$PROBE_RS_FIFO" 2>&1 &
    PROBE_RS_PID=$!
    exec 3< "$PROBE_RS_FIFO"

    reset_test_output_state
    read_test_output $(( $(date +%s) + TEST_TIMEOUT ))

    if [[ $OUTCOME == "done" ]]; then
        read_probe_rs_exit $(( $(date +%s) + PROBE_RS_EXIT_TIMEOUT ))
    fi

    stop_probe_rs

    local status=0
    evaluate_test_output || status=1

    if [[ $OUTCOME == "done" ]]; then
        check_probe_rs_exit || status=1
    fi

    exit "$status"
}

run_tests_over_test_serial_port() {
    wait_for_test_serial_port

    local status=0
    run_tests_over_serial "$PORT" "$(print_run_command)" || status=1
    exit "$status"
}

case $FLASH_METHOD in
    usb)
        flash_with_picotool
        run_tests_over_test_serial_port
        ;;
    openocd)
        flash_with_openocd
        run_tests_over_test_serial_port
        ;;
    probe-rs)
        run_tests_with_probe_rs
        ;;
esac
