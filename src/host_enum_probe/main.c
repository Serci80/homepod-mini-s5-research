/*
 * host_enum_probe — CDC-stable PIO-USB host enumerator + line-state diagnostics
 *
 * Native USB (CDC stdio) + PIO-USB host on ONE core.
 * skip_alarm_pool: main loop drives pio_usb_host_frame() + tud_task().
 *
 * NO exploit, NO vendor requests, NO DFU, NO payload.
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "pico/time.h"
#include "tusb.h"

#include "bus.h"
#include "pio_usb_ll.h"
#include "usb_definitions.h"
#include "ep0_diag.h"

#ifndef BOARD_NAME
#define BOARD_NAME "unknown"
#endif

#ifndef PIO_USB_DP_PIN_DEFAULT
#error PIO_USB_DP_PIN_DEFAULT must come from board profile
#endif

volatile ep0_diag_t g_ep0_diag;

#define LOG(fmt, ...)                                                          \
    do {                                                                       \
        printf(fmt "\n", ##__VA_ARGS__);                                       \
        fflush(stdout);                                                        \
    } while (0)

#define USB_ADDR_NEW     1
#define XFER_TIMEOUT_MS  500
#define HEARTBEAT_MS     2000
#define LINE_POLL_MS     250

struct usb_setup_req {
    uint8_t bmRequestType;
    uint8_t bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} __attribute__((packed));

struct usb_device_descriptor {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint16_t bcdUSB;
    uint8_t bDeviceClass;
    uint8_t bDeviceSubClass;
    uint8_t bDeviceProtocol;
    uint8_t bMaxPacketSize0;
    uint16_t idVendor;
    uint16_t idProduct;
    uint16_t bcdDevice;
    uint8_t iManufacturer;
    uint8_t iProduct;
    uint8_t iSerialNumber;
    uint8_t bNumConfigurations;
} __attribute__((packed));

static bus_t g_bus;
static absolute_time_t g_next_heartbeat;
static absolute_time_t g_next_host_frame;
static absolute_time_t g_next_line_poll;
static bool g_enumerated_this_attach;
static bool g_was_connected;
static int g_last_line = -1;
static int g_last_phys_dp = -1;
static int g_last_phys_dm = -1;
static uint32_t g_frame_ticks;

static void service_usb(void) {
    tud_task();
}

/* Called from bus.c during blocking waits / control xfers */
void bus_idle_hook(void) {
    tud_task();
    if (time_reached(g_next_host_frame)) {
        g_next_host_frame = make_timeout_time_us(1000);
        pio_usb_host_frame();
        g_frame_ticks++;
    }
}

static const char *line_name(port_pin_status_t s) {
    switch (s) {
    case PORT_PIN_SE0:
        return "SE0";
    case PORT_PIN_FS_IDLE:
        return "FS_IDLE(J)";
    case PORT_PIN_LS_IDLE:
        return "LS_IDLE(K)";
    case PORT_PIN_SE1:
        return "SE1";
    default:
        return "UNKNOWN";
    }
}

/* True pad level: temporarily clear INOVER (PIO-USB sets invert on DP/DM). */
static int gpio_phys_level(uint pin) {
    gpio_set_inover(pin, GPIO_OVERRIDE_NORMAL);
    busy_wait_us_32(1);
    int v = gpio_get(pin) ? 1 : 0;
    gpio_set_inover(pin, GPIO_OVERRIDE_INVERT);
    return v;
}

static void maybe_heartbeat(void) {
    if (!time_reached(g_next_heartbeat)) {
        return;
    }
    g_next_heartbeat = make_timeout_time_ms(HEARTBEAT_MS);

    uint8_t dp = g_bus.root ? g_bus.root->pin_dp : (uint8_t)PIO_USB_DP_PIN_DEFAULT;
    uint8_t dm = g_bus.root ? g_bus.root->pin_dm : (uint8_t)(PIO_USB_DP_PIN_DEFAULT + 1);
    int phys_dp = gpio_phys_level(dp);
    int phys_dm = gpio_phys_level(dm);
    port_pin_status_t ls =
        g_bus.root ? pio_usb_bus_get_line_state(g_bus.root) : PORT_PIN_SE0;

    LOG("alive frames=%lu connected=%d line=%s(%u) GP%u=%d GP%u=%d",
        (unsigned long)g_frame_ticks, g_bus.root && g_bus.root->connected ? 1 : 0,
        line_name(ls), (unsigned)ls, dp, phys_dp, dm, phys_dm);
}

