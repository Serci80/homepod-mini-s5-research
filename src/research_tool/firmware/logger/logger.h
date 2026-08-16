#pragma once
#include <stdint.h>
#include <stdbool.h>

void hrt_log_init(void);
void hrt_log_event(const char *message);
void hrt_log_eventf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void hrt_log_dump_text(void);
void hrt_log_dump_json(uint32_t boot_id);
uint32_t hrt_log_count(void);
