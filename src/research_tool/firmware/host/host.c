#include "host/host.h"
#include "config/config.h"
#include "logger/logger.h"
#include "state_machine/state_machine.h"

#include <string.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "pio_usb.h"
#include "tusb.h"

typedef enum {
    EVT_HOST_READY = 1,
    EVT_ATTACH,
    EVT_DETACH,
} hrt_evt_type_t;

typedef struct {
    hrt_evt_type_t type;
    hrt_device_info_t info;
} hrt_evt_t;

static queue_t s_evt_q;
static hrt_host_attach_cb_t s_on_attach;
static hrt_host_detach_cb_t s_on_detach;
static volatile bool s_ready;

static void push_evt(const hrt_evt_t *e) {
    queue_try_add(&s_evt_q, e);
}

static void fill_string(uint8_t daddr, uint8_t idx, char *out, size_t n) {
    out[0] = '\0';
    if (!idx || n < 2)
        return;
    uint16_t buf[32];
    if (tuh_descriptor_get_string_sync(daddr, idx, 0x0409, buf, sizeof(buf)) != XFER_RESULT_SUCCESS)
        return;
    uint8_t len = (uint8_t)((buf[0] & 0xff) / 2);
    if (len > 0)
        len--;
    size_t o = 0;
    for (uint8_t i = 0; i < len && o + 1 < n; i++) {
        uint16_t c = buf[1 + i];
        out[o++] = (c < 128) ? (char)c : '?';
    }
    out[o] = '\0';
}

/* Walk configuration descriptor for first interface + config value. */
static void fill_config_iface(uint8_t daddr, hrt_device_info_t *info) {
    uint8_t cfg[CFG_TUH_ENUMERATION_BUFSIZE];
    if (tuh_descriptor_get_configuration_sync(daddr, 0, cfg, sizeof(cfg)) != XFER_RESULT_SUCCESS)
        return;

    tusb_desc_configuration_t const *cdesc = (tusb_desc_configuration_t const *)cfg;
    info->bConfigurationValue = cdesc->bConfigurationValue;

    uint16_t total = tu_le16toh(cdesc->wTotalLength);
    if (total > sizeof(cfg))
        total = sizeof(cfg);

    uint16_t off = cdesc->bLength;
    while (off + 2 <= total) {
        uint8_t len = cfg[off];
        uint8_t typ = cfg[off + 1];
        if (len < 2)
            break;
        if (typ == TUSB_DESC_INTERFACE && len >= sizeof(tusb_desc_interface_t)) {
            tusb_desc_interface_t const *idesc = (tusb_desc_interface_t const *)(cfg + off);
            info->iface_num = idesc->bInterfaceNumber;
            info->iface_class = idesc->bInterfaceClass;
            info->iface_subclass = idesc->bInterfaceSubClass;
            info->iface_protocol = idesc->bInterfaceProtocol;
            break;
        }
        off = (uint16_t)(off + len);
    }
}

static void core1_host_main(void) {
    sleep_ms(10);
    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = USB_DP_PIN;
    tuh_configure(BOARD_TUH_RHPORT, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    tuh_init(BOARD_TUH_RHPORT);
    s_ready = true;
    hrt_evt_t e = {.type = EVT_HOST_READY};
    push_evt(&e);

    while (true) {
        tuh_task();
    }
}

bool hrt_host_init(hrt_host_attach_cb_t on_attach, hrt_host_detach_cb_t on_detach) {
    s_on_attach = on_attach;
    s_on_detach = on_detach;
    s_ready = false;
    queue_init(&s_evt_q, sizeof(hrt_evt_t), 16);

    multicore_reset_core1();
    multicore_launch_core1(core1_host_main);
    return true;
}

void hrt_host_task(void) {
    hrt_evt_t e;
    while (queue_try_remove(&s_evt_q, &e)) {
        if (e.type == EVT_HOST_READY) {
            hrt_log_event("USB Host Ready");
            hrt_log_eventf("PIO-USB DP=GPIO%u DM=GPIO%u",
                           (unsigned)USB_DP_PIN, (unsigned)USB_DM_PIN);
        } else if (e.type == EVT_ATTACH) {
            hrt_sm_set(HRT_ST_ATTACHED);
            hrt_log_event("Device Attached");
            hrt_log_eventf("VID 0x%04X", e.info.vid);
            hrt_log_eventf("PID 0x%04X", e.info.pid);
            hrt_sm_set(HRT_ST_ENUMERATED);
            hrt_log_event("Configuration");
            hrt_log_eventf("Class 0x%02X configs=%u", e.info.device_class, e.info.bNumConfigurations);
            hrt_log_eventf("ConfigValue %u Interface %u Class 0x%02X",
                           e.info.bConfigurationValue, e.info.iface_num, e.info.iface_class);
            hrt_sm_set(HRT_ST_CONFIGURED);
            hrt_sm_set(HRT_ST_READY);
            hrt_log_event("Ready");
            if (s_on_attach)
                s_on_attach(&e.info);
        } else if (e.type == EVT_DETACH) {
            hrt_log_event("Device Detached");
            hrt_sm_set(HRT_ST_DISCONNECTED);
            if (s_on_detach)
                s_on_detach(e.info.addr);
            hrt_sm_set(HRT_ST_UNKNOWN);
        }
    }
}

bool hrt_host_ready(void) {
    return s_ready;
}

void tuh_mount_cb(uint8_t daddr) {
    tusb_desc_device_t desc;
    hrt_evt_t e;
    memset(&e, 0, sizeof(e));
    e.type = EVT_ATTACH;
    e.info.addr = daddr;

    if (tuh_descriptor_get_device_sync(daddr, &desc, sizeof(desc)) == XFER_RESULT_SUCCESS) {
        e.info.vid = desc.idVendor;
        e.info.pid = desc.idProduct;
        e.info.device_class = desc.bDeviceClass;
        e.info.device_subclass = desc.bDeviceSubClass;
        e.info.device_protocol = desc.bDeviceProtocol;
        e.info.bNumConfigurations = desc.bNumConfigurations;
        fill_string(daddr, desc.iManufacturer, e.info.manufacturer, sizeof(e.info.manufacturer));
        fill_string(daddr, desc.iProduct, e.info.product, sizeof(e.info.product));
        fill_string(daddr, desc.iSerialNumber, e.info.serial, sizeof(e.info.serial));
        fill_config_iface(daddr, &e.info);
    }
    push_evt(&e);
}

void tuh_umount_cb(uint8_t daddr) {
    hrt_evt_t e;
    memset(&e, 0, sizeof(e));
    e.type = EVT_DETACH;
    e.info.addr = daddr;
    push_evt(&e);
}