static void service_host_frame(void) {
    if (time_reached(g_next_host_frame)) {
        g_next_host_frame = make_timeout_time_us(1000);
        pio_usb_host_frame();
        g_frame_ticks++;
    }
}

static void maybe_line_diag(void) {
    if (!g_bus.root || !time_reached(g_next_line_poll)) {
        return;
    }
    g_next_line_poll = make_timeout_time_ms(LINE_POLL_MS);

    uint8_t dp = g_bus.root->pin_dp;
    uint8_t dm = g_bus.root->pin_dm;
    int phys_dp = gpio_phys_level(dp);
    int phys_dm = gpio_phys_level(dm);
    port_pin_status_t ls = pio_usb_bus_get_line_state(g_bus.root);

    bool changed = (g_last_line != (int)ls) || (g_last_phys_dp != phys_dp) ||
                   (g_last_phys_dm != phys_dm);
    if (!changed) {
        return;
    }

    g_last_line = (int)ls;
    g_last_phys_dp = phys_dp;
    g_last_phys_dm = phys_dm;

    LOG("LINE change: state=%s(%u) phys GP%u=%d GP%u=%d root.connected=%d",
        line_name(ls), (unsigned)ls, dp, phys_dp, dm, phys_dm,
        g_bus.root->connected ? 1 : 0);

    if (ls == PORT_PIN_SE0) {
        LOG("  hint: SE0 = both lines low (host pull-downs). Device D+/D- pull-up not seen.");
    } else if (ls == PORT_PIN_FS_IDLE) {
        LOG("  hint: FS_IDLE = D+ high / D- low — Full-Speed device attach signature.");
    } else if (ls == PORT_PIN_LS_IDLE) {
        LOG("  hint: LS_IDLE = D- high / D+ low — Low-Speed device attach signature.");
    }
}

static void pump(void) {
    service_usb();
    service_host_frame();
    maybe_line_diag();
    maybe_heartbeat();
}

static void sleep_ms_pumped(uint32_t ms) {
    absolute_time_t deadline = make_timeout_time_ms(ms);
    while (!time_reached(deadline)) {
        pump();
        sleep_us(200);
    }
}

static const char *xfer_err(int rc) {
    if (rc == 0) return "OK";
    if (rc == -1) return "SEND_SETUP_FAILED";
    if (rc == -2) return "TIMEOUT";
    if (rc == -3) return "CONTROL_ERROR";
    if (rc == -4) return "STALL";
    return "UNKNOWN";
}

static const char *pid_name(uint8_t pid) {
    switch (pid) {
    case 0:
        return "NONE/TIMEOUT";
    case USB_PID_ACK:
        return "ACK";
    case USB_PID_NAK:
        return "NAK";
    case USB_PID_STALL:
        return "STALL";
    case USB_PID_DATA0:
        return "DATA0";
    case USB_PID_DATA1:
        return "DATA1";
    case USB_PID_SETUP:
        return "SETUP";
    default:
        return "OTHER";
    }
}

static const char *stage_name(uint8_t s) {
    switch (s) {
    case STAGE_SETUP:
        return "SETUP";
    case STAGE_IN:
        return "IN";
    case STAGE_OUT:
        return "OUT";
    case STAGE_STATUS:
        return "STATUS";
    default:
        return "?";
    }
}

static void log_line_at(const char *tag) {
    if (!g_bus.root) {
        LOG("LINE %s: (no root)", tag);
        return;
    }
    uint8_t dp = g_bus.root->pin_dp;
    uint8_t dm = g_bus.root->pin_dm;
    int phys_dp = gpio_phys_level(dp);
    int phys_dm = gpio_phys_level(dm);
    port_pin_status_t ls = pio_usb_bus_get_line_state(g_bus.root);
    LOG("LINE %s: state=%s(%u) GP%u=%d GP%u=%d", tag, line_name(ls), (unsigned)ls, dp,
        phys_dp, dm, phys_dm);
}

