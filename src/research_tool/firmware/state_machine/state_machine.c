#include "state_machine.h"

static hrt_bus_state_t s_state = HRT_ST_UNKNOWN;
static hrt_bus_state_cb_t s_cb;

void hrt_sm_init(hrt_bus_state_cb_t cb) {
    s_cb = cb;
    s_state = HRT_ST_UNKNOWN;
}

hrt_bus_state_t hrt_sm_get(void) {
    return s_state;
}

void hrt_sm_set(hrt_bus_state_t next) {
    if (next == s_state)
        return;
    hrt_bus_state_t from = s_state;
    s_state = next;
    if (s_cb)
        s_cb(from, next);
}

const char *hrt_sm_name(hrt_bus_state_t s) {
    switch (s) {
    case HRT_ST_ATTACHED:     return "ATTACHED";
    case HRT_ST_ENUMERATED:   return "ENUMERATED";
    case HRT_ST_CONFIGURED:   return "CONFIGURED";
    case HRT_ST_READY:        return "READY";
    case HRT_ST_DISCONNECTED: return "DISCONNECTED";
    default:                  return "UNKNOWN";
    }
}
