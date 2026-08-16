#pragma once

/* H-BOOT-009 — all board pins/speeds live here. No hard-coded GPIOs elsewhere. */

#ifndef HRT_CONFIG_H
#define HRT_CONFIG_H

#define HRT_FIRMWARE_VERSION_MAJOR 1
#define HRT_FIRMWARE_VERSION_MINOR 0
#define HRT_FIRMWARE_VERSION_PATCH 0
#define HRT_FIRMWARE_VERSION_STRING "1.0.0"

/* Waveshare RP2350-PiZero onboard PIO-USB: DP=GPIO6, DM=GPIO7 (adjacent).
 * Override via -DUSB_DP_PIN=N if a board revision differs. */
#ifndef USB_DP_PIN
#define USB_DP_PIN 6
#endif
#ifndef USB_DM_PIN
#define USB_DM_PIN (USB_DP_PIN + 1)
#endif

#ifndef LED_PIN
#define LED_PIN 25
#endif

#ifndef SERIAL_BAUDRATE
#define SERIAL_BAUDRATE 115200
#endif

/* PIO-USB is Full-Speed host */
#ifndef USB_SPEED
#define USB_SPEED 12 /* Mbit/s FS */
#endif

#ifndef HRT_SYS_CLK_KHZ
#define HRT_SYS_CLK_KHZ 120000 /* must be multiple of 12 MHz for PIO-USB */
#endif

#ifndef HRT_ENABLE_APPLE_LAYER
#define HRT_ENABLE_APPLE_LAYER 1
#endif

#define HRT_APPLE_VID 0x05ACu

#define HRT_LOG_CAPACITY 128
#define HRT_LOG_LINE_MAX 128

#endif