static void log_ep0_diag(const char *tag) {
    LOG("EP0 DIAG [%s]:", tag);
    LOG("  send_setup_ok=%u", g_ep0_diag.send_setup_ok);
    LOG("  hang_point=%u hang_wait_us=%lu (0=none 1=TX_irq 2=TX_stall 3=RX_irq 4=PRE_irq 5=PRE_stall)",
        g_ep0_diag.hang_point, (unsigned long)g_ep0_diag.hang_wait_us);
    LOG("  SETUP attempts=%u handshake=%s(0x%02X) last_res=%d", g_ep0_diag.setup_attempts,
        pid_name(g_ep0_diag.setup_handshake), g_ep0_diag.setup_handshake,
        g_ep0_diag.setup_last_res);
    LOG("  IN attempts=%u expect=%s rx_pid=%s(0x%02X) rx_len=%d last_res=%d",
        g_ep0_diag.in_attempts, pid_name(g_ep0_diag.in_expect_pid),
        pid_name(g_ep0_diag.in_rx_pid), g_ep0_diag.in_rx_pid, (int)g_ep0_diag.in_rx_len,
        g_ep0_diag.in_last_res);
    LOG("  irq complete=%u error=%u stall=%u ctrl_stage=%s ctrl_op=%u", g_ep0_diag.irq_complete,
        g_ep0_diag.irq_error, g_ep0_diag.irq_stall, stage_name(g_ep0_diag.ctrl_stage),
        g_ep0_diag.ctrl_op);
    LOG("  TURNAROUND: eop=%u stall_ok=%u eop_to_arm_us=%u arm_to_edge_us=%u rx_start=%u",
        g_ep0_diag.ta_tx_eop_seen, g_ep0_diag.ta_tx_stall_ok, g_ep0_diag.ta_eop_to_arm_us,
        g_ep0_diag.ta_arm_to_edge_us, g_ep0_diag.ta_rx_start_seen);
    LOG("  TURNAROUND: rx_irq_arm=0x%02X rx_irq_wait=0x%02X rx_b0=0x%02X rx_b1=0x%02X",
        g_ep0_diag.ta_rx_irq_at_arm, g_ep0_diag.ta_rx_irq_at_wait, g_ep0_diag.ta_rx_b0,
        g_ep0_diag.ta_rx_b1);
    LOG("  TURNAROUND: line_at_arm=%u invGP_dp=%u invGP_dm=%u", g_ep0_diag.ta_line_at_arm,
        g_ep0_diag.ta_phys_dp_arm, g_ep0_diag.ta_phys_dm_arm);
    LOG("  ENCODE: SETUP token %02X %02X %02X %02X (crc5=0x%02X) DATA0 crc16=0x%04X",
        g_ep0_diag.ta_token0, g_ep0_diag.ta_token1, g_ep0_diag.ta_token2, g_ep0_diag.ta_token3,
        g_ep0_diag.ta_crc5, g_ep0_diag.ta_crc16);
    if (g_bus.dev) {
        LOG("  live control_pipe.operation=%u stage=%u", (unsigned)g_bus.dev->control_pipe.operation,
            (unsigned)g_bus.dev->control_pipe.stage);
    }
}

static int ctrl_in(bus_t *b, uint8_t bm, uint8_t req, uint16_t value, uint16_t index,
                   uint8_t *data, uint16_t len) {
    struct usb_setup_req setup = {
        .bmRequestType = bm,
        .bRequest = req,
        .wValue = value,
        .wIndex = index,
        .wLength = len,
    };
    return bus_control_xfer(b, (const uint8_t *)&setup, data, len, true, XFER_TIMEOUT_MS);
}

static int ctrl_out(bus_t *b, uint8_t bm, uint8_t req, uint16_t value, uint16_t index) {
    struct usb_setup_req setup = {
        .bmRequestType = bm,
        .bRequest = req,
        .wValue = value,
        .wIndex = index,
        .wLength = 0,
    };
    return bus_control_xfer(b, (const uint8_t *)&setup, NULL, 0, false, XFER_TIMEOUT_MS);
}

static void dump_device_desc(const struct usb_device_descriptor *d) {
    LOG("GET_DESCRIPTOR(Device) fields:");
    LOG("  bLength=%u bDescriptorType=0x%02X", d->bLength, d->bDescriptorType);
    LOG("  bcdUSB=0x%04X", d->bcdUSB);
    LOG("  bDeviceClass=0x%02X", d->bDeviceClass);
    LOG("  bDeviceSubClass=0x%02X", d->bDeviceSubClass);
    LOG("  bDeviceProtocol=0x%02X", d->bDeviceProtocol);
    LOG("  bMaxPacketSize0=%u", d->bMaxPacketSize0);
    LOG("  idVendor=0x%04X", d->idVendor);
    LOG("  idProduct=0x%04X", d->idProduct);
    LOG("  bcdDevice=0x%04X", d->bcdDevice);
    LOG("  iManufacturer=%u iProduct=%u iSerialNumber=%u", d->iManufacturer, d->iProduct,
        d->iSerialNumber);
    LOG("  bNumConfigurations=%u", d->bNumConfigurations);
    if (d->idVendor == 0x05AC) {
        LOG("  note: Apple VID 0x05AC confirmed");
    } else {
        LOG("  note: VID is NOT 0x05AC (got 0x%04X)", d->idVendor);
    }
}

