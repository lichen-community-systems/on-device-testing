# Copyright 2026, Lichen Community Systems Worker Cooperative Canada
# SPDX-License-Identifier: MIT

# shellcheck shell=bash disable=SC2034

PORT=""
PORT_VENDOR=""
PORT_PRODUCT=""
PORT_SERIAL=""
BOARD_SERIAL_HINT=""

list_usb_serial_ports() {
    if [[ $(uname -s) == Darwin ]]; then
        list_macos_usb_serial_ports
    else
        list_linux_usb_serial_ports
    fi
}

list_macos_usb_serial_ports() {
    ioreg -r -c IOUSBHostDevice -l -w 0 |
        awk '
            /<class IOUSBHostDevice,/ { vendor = ""; product = ""; serial = "" }
            /"idVendor" = / { vendor = $NF }
            /"idProduct" = / { product = $NF }
            /"USB Serial Number" = / { serial = $0; sub(/.*"USB Serial Number" = "/, "", serial); sub(/".*/, "", serial) }
            /"IOCalloutDevice" = / && vendor != "" {
                port = $NF
                gsub(/"/, "", port)
                printf "%s %04x %04x %s\n", port, vendor, product, serial
            }' |
        sort -u
}

list_linux_usb_serial_ports() {
    local port
    local usb_device

    for port in /dev/ttyACM*; do
        if [[ ! -e $port ]]; then
            continue
        fi

        usb_device=/sys/class/tty/${port#/dev/}/device/..
        echo "$port $(cat "$usb_device/idVendor" 2>/dev/null) $(cat "$usb_device/idProduct" 2>/dev/null) $(cat "$usb_device/serial" 2>/dev/null)"
    done
}

require_usb_id_pattern() {
    if [[ ! $1 =~ ^[0-9a-f]{4}:([0-9a-f]{4}|\*)$ ]]; then
        echo "ERROR: $2 must be VENDOR:PRODUCT or VENDOR:*, with four-digit hexadecimal IDs such as 2e8a:0009: $1"
        exit 1
    fi
}

lowercase() {
    tr '[:upper:]' '[:lower:]' <<< "$1"
}

usb_id_matches() {
    local pattern_vendor=${1%%:*}
    local pattern_product=${1#*:}

    [[ $pattern_vendor == "$2" && ( $pattern_product == "*" || $pattern_product == "$3" ) ]]
}

list_matching_usb_serial_ports() {
    local port
    local vendor
    local product
    local serial
    local pattern

    while read -r port vendor product serial; do
        for pattern in "$@"; do
            if usb_id_matches "$pattern" "$vendor" "$product"; then
                echo "$port $vendor $product $serial"
                break
            fi
        done
    done < <(list_usb_serial_ports)
}

set_port_from_line() {
    read -r PORT PORT_VENDOR PORT_PRODUCT PORT_SERIAL <<< "$1"
}

print_port_lines() {
    local line

    while IFS= read -r line; do
        echo "  $line"
    done <<< "$1"
}

print_port_choice_hint() {
    if [[ -n $BOARD_SERIAL_HINT ]]; then
        echo "Choose the board by its USB serial number with $BOARD_SERIAL_HINT, or set $SERIAL_PORT_VARIABLE to its port."
    else
        echo "Set $SERIAL_PORT_VARIABLE to the board's port."
    fi
}

choose_serial_port() {
    PORT=""
    PORT_VENDOR=""
    PORT_PRODUCT=""
    PORT_SERIAL=""

    local ports
    ports=$(list_matching_usb_serial_ports "$@")

    if [[ -n $BOARD_SERIAL ]]; then
        ports=$(awk -v serial="$BOARD_SERIAL" '$4 == serial' <<< "$ports")

        if (( $(count_lines "$ports") > 1 )); then
            echo "ERROR: More than one serial port belongs to the board with USB serial number $BOARD_SERIAL:"
            print_port_lines "$ports"
            echo "Set $SERIAL_PORT_VARIABLE to the port that carries the test output."
            exit 1
        fi
    elif [[ -n $SERIAL_PORT_OVERRIDE ]]; then
        if [[ -e $SERIAL_PORT_OVERRIDE ]]; then
            set_port_from_line "$(awk -v port="$SERIAL_PORT_OVERRIDE" '$1 == port' <<< "$(list_usb_serial_ports)")"
            PORT=$SERIAL_PORT_OVERRIDE
        fi
        return 0
    elif (( $(count_lines "$ports") > 1 )); then
        echo "ERROR: More than one serial port has the board's USB IDs ($*):"
        print_port_lines "$ports"
        print_port_choice_hint
        exit 1
    fi

    if [[ -n $ports ]]; then
        set_port_from_line "$ports"
    fi
}

count_lines() {
    awk 'NF { count++ } END { print count + 0 }' <<< "$1"
}
