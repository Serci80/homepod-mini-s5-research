#pragma once
#include "host/host.h"

void hrt_apple_on_device(const hrt_device_info_t *info);
const char *hrt_apple_state_name(uint16_t vid, uint16_t pid);
