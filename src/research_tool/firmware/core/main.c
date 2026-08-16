/*
 * HomePod Research Tool — H-BOOT-009 USB Host Bring-Up
 * Observation only. No exploits / pad drive / DFU force.
 */

#include "config/config.h"
#include "timing/timing.h"
#include "logger/logger.h"
#include "console/console.h"
#include "state_machine/state_machine.h"
#include "host/host.h"
#include "apple/apple.h"

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "tusb.h"

#include <stdio.h>

static uint32_t s_boot_id = 1;
static bool s_banner_sent;

static void on_bus_state(hrt_bus_state_t from, hrt_bus_state_t to) {
    hrt_log_eventf("BusState %s -> %s", hrt_sm_name(from), hrt_sm_name(to));
}

static void on_attach(const hrt_device_info_t *info) {
    hrt_console_write("--------------------------------\n");
    hrt_console_write("USB Device\n");
    char buf[112];
    snprintf(buf, sizeof(buf), "VID: 0x%04X\nPID: 0x%04X\n", info->vid, info->pid);
    hrt_console_write(buf);
    snprintf(buf, sizeof(buf), "USB Class: 0x%02X\n", info->device_class);
    hrt_console_write(buf);
    snprintf(buf, sizeof(buf), "Configuration: %u (value %u)\n",
             info->bNumConfigurations, info->bConfigurationValue);
    hrt_console_write(buf);
    snprintf(buf, sizeof(buf), "Interface: %u  Class: 0x%02X Sub: 0x%02X Proto: 0x%02X\n",
             info->iface_num, info->iface_class, info->iface_subclass, info->iface_protocol);
    hrt_console_write(buf);
    if (info->manufacturer[0]) {
        hrt_console_write("Manufacturer: ");
        hrt_console_writeln(info->manufacturer);
    }
    if (info->product[0]) {
        hrt_console_write("Product: ");
        hrt_console_writeln(info->product);
    }
    hrt_console_write("--------------------------------\n");

#if HRT_ENABLE_APPLE_LAYER
    hrt_apple_on_device(info);
#endif
}

static void on_detach(uint8_t addr) {
    (void)addr;
}

static void maybe_send_banner(void) {
    if (s_banner_sent || !hrt_host_ready() || !tud_cdc_connected())
        return;
    hrt_console_banner_ready();
    s_banner_sent = true;
}

int main(void) {
    set_sys_clock_khz(HRT_SYS_CLK_KHZ, true);
    sleep_ms(10);

    /* Device CDC on native USB (port 0) for Mac console */
    tud_init(BOARD_TUD_RHPORT);

    hrt_timing_init();
    hrt_log_init();
    hrt_console_init();
    hrt_sm_init(on_bus_state);

    hrt_log_event("Firmware Start");
    hrt_host_init(on_attach, on_detach);

    /* Wait until PIO-USB host reports ready (events drained on core0) */
    absolute_time_t deadline = make_timeout_time_ms(2000);
    while (!hrt_host_ready() && absolute_time_diff_us(get_absolute_time(), deadline) > 0) {
        tud_task();
        hrt_host_task();
    }

    hrt_log_event("Platform Ready — connect USB device to PIO-USB port");

    while (true) {
        tud_task();
        hrt_host_task();
        maybe_send_banner();

        if (tud_cdc_available()) {
            char c = (char)tud_cdc_read_char();
            if (c == 'j' || c == 'J') {
                hrt_log_dump_json(s_boot_id++);
            } else if (c == 'd' || c == 'D') {
                hrt_log_dump_text();
            } else if (c == 'b' || c == 'B') {
                hrt_console_banner_ready();
            }
        }
        tight_loop_contents();
    }
}
