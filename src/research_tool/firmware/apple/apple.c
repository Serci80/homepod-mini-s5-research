#include "apple/apple.h"
#include "config/config.h"
#include "console/console.h"

#include <stdio.h>

const char *hrt_apple_state_name(uint16_t vid, uint16_t pid) {
    if (vid != HRT_APPLE_VID)
        return NULL;
    switch (pid) {
    case 0x12B0: return "BootedOS";
    case 0x1281: return "iBoot Recovery";
    case 0x12AC: return "RestoreOS";
    case 0x1227: return "SecureROM DFU";
    default:     return "Apple (other)";
    }
}

void hrt_apple_on_device(const hrt_device_info_t *info) {
    if (!info || info->vid != HRT_APPLE_VID)
        return;

    const char *st = hrt_apple_state_name(info->vid, info->pid);
    char buf[128];

    hrt_console_write("---------------------------------\n");
    hrt_console_write("Apple Device detected\n\n");
    snprintf(buf, sizeof(buf), "VID:\n0x%04X\n\n", info->vid);
    hrt_console_write(buf);
    snprintf(buf, sizeof(buf), "PID:\n0x%04X\n\n", info->pid);
    hrt_console_write(buf);
    if (info->product[0]) {
        hrt_console_write("Product:\n");
        hrt_console_write(info->product);
        hrt_console_write("\n\n");
    }
    if (st) {
        hrt_console_write("State:\n");
        hrt_console_write(st);
        hrt_console_write("\n");
    }
    hrt_console_write("---------------------------------\n");
}