static void dump_config_prefix(const uint8_t *cfg, uint16_t len) {
    if (len < 9) {
        LOG("Configuration Descriptor too short (%u)", len);
        return;
    }
    LOG("GET_DESCRIPTOR(Configuration) prefix:");
    LOG("  bLength=%u bDescriptorType=0x%02X", cfg[0], cfg[1]);
    LOG("  wTotalLength=%u", (uint16_t)(cfg[2] | (cfg[3] << 8)));
    LOG("  bNumInterfaces=%u", cfg[4]);
    LOG("  bConfigurationValue=%u", cfg[5]);
    LOG("  iConfiguration=%u", cfg[6]);
    LOG("  bmAttributes=0x%02X", cfg[7]);
    LOG("  bMaxPower=%u (=> %u mA)", cfg[8], (unsigned)cfg[8] * 2);

    uint16_t total = (uint16_t)(cfg[2] | (cfg[3] << 8));
    if (total > len) total = len;
    uint16_t off = 9;
    while (off + 2 <= total) {
        uint8_t bl = cfg[off];
        uint8_t dt = cfg[off + 1];
        if (bl < 2 || off + bl > total) break;
        if (dt == 0x04 && bl >= 9) {
            LOG("Interface Descriptor @%u:", off);
            LOG("  bInterfaceNumber=%u bAlternateSetting=%u bNumEndpoints=%u", cfg[off + 2],
                cfg[off + 3], cfg[off + 4]);
            LOG("  bInterfaceClass=0x%02X SubClass=0x%02X Protocol=0x%02X", cfg[off + 5],
                cfg[off + 6], cfg[off + 7]);
        } else if (dt == 0x05 && bl >= 7) {
            LOG("Endpoint Descriptor @%u:", off);
            LOG("  bEndpointAddress=0x%02X bmAttributes=0x%02X wMaxPacketSize=%u bInterval=%u",
                cfg[off + 2], cfg[off + 3], (uint16_t)(cfg[off + 4] | (cfg[off + 5] << 8)),
                cfg[off + 6]);
        } else {
            LOG("Descriptor @%u: type=0x%02X length=%u", off, dt, bl);
        }
        off = (uint16_t)(off + bl);
    }
}

