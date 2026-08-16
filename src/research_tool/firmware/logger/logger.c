#include "logger.h"
#include "config/config.h"
#include "timing/timing.h"
#include "console/console.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef struct {
    float t_ms;
    char msg[HRT_LOG_LINE_MAX];
} hrt_log_entry_t;

static hrt_log_entry_t s_entries[HRT_LOG_CAPACITY];
static uint32_t s_count;
static uint32_t s_head;

void hrt_log_init(void) {
    s_count = 0;
    s_head = 0;
    memset(s_entries, 0, sizeof(s_entries));
}

void hrt_log_event(const char *message) {
    uint32_t slot = s_head % HRT_LOG_CAPACITY;
    s_entries[slot].t_ms = hrt_timing_ms_f();
    snprintf(s_entries[slot].msg, HRT_LOG_LINE_MAX, "%s", message ? message : "");
    s_head++;
    if (s_count < HRT_LOG_CAPACITY)
        s_count++;

    char line[160];
    snprintf(line, sizeof(line), "%.3f ms\n%s\n\n", s_entries[slot].t_ms, s_entries[slot].msg);
    hrt_console_write(line);
}

void hrt_log_eventf(const char *fmt, ...) {
    char buf[HRT_LOG_LINE_MAX];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    hrt_log_event(buf);
}

uint32_t hrt_log_count(void) {
    return s_count;
}

void hrt_log_dump_text(void) {
    uint32_t start = (s_count < HRT_LOG_CAPACITY) ? 0 : (s_head - HRT_LOG_CAPACITY);
    for (uint32_t i = 0; i < s_count; i++) {
        uint32_t slot = (start + i) % HRT_LOG_CAPACITY;
        char line[160];
        snprintf(line, sizeof(line), "%.3f ms\t%s\n", s_entries[slot].t_ms, s_entries[slot].msg);
        hrt_console_write(line);
    }
}

void hrt_log_dump_json(uint32_t boot_id) {
    char line[192];
    snprintf(line, sizeof(line),
             "{\"boot_id\":%u,\"firmware\":\"%s\",\"events\":[\n",
             (unsigned)boot_id, HRT_FIRMWARE_VERSION_STRING);
    hrt_console_write(line);

    uint32_t start = (s_count < HRT_LOG_CAPACITY) ? 0 : (s_head - HRT_LOG_CAPACITY);
    for (uint32_t i = 0; i < s_count; i++) {
        uint32_t slot = (start + i) % HRT_LOG_CAPACITY;
        /* escape quotes in msg minimally */
        snprintf(line, sizeof(line),
                 "  {\"t_ms\":%.3f,\"msg\":\"%s\"}%s\n",
                 s_entries[slot].t_ms, s_entries[slot].msg,
                 (i + 1 < s_count) ? "," : "");
        hrt_console_write(line);
    }
    hrt_console_write("]}\n");
    snprintf(line, sizeof(line), "<!-- save as logs/boot_%04u.json -->\n", (unsigned)boot_id);
    hrt_console_write(line);
}
