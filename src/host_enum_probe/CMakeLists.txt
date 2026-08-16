# host_enum_probe — minimal PIO-USB host enumerator + CDC diagnostics
# Separate from usbliter8; does NOT link exploit.c / usb.c multicore helper.
#
# CDC (native USB device) + PIO host share core0:
#   - tud_task() in main loop
#   - pio_usb_host_frame() ~1 ms (skip_alarm_pool)
#
# Pinout comes ONLY from boards/${PICO_BOARD}.cmake (no duplicate DP define here).

cmake_minimum_required(VERSION 3.13)

set(USBLITER8_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include(${USBLITER8_ROOT}/pico_sdk_import.cmake)

project(host_enum_probe C CXX ASM)

# Default; RP2040 board profiles may override to Release.
set(CMAKE_BUILD_TYPE MinSizeRel)

set(BOARD_DEFINITION ${USBLITER8_ROOT}/boards/${PICO_BOARD}.cmake)
if (NOT EXISTS ${BOARD_DEFINITION})
    message(FATAL_ERROR "Board definition missing: ${BOARD_DEFINITION}")
endif()
include(${BOARD_DEFINITION})

pico_sdk_init()

add_executable(host_enum_probe
    main.c
    ${USBLITER8_ROOT}/bus.c
)

pico_set_program_name(host_enum_probe "host_enum_probe")
pico_set_program_version(host_enum_probe "0.8")

target_compile_definitions(host_enum_probe PRIVATE
    PICO_STACK_SIZE=0x1000
    PICO_PRINTF_SUPPORT_EXPONENTIAL=0
    PICO_PRINTF_SUPPORT_FLOAT=0
    PICO_PRINTF_SUPPORT_PTRDIFF_T=0
    HOST_ENUM_PROBE=1
    HOST_ENUM_PROBE_DIAG=1
    # Do not block forever inside stdio_init waiting for CDC
    PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=0
    # Avoid accidental reboot when host opens the CDC port
    PICO_STDIO_USB_RESET_ON_BAUD_CHANGE=0
)

target_include_directories(host_enum_probe PRIVATE
    ${USBLITER8_ROOT}
    ${CMAKE_CURRENT_LIST_DIR}
)

pico_enable_stdio_uart(host_enum_probe 0)
pico_enable_stdio_usb(host_enum_probe 1)

# Pin comes from board profile ONLY — do not add_compile_definitions(PIO_USB_DP_PIN_DEFAULT=...) here.
add_subdirectory(${USBLITER8_ROOT}/pio_usb ${CMAKE_BINARY_DIR}/pio_usb)

target_link_libraries(host_enum_probe
    pico_stdlib
    pio_usb
)

pico_add_extra_outputs(host_enum_probe)
