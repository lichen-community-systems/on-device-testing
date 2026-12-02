# Copyright 2026, Lichen Community Systems Worker Cooperative Canada
# SPDX-License-Identifier: MIT

# shellcheck shell=bash disable=SC2153

# shellcheck disable=SC2034
PICO_DEFAULT_USB_ID=2e8a:0009

BOARD_SERIAL_CONFIRMED=false
DEVICE_SELECTION=()
PROBE_RS_OPTIONS=()
OLD_PORT=""

find_picotool() {
    if [[ -n ${PICOTOOL:-} ]]; then
        echo "$PICOTOOL"
        return 0
    fi

    if command -v picotool; then
        return 0
    fi

    local versions_dir=${PICO_TOOLS_PATH:-$HOME/.pico-sdk}/picotool
    local version
    version=$(list_picotool_versions "$versions_dir" | sort_versions | tail -n 1)
    if [[ -n $version ]]; then
        echo "$versions_dir/$version/picotool/picotool"
        return 0
    fi

    local picotool_dir
    picotool_dir=$(grep "^picotool_DIR:" "$1" 2>/dev/null | cut -d= -f2)
    if [[ -n $picotool_dir && -x $picotool_dir/picotool ]]; then
        echo "$picotool_dir/picotool"
        return 0
    fi

    return 1
}

find_cmake_cache() {
    local dir=$1

    while [[ -n $dir && $dir != / ]]; do
        if [[ -f $dir/CMakeCache.txt ]]; then
            echo "$dir/CMakeCache.txt"
            return 0
        fi
        dir=$(dirname "$dir")
    done

    return 1
}

list_picotool_versions() {
    local candidate
    local version

    for candidate in "$1"/*/picotool/picotool; do
        if [[ -x $candidate ]]; then
            version=${candidate#"$1"/}
            echo "${version%%/*}"
        fi
    done
}

sort_versions() {
    awk -F'[.-]' '{ print $1, $2, $3, (NF > 3 ? 0 : 1), $0 }' |
        sort -k1,1n -k2,2n -k3,3n -k4,4n -k5,5 |
        awk '{ print $5 }'
}

list_bootsel_devices() {
    local picotool=$1
    shift

    local info
    if ! info=$("$picotool" info -d "$@" 2>/dev/null); then
        return 0
    fi

    local devices
    devices=$(sed -n 's/.*RP[0-9A-Za-z]* device at bus \([0-9][0-9]*\), address \([0-9][0-9]*\).*/\1 \2/p' <<< "$info")

    if [[ -n $devices ]]; then
        echo "$devices"
    elif grep -Eq '^[[:space:]]*type:[[:space:]]+RP' <<< "$info"; then
        echo single
    fi
}

request_bootsel_via_serial() {
    stty 9600 < "$1" || return 1

    stty 1200 < "$1" || true
}

has_bootsel_device() {
    if [[ $BOARD_SERIAL_FROM_USER == true ]]; then
        [[ -n $(list_bootsel_devices "$PICOTOOL" --ser "$BOARD_SERIAL") ]]
    else
        [[ -n $(list_bootsel_devices "$PICOTOOL") ]]
    fi
}

restart_with_picotool() {
    if [[ -z $PORT_VENDOR || -z $PORT_PRODUCT ]]; then
        return 1
    fi

    local id="$PORT_VENDOR:$PORT_PRODUCT"
    if (( $(count_lines "$(list_matching_usb_serial_ports "$id")") != 1 )); then
        return 1
    fi

    echo "Asking picotool to restart the board with USB IDs $id in BOOTSEL mode..."
    "$PICOTOOL" reboot -u -f --vid "0x$PORT_VENDOR" --pid "0x$PORT_PRODUCT" > /dev/null 2>&1 || true
    wait_until "$RESTART_TIMEOUT" has_bootsel_device
}

restart_with_serial_port() {
    echo "Asking the board on $PORT to restart in BOOTSEL mode by setting the port to 1200 baud..."
    request_bootsel_via_serial "$PORT" > /dev/null 2>&1 || true
    wait_until "$RESTART_TIMEOUT" has_bootsel_device
}

