#pragma once

typedef enum {
    HRT_ST_UNKNOWN = 0,
    HRT_ST_ATTACHED,
    HRT_ST_ENUMERATED,
    HRT_ST_CONFIGURED,
    HRT_ST_READY,
    HRT_ST_DISCONNECTED,
} hrt_bus_state_t;

typedef void (*hrt_bus_state_cb_t)(hrt_bus_state_t from, hrt_bus_state_t to);

void hrt_sm_init(hrt_bus_state_cb_t cb);
hrt_bus_state_t hrt_sm_get(void);
void hrt_sm_set(hrt_bus_state_t next);
const char *hrt_sm_name(hrt_bus_state_t s);
