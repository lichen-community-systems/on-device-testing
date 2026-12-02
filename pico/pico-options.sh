# Copyright 2026, Lichen Community Systems Worker Cooperative Canada
# SPDX-License-Identifier: MIT

# shellcheck shell=bash disable=SC2034

FLASH_METHOD=openocd
TEST_USB_IDS=()
RESET_USB_IDS=()
BOARD_SERIAL=""
PROBE_RS_CHIP=RP235x
PROBE_RS_PROBE=""
OPENOCD_TARGET=target/rp2350.cfg
FIRMWARE=""
OPTION_SHIFT=0

BOOTSEL_TIMEOUT=60
RESTART_TIMEOUT=5
SERIAL_PORT_TIMEOUT=15

print_pico_options_usage() {
    echo "  --usb                  Flash with picotool over USB."
    echo "  --openocd              Flash with OpenOCD and a CMSIS-DAP debug probe. This is the default."
    echo "  --probe-rs             Flash with probe-rs and a debug probe."
    echo "  --usb-id VENDOR:PRODUCT"
    echo "                         The new firmware's USB IDs. VENDOR:* matches any product. Repeat it to accept several."
    echo "                         Defaults to $PICO_DEFAULT_USB_ID."
    echo "  --reset-usb-id VENDOR:PRODUCT"
    echo "                         The USB IDs of the firmware already on the board, which the script restarts in"
    echo "                         BOOTSEL mode. Repeat it to accept several. Defaults to the --usb-id IDs."
    echo "  --board-serial SERIAL  The board's USB serial number, which selects the board's ports and picotool devices."
    echo "  --chip CHIP            The chip name for probe-rs. Defaults to RP235x."
    echo "  --probe SELECTOR       The probe for probe-rs, as VID:PID or VID:PID:SERIAL."
    echo "  --openocd-target FILE  The OpenOCD target configuration. Defaults to target/rp2350.cfg."
}

print_pico_environment_usage() {
    echo "  PICO_BOARD_SERIAL      The board's USB serial number, if --board-serial is not given."
    echo "  PICO_SERIAL_PORT       The new firmware's serial port, if the board's USB serial number is not known."
    echo "  PICO_OPENOCD_PATH      The OpenOCD directory, for --openocd."
    echo "  PICOTOOL               The path to picotool."
    echo "  PICO_TOOLS_PATH        The directory to search for picotool. Defaults to ~/.pico-sdk."
    echo "  PROBE_RS               The path to probe-rs. Defaults to probe-rs on the PATH."
}

require_value() {
    if (( $2 < 2 )); then
        echo "ERROR: $1 needs a value."
        exit 1
    fi
}

parse_pico_option() {
    OPTION_SHIFT=1

    case $1 in
        --usb) FLASH_METHOD=usb ;;
        --openocd) FLASH_METHOD=openocd ;;
        --probe-rs) FLASH_METHOD=probe-rs ;;
        --usb-id) require_value "$1" $#; TEST_USB_IDS+=("$(lowercase "$2")"); OPTION_SHIFT=2 ;;
        --reset-usb-id) require_value "$1" $#; RESET_USB_IDS+=("$(lowercase "$2")"); OPTION_SHIFT=2 ;;
        --board-serial) require_value "$1" $#; BOARD_SERIAL=$2; OPTION_SHIFT=2 ;;
        --chip) require_value "$1" $#; PROBE_RS_CHIP=$2; OPTION_SHIFT=2 ;;
        --probe) require_value "$1" $#; PROBE_RS_PROBE=$2; OPTION_SHIFT=2 ;;
        --openocd-target) require_value "$1" $#; OPENOCD_TARGET=$2; OPTION_SHIFT=2 ;;
        -*) OPTION_SHIFT=0 ;;
        *) FIRMWARE=$1 ;;
    esac
}

finish_pico_options() {
    if [[ -z $FIRMWARE ]]; then
        echo "ERROR: Give the firmware file to flash."
        exit 1
    fi

    if [[ ! -f $FIRMWARE ]]; then
        echo "ERROR: Firmware not found: $FIRMWARE"
        exit 1
    fi

    USB_ID_GIVEN=false
    if (( ${#TEST_USB_IDS[@]} > 0 )); then
        USB_ID_GIVEN=true
    else
        TEST_USB_IDS=("$PICO_DEFAULT_USB_ID")
    fi

    if (( ${#RESET_USB_IDS[@]} == 0 )); then
        RESET_USB_IDS=("${TEST_USB_IDS[@]}")
    fi

    local pattern
    for pattern in "${TEST_USB_IDS[@]}"; do
        require_usb_id_pattern "$pattern" --usb-id
    done
    for pattern in "${RESET_USB_IDS[@]}"; do
        require_usb_id_pattern "$pattern" --reset-usb-id
    done

    if [[ -z $BOARD_SERIAL ]]; then
        BOARD_SERIAL=${PICO_BOARD_SERIAL:-}
    fi

    BOARD_SERIAL_FROM_USER=false
    if [[ -n $BOARD_SERIAL ]]; then
        BOARD_SERIAL_FROM_USER=true
    fi

    PROBE_RS=${PROBE_RS:-probe-rs}
    SERIAL_PORT_OVERRIDE=${PICO_SERIAL_PORT:-}
    SERIAL_PORT_VARIABLE=PICO_SERIAL_PORT
    BOARD_SERIAL_HINT="--board-serial or PICO_BOARD_SERIAL"

    if [[ $FLASH_METHOD == probe-rs ]] && ! command -v "$PROBE_RS" > /dev/null; then
        echo "ERROR: probe-rs not found. Install it, or set PROBE_RS to its path."
        exit 1
    fi
}