enter_bootsel() {
    if has_bootsel_device; then
        return
    fi

    choose_serial_port "${RESET_USB_IDS[@]}"

    if [[ -n $PORT ]]; then
        if [[ -z $BOARD_SERIAL && -n $PORT_SERIAL ]]; then
            BOARD_SERIAL=$PORT_SERIAL
        fi

        if restart_with_picotool || restart_with_serial_port; then
            return
        fi
    else
        echo "The script found no serial port with the running firmware's USB IDs (${RESET_USB_IDS[*]})."
    fi

    echo "Put the board in BOOTSEL mode: hold BOOTSEL and press RESET, or hold BOOTSEL while you connect the USB cable."

    if ! wait_until "$BOOTSEL_TIMEOUT" has_bootsel_device; then
        echo "ERROR: No board in BOOTSEL mode appeared within ${BOOTSEL_TIMEOUT}s."
        exit 1
    fi
}

choose_bootsel_device() {
    if [[ -n $BOARD_SERIAL && -n $(list_bootsel_devices "$PICOTOOL" --ser "$BOARD_SERIAL") ]]; then
        DEVICE_SELECTION=(--ser "$BOARD_SERIAL")
        BOARD_SERIAL_CONFIRMED=true
        return
    fi

    if [[ $BOARD_SERIAL_FROM_USER == true ]]; then
        echo "ERROR: No board in BOOTSEL mode has the USB serial number $BOARD_SERIAL."
        exit 1
    fi

    local devices
    devices=$(list_bootsel_devices "$PICOTOOL")
    local count
    count=$(count_lines "$devices")

    if (( count == 0 )); then
        echo "ERROR: The board left BOOTSEL mode before the script could flash it."
        exit 1
    fi

    if (( count > 1 )); then
        echo "ERROR: $count boards are in BOOTSEL mode. The script will not flash any of them, because it can not tell which one is the board to flash. Disconnect the other boards, restart them, or choose the board by its USB serial number."
        exit 1
    fi

    if [[ $devices != single ]]; then
        DEVICE_SELECTION=(--bus "${devices% *}" --address "${devices#* }")
    fi
}

flash_with_picotool() {
    local cmake_cache
    cmake_cache=$(find_cmake_cache "$(cd "$(dirname "$FIRMWARE")" && pwd)") || true

    if ! PICOTOOL=$(find_picotool "$cmake_cache"); then
        echo "ERROR: picotool not found. Install it, set PICOTOOL to its path, or set PICO_TOOLS_PATH to the directory that contains picotool/<version>/picotool/picotool."
        exit 1
    fi

    enter_bootsel
    choose_bootsel_device

    echo "Flashing firmware with picotool..."
    "$PICOTOOL" load -v -x "$FIRMWARE" "${DEVICE_SELECTION[@]}"

    if [[ $BOARD_SERIAL_FROM_USER != true && $BOARD_SERIAL_CONFIRMED != true ]]; then
        BOARD_SERIAL=""
    fi
}

record_port_before_reset() {
    choose_serial_port "${RESET_USB_IDS[@]}" "${TEST_USB_IDS[@]}"
    OLD_PORT=$PORT
}

wait_for_old_port_to_disappear() {
    if [[ -n $OLD_PORT ]]; then
        wait_for_port_to_disappear "$OLD_PORT" || true
    fi
}

flash_with_openocd() {
    local openocd_path=${PICO_OPENOCD_PATH:?Set PICO_OPENOCD_PATH to your OpenOCD directory}

    record_port_before_reset

    echo "Flashing firmware via debug probe..."
    "$openocd_path/openocd" \
        -s "$openocd_path/scripts" \
        -f interface/cmsis-dap.cfg -f "$OPENOCD_TARGET" \
        -c "adapter speed 5000" \
        -c "program $FIRMWARE verify reset exit"

    wait_for_old_port_to_disappear
}

set_probe_rs_options() {
    PROBE_RS_OPTIONS=(--chip "$PROBE_RS_CHIP")

    if [[ -n $PROBE_RS_PROBE ]]; then
        PROBE_RS_OPTIONS+=(--probe "$PROBE_RS_PROBE")
    fi
}

flash_with_probe_rs() {
    set_probe_rs_options
    record_port_before_reset

    echo "Flashing firmware with probe-rs..."
    "$PROBE_RS" download "${PROBE_RS_OPTIONS[@]}" "$FIRMWARE"
    "$PROBE_RS" reset "${PROBE_RS_OPTIONS[@]}"

    wait_for_old_port_to_disappear
}
