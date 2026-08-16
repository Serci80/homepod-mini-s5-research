#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t addr;
    uint16_t vid;
    uint16_t pid;
    uint8_t device_class;
    uint8_t device_subclass;
    uint8_t device_protocol;
    uint8_t bNumConfigurations;
    uint8_t bConfigurationValue;
    uint8_t iface_num;
    uint8_t iface_class;
    uint8_t iface_subclass;
    uint8_t iface_protocol;
    char manufacturer[64];
    char product[64];
    char serial[64];
} hrt_device_info_t;

typedef void (*hrt_host_attach_cb_t)(const hrt_device_info_t *info);
typedef void (*hrt_host_detach_cb_t)(uint8_t addr);

bool hrt_host_init(hrt_host_attach_cb_t on_attach, hrt_host_detach_cb_t on_detach);
void hrt_host_task(void);
bool hrt_host_ready(void);
