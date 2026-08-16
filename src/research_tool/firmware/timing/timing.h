#pragma once
#include <stdint.h>

void hrt_timing_init(void);
uint32_t hrt_timing_ms(void);
uint64_t hrt_timing_us(void);
float hrt_timing_ms_f(void); /* fractional ms for logs */