static int run_enumeration(bus_t *b) {
    int rc;
    uint8_t partial[8] = {0};
    struct usb_device_descriptor dev = {0};
    uint8_t cfg9[9] = {0};
    uint8_t cfg_full[256] = {0};

    LOG("Device connected");
    LOG("speed=%s root.suspended=%d", b->root->is_fullspeed ? "FS" : "LS",
        b->root->suspended ? 1 : 0);

    log_line_at("before_bus_reset");
    LOG("BUS RESET start (hold 20 ms)");
    bus_close_all(b);
    bus_reset(b, 20);
    sleep_ms_pumped(5);
    LOG("BUS RESET end OK (suspended=%d)", b->root->suspended ? 1 : 0);
    log_line_at("after_bus_reset");

    if (!bus_open_ep0(b, 8)) {
        LOG("OPEN EP0(max=8) FAILED");
        return -1;
    }
    LOG("OPEN EP0(max=8) OK addr=%u (initial 8-byte GET_DESCRIPTOR is USB-legal)",
        b->dev->address);

    log_line_at("before_SETUP");
    LOG("GET_DESCRIPTOR(Device) len=8 ...");
    LOG("EP0 SETUP about to queue (bm=0x80 req=0x06 wValue=0x0100 wLen=8)");
    rc = ctrl_in(b, 0x80, 0x06, 0x0100, 0x0000, partial, 8);
    log_line_at("after_GET_DESC8");
    log_ep0_diag("GET_DESC8");
    if (rc != 0) {
        LOG("GET_DESCRIPTOR(Device,8) FAILED: %s (rc=%d)", xfer_err(rc), rc);
        LOG("  note: rc=-1 SEND_SETUP_FAILED; -2 TIMEOUT; -3 CONTROL_ERROR; -4 STALL");
        if (g_ep0_diag.setup_attempts && g_ep0_diag.setup_handshake != USB_PID_ACK) {
            LOG("  FAIL PHASE: SETUP (no ACK) — DATA-IN never started");
        } else if (g_ep0_diag.in_attempts) {
            LOG("  FAIL PHASE: DATA-IN or later (SETUP got ACK at least once)");
        } else if (!g_ep0_diag.send_setup_ok) {
            LOG("  FAIL PHASE: send_setup queue (EP0 missing/busy)");
        } else {
            LOG("  FAIL PHASE: unclear (see EP0 DIAG)");
        }
        return -2;
    }
    LOG("GET_DESCRIPTOR(Device,8) OK");
    LOG("  bMaxPacketSize0=%u", partial[7]);

    uint8_t mps0 = partial[7];
    if (mps0 != 8 && mps0 != 16 && mps0 != 32 && mps0 != 64) {
        LOG("WARN: unusual bMaxPacketSize0=%u — using 64", mps0);
        mps0 = 64;
    }

    LOG("BUS RESET (post-8) start");
    bus_close_all(b);
    bus_reset(b, 20);
    sleep_ms_pumped(5);
    if (!bus_open_ep0(b, mps0)) {
        LOG("OPEN EP0(max=%u) FAILED", mps0);
        return -1;
    }
    LOG("OPEN EP0(max=%u) OK", mps0);

    LOG("GET_DESCRIPTOR(Device) len=18 ...");
    rc = ctrl_in(b, 0x80, 0x06, 0x0100, 0x0000, (uint8_t *)&dev, sizeof(dev));
    if (rc != 0) {
        log_line_at("after_GET_DESC18_fail");
        log_ep0_diag("GET_DESC18");
        LOG("GET_DESCRIPTOR(Device,18) FAILED: %s (rc=%d)", xfer_err(rc), rc);
        return -3;
    }
    LOG("GET_DESCRIPTOR(Device,18) OK");
    dump_device_desc(&dev);

    LOG("SET_ADDRESS(%u) ...", USB_ADDR_NEW);
    rc = ctrl_out(b, 0x00, 0x05, USB_ADDR_NEW, 0x0000);
    if (rc != 0) {
        log_ep0_diag("SET_ADDRESS");
        LOG("SET_ADDRESS FAILED: %s (rc=%d)", xfer_err(rc), rc);
        return -4;
    }
    LOG("SET_ADDRESS OK (rc=0)");
    sleep_ms_pumped(2);

    pio_usb_host_close_device(0, 0);
    b->dev->address = USB_ADDR_NEW;
    b->dev->connected = true;
    if (!bus_open_ep0(b, mps0)) {
        LOG("OPEN EP0 after SET_ADDRESS FAILED");
        return -5;
    }

    memset(&dev, 0, sizeof(dev));
    LOG("GET_DESCRIPTOR(Device) @addr=%u ...", USB_ADDR_NEW);
    rc = ctrl_in(b, 0x80, 0x06, 0x0100, 0x0000, (uint8_t *)&dev, sizeof(dev));
    if (rc != 0) {
        log_ep0_diag("GET_DESC_NEWA");
        LOG("GET_DESCRIPTOR(Device) @new_addr FAILED: %s (rc=%d)", xfer_err(rc), rc);
        return -6;
    }
    LOG("GET_DESCRIPTOR(Device) @new_addr OK");
    dump_device_desc(&dev);

    LOG("GET_DESCRIPTOR(Configuration) len=9 ...");
    rc = ctrl_in(b, 0x80, 0x06, 0x0200, 0x0000, cfg9, 9);
    if (rc != 0) {
        log_ep0_diag("GET_CFG9");
        LOG("GET_DESCRIPTOR(Configuration,9) FAILED: %s (rc=%d)", xfer_err(rc), rc);
        LOG("ENUM RESULT: PARTIAL SUCCESS (device descriptor OK)");
        return 0;
    }
    LOG("GET_DESCRIPTOR(Configuration,9) OK");
    dump_config_prefix(cfg9, 9);

    uint16_t total = (uint16_t)(cfg9[2] | (cfg9[3] << 8));
    if (total < 9) total = 9;
    if (total > sizeof(cfg_full)) total = sizeof(cfg_full);

    LOG("GET_DESCRIPTOR(Configuration) len=%u ...", total);
    rc = ctrl_in(b, 0x80, 0x06, 0x0200, 0x0000, cfg_full, total);
    if (rc != 0) {
        log_ep0_diag("GET_CFGfull");
        LOG("GET_DESCRIPTOR(Configuration,full) FAILED: %s (rc=%d)", xfer_err(rc), rc);
        LOG("ENUM RESULT: PARTIAL SUCCESS (device OK)");
        return 0;
    }
    LOG("GET_DESCRIPTOR(Configuration,full) OK");
    dump_config_prefix(cfg_full, total);
    LOG("ENUM RESULT: SUCCESS");
    return 0;
}

