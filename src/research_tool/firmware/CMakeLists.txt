cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2 CACHE STRING "Board type")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Platform")

# Reproducible paths (override with env)
if(NOT DEFINED ENV{PICO_SDK_PATH})
  set(ENV{PICO_SDK_PATH} "${CMAKE_CURRENT_LIST_DIR}/../../vendor/pico-sdk")
endif()
set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})

include(${CMAKE_CURRENT_LIST_DIR}/pico_sdk_import.cmake)

project(homepod_research_tool_v2 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

set(PICO_PIO_USB_PATH "${CMAKE_CURRENT_LIST_DIR}/../../vendor/Pico-PIO-USB" CACHE PATH "Pico-PIO-USB")
add_subdirectory(${PICO_PIO_USB_PATH} pico_pio_usb)

set(PICO_TINYUSB_PATH ${PICO_SDK_PATH}/lib/tinyusb)

add_executable(research_tool
  core/main.c
  console/console.c
  timing/timing.c
  logger/logger.c
  state_machine/state_machine.c
  host/host.c
  apple/apple.c
  usb/usb_descriptors.c
  ${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/dcd_pio_usb.c
  ${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/hcd_pio_usb.c
)

target_include_directories(research_tool PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/config
)

target_compile_definitions(research_tool PRIVATE
  PIO_USB_USE_TINYUSB
  CFG_TUSB_CONFIG_FILE=\"tusb_config.h\"
)

# Fix TinyUSB PIO stubs that return early on some SDK versions (Waveshare note)
# — leave upstream; link and see.

target_compile_options(research_tool PRIVATE -Wall -Wextra)
target_link_options(research_tool PRIVATE -Xlinker --print-memory-usage)

target_link_libraries(research_tool PRIVATE
  pico_stdlib
  pico_multicore
  pico_pio_usb
  tinyusb_device
  tinyusb_host
  hardware_clocks
)

pico_enable_stdio_usb(research_tool 0)
pico_enable_stdio_uart(research_tool 0)
pico_add_extra_outputs(research_tool)
