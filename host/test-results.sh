# Copyright 2026, Lichen Community Systems Worker Cooperative Canada
# SPDX-License-Identifier: MIT

# shellcheck shell=bash disable=SC2153

SERIAL_BAUD=115200

RESET_TIMEOUT=3

RECONNECT_TIMEOUT=10

REPORT_TIMEOUT=5

wait_until() {
    local timeout=$1
    shift
    local start
    start=$(date +%s)

    until "$@"; do
        if (( $(date +%s) - start >= timeout )); then
            return 1
        fi
        sleep 1
    done
}

require_seconds() {
    if [[ ! $1 =~ ^[0-9]+$ ]]; then
        echo "ERROR: $2 must be a whole number of seconds: $1"
        exit 1
    fi
}

choose_test_serial_port() {
    choose_serial_port "${TEST_USB_IDS[@]}"
}

# shellcheck disable=SC2329
has_test_serial_port() {
    choose_test_serial_port
    [[ -n $PORT ]]
}

wait_for_test_serial_port() {
    echo "Waiting for the test firmware's USB serial port..."

    if ! wait_until "$SERIAL_PORT_TIMEOUT" has_test_serial_port; then
        echo "ERROR: The test firmware's USB serial port did not appear within ${SERIAL_PORT_TIMEOUT}s."
        exit 1
    fi
}

wait_for_port_to_disappear() {
    local port=$1
    local start
    start=$(date +%s)

    while [[ -e $port ]]; do
        if (( $(date +%s) - start >= RESET_TIMEOUT )); then
            return 1
        fi
        sleep 0.1
    done
}

open_serial_port() {
    exec 3<>"$1"
    stty "$SERIAL_BAUD" raw -echo <&3
}

reset_test_output_state() {
    OUTCOME=""
    START_COUNT=0
    LAST_TEST=""
    UNITY_FAILURES=""
    DONE_FAILURES=""
    BOOT_REPORT=""
}

handle_test_output_line() {
    local line=$1
    local done_pattern='ON-DEVICE-TESTING DONE ([0-9]+)'
    local summary_pattern='([0-9]+) Tests ([0-9]+) Failures ([0-9]+) Ignored'
    local result_pattern='^[^:]+:[0-9]+:([^:]+):(PASS|FAIL|IGNORE)'
    local fixture_pattern='^(TEST\([^)]*\))'

    case $line in
        *"ON-DEVICE-TESTING START"*)
            START_COUNT=$((START_COUNT + 1))
            if (( START_COUNT > 1 )); then
                OUTCOME=restarted
            fi
            return
            ;;
        *"ON-DEVICE-TESTING FAULT"* | *"ON-DEVICE-TESTING HANG"*)
            if (( START_COUNT > 0 )); then
                BOOT_REPORT=$line
                OUTCOME=reported
            else
                echo "NOTE: The board reported the line above from before this run."
            fi
            return
            ;;
    esac

    if (( START_COUNT == 0 )); then
        return
    fi

    if [[ $line =~ $done_pattern ]]; then
        DONE_FAILURES=${BASH_REMATCH[1]}
        OUTCOME="done"
    elif [[ $line =~ $summary_pattern ]]; then
        UNITY_FAILURES=${BASH_REMATCH[2]}
    elif [[ $line =~ $result_pattern ]]; then
        LAST_TEST=${BASH_REMATCH[1]}
    elif [[ $line =~ $fixture_pattern ]]; then
        LAST_TEST=${BASH_REMATCH[1]}
    fi
}

read_test_output() {
    local deadline=$1
    local remaining
    local line

    OUTCOME=""

    while [[ -z $OUTCOME ]]; do
        remaining=$(( deadline - $(date +%s) ))

        if (( remaining <= 0 )) || ! IFS= read -r -t "$remaining" line <&3; then
            if (( $(date +%s) >= deadline )); then
                OUTCOME=timeout
            else
                OUTCOME=ended
            fi
            return
        fi

        line=${line%$'\r'}
        echo "$line"
        handle_test_output_line "$line"
    done
}

read_lines_after_done() {
    local deadline=$(( $(date +%s) + 2 ))
    local line

    while (( $(date +%s) < deadline )) && IFS= read -r -t 1 line <&3; do
        echo "${line%$'\r'}"
    done
}

print_last_test() {
    if (( START_COUNT == 0 )); then
        echo "The tests did not start."
    elif [[ -n $LAST_TEST ]]; then
        echo "The last test that finished was $LAST_TEST."
    else
        echo "No test finished."
    fi
}

fail_test_run() {
    echo "ERROR: $1"
    print_last_test
    return 1
}

evaluate_test_output() {
    echo ""

    case $OUTCOME in
        "done")
            if [[ -z $UNITY_FAILURES ]]; then
                fail_test_run "The board printed the DONE line without Unity's summary line."
            elif [[ $UNITY_FAILURES != "$DONE_FAILURES" ]]; then
                fail_test_run "The DONE line reported $DONE_FAILURES failures, but Unity's summary reported $UNITY_FAILURES."
            elif (( DONE_FAILURES == 0 )); then
                echo "All tests passed."
            else
                echo "Some tests FAILED."
                return 1
            fi
            ;;
        restarted)
            fail_test_run "The board restarted during the tests."
            ;;
        reported)
            fail_test_run "The board restarted during the tests, and reported: ${BOOT_REPORT#*ON-DEVICE-TESTING }"
            ;;
        timeout)
            fail_test_run "Timed out after ${TEST_TIMEOUT}s without the DONE line."
            ;;
        *)
            fail_test_run "The output ended without the DONE line."
            ;;
    esac
}

read_report_after_restart() {
    echo "The serial port closed during the tests. Waiting for the board to restart..."

    if ! wait_until "$RECONNECT_TIMEOUT" has_test_serial_port; then
        echo "The serial port did not reappear within ${RECONNECT_TIMEOUT}s."
        return
    fi

    open_serial_port "$PORT"
    read_test_output $(( $(date +%s) + REPORT_TIMEOUT ))
    exec 3<&-

    if [[ $OUTCOME != reported ]]; then
        OUTCOME=restarted
    fi
}

run_tests_over_serial() {
    local port=$1
    local command=$2

    reset_test_output_state
    open_serial_port "$port"
    printf '%s\n' "$command" >&3
    echo "Running tests on $port..."

    read_test_output $(( $(date +%s) + TEST_TIMEOUT ))

    if [[ $OUTCOME == "done" ]]; then
        read_lines_after_done
    fi

    exec 3<&-

    if [[ $OUTCOME == ended ]] && (( START_COUNT > 0 )); then
        read_report_after_restart
    fi

    evaluate_test_output
}
