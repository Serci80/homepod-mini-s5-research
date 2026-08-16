#include "console.h"
#include "config/config.h"

#include <stdio.h>
#include <string.h>
#include "tusb.h"

void hrt_console_init(void) {
    /* CDC via TinyUSB device stack on native USB */
}

void hrt_console_flush(void) {
    if (tud_cdc_connected())
        tud_cdc_write_flush();
}

void hrt_console_write(const char *s) {
    if (!s)
        return;
    if (tud_cdc_connected()) {
        tud_cdc_write_str(s);
        tud_cdc_write_flush();
    }
}

void hrt_console_writeln(const char *s) {
    hrt_console_write(s);
    hrt_console_write("\n");
}

void hrt_console_banner_ready(void) {
    hrt_console_write("--------------------------------\n");
    hrt_console_write("HomePod Research Tool\n");
    hrt_console_write("Firmware V1\n");
    hrt_console_write("RP2350 online\n");
    hrt_console_write("PIO-USB initialized\n");
    hrt_console_write("USB Host ready\n");
    hrt_console_write("Waiting for device...\n");
    hrt_console_write("--------------------------------\n");
}
