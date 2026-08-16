#include "timing.h"
#include "pico/time.h"

static absolute_time_t s_t0;

void hrt_timing_init(void) {
    s_t0 = get_absolute_time();
}

uint64_t hrt_timing_us(void) {
    return absolute_time_diff_us(s_t0, get_absolute_time());
}

uint32_t hrt_timing_ms(void) {
    return (uint32_t)(hrt_timing_us() / 1000ull);
}

float hrt_timing_ms_f(void) {
    return (float)hrt_timing_us() / 1000.0f;
}