static void print_banner(void) {
    LOG("HOST_ENUM_PROBE_001");
    LOG("host_enum_probe v%s", PICO_PROGRAM_VERSION_STRING);
#if PICO_RP2040
    LOG("MCU=RP2040");
#elif PICO_RP2350
    LOG("MCU=RP2350");
#else
    LOG("MCU=UNKNOWN");
#endif
    LOG("board=%s", BOARD_NAME);
    LOG("PICO_BOARD=%s", PICO_BOARD);
    LOG("compile DP_DEFAULT=GP%d (DM expect GP%d, pinout=DPDM)", PIO_USB_DP_PIN_DEFAULT,
        PIO_USB_DP_PIN_DEFAULT + 1);
    LOG("sysclk_hz=%lu", (unsigned long)clock_get_hz(clk_sys));
    LOG("scope=passive enumeration + EP0 diag ONLY");
}

static void print_runtime_pins(void) {
    if (!g_bus.root) {
        LOG("ERROR: root port NULL after bus_init");
        return;
    }
    LOG("runtime pin_dp=GP%u pin_dm=GP%u pinout=%s initialized=%d", g_bus.root->pin_dp,
        g_bus.root->pin_dm, g_bus.root->pinout == PIO_USB_PINOUT_DPDM ? "DPDM" : "DMDP",
        g_bus.root->initialized ? 1 : 0);

    int phys_dp = gpio_phys_level(g_bus.root->pin_dp);
    int phys_dm = gpio_phys_level(g_bus.root->pin_dm);
    port_pin_status_t ls = pio_usb_bus_get_line_state(g_bus.root);
    LOG("initial LINE: state=%s(%u) phys GP%u=%d GP%u=%d", line_name(ls), (unsigned)ls,
        g_bus.root->pin_dp, phys_dp, g_bus.root->pin_dm, phys_dm);

    g_last_line = (int)ls;
    g_last_phys_dp = phys_dp;
    g_last_phys_dm = phys_dm;
}

int main(void) {
    /* USB bitbang needs sysclk multiple of 12 MHz; set BEFORE stdio USB.
     * Match usbliter8/main.c (156 MHz on RP2350), not 150. */
#if PICO_RP2350
    set_sys_clock_khz(156000, true);
#elif PICO_RP2040
    set_sys_clock_khz(120000, true);
#else
#error unsupported MCU
#endif

    stdio_init_all();

    g_next_heartbeat = make_timeout_time_ms(HEARTBEAT_MS);
    g_next_host_frame = get_absolute_time();
    g_next_line_poll = get_absolute_time();

    for (int i = 0; i < 30; i++) {
        service_usb();
        if (stdio_usb_connected() || i == 29) {
            print_banner();
            break;
        }
        if ((i % 5) == 0) {
            print_banner();
        }
        sleep_ms(200);
    }

    LOG("pio_usb_host_init (skip_alarm_pool=1) ...");
    bus_init(&g_bus, true);
    LOG("pio_usb_host_init OK");
    print_runtime_pins();
    LOG("waiting for device... (need FS_IDLE or LS_IDLE on DP/DM)");

    g_was_connected = false;
    g_enumerated_this_attach = false;

    while (true) {
        pump();

        bool connected = g_bus.root && g_bus.root->connected;

        if (connected && !g_was_connected) {
            LOG("ATTACH detected (root.connected 0->1, speed=%s)",
                g_bus.root->is_fullspeed ? "FS" : "LS");
            g_enumerated_this_attach = false;
        }
        if (!connected && g_was_connected) {
            LOG("DETACH detected (root.connected 1->0)");
            g_enumerated_this_attach = false;
        }
        g_was_connected = connected;

        if (connected && !g_enumerated_this_attach) {
            sleep_ms_pumped(50);
            int rc = run_enumeration(&g_bus);
            LOG("enumeration finished rc=%d", rc);
            g_enumerated_this_attach = true;
        }

        sleep_us(200);
    }
}
