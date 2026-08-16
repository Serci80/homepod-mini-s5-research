/*
 * notification_multi_observe.c
 * Scenario-based notification observation — register many names, listen, log events.
 * Usage: notification_multi_observe [udid] [scenario] [listen_sec]
 * Scenarios defined in tools/notification_catalog.txt
 */
#include <CoreFoundation/CoreFoundation.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

enum { kPlistXml = 100 };

typedef struct am_device *AMDeviceRef;
typedef struct am_device_notification *AMDeviceNotificationRef;
enum { ADNCI_MSG_CONNECTED = 1 };

typedef struct {
    AMDeviceRef device;
    unsigned int msg;
    unsigned int unused[3];
} AMDeviceNotificationInfo;

typedef void (*AMDeviceNotificationCallback)(AMDeviceNotificationInfo *info, void *context);

extern int AMDeviceNotificationSubscribeWithOptions(
    AMDeviceNotificationCallback cb, unsigned int u0, unsigned int u1,
    void *ctx, AMDeviceNotificationRef *out, CFDictionaryRef options) __attribute__((weak_import));
extern int AMDeviceNotificationUnsubscribe(AMDeviceNotificationRef n) __attribute__((weak_import));
extern int AMDeviceConnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceSecureStartService(AMDeviceRef d, CFStringRef service, CFDictionaryRef options, void **conn_out) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

static const char *kService = "com.apple.mobile.insecure_notification_proxy";
static const char *kObserveNames[] = {
    "com.apple.mobile.lockdown.host_attached",
    "com.apple.mobile.lockdown.host_detached",
    "com.apple.mobile.lockdown.device_name_changed",
    "com.apple.mobile.lockdown.developer_mode_status",
    "com.apple.mobile.lockdown.pair",
    "com.apple.mobile.application_installed",
    "com.apple.mobile.application_uninstalled",
    "com.apple.mobile.lockdown.sync_cancelled",
    "com.apple.mobile.lockdown.sync_finished_requesting_full_sync",
    "com.apple.mobile.lockdown.sync_lock_request",
    "com.apple.mobile.lockdown.wireless_sync_failed",
    "com.apple.mobile.lockdown.backup_did_finish",
    "com.apple.mobile.lockdown.activation_state",
    "com.apple.mobile.data_sync.sync_did_start",
    "com.apple.mobile.data_sync.sync_did_finish",
    NULL
};

static int load_scenario(const char *path, const char *scenario, int *listen_sec, char *instruction, size_t instr_len) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char id[64] = {0}, instr[384] = {0};
        int sec = 60;
        if (sscanf(line, "%63s\t%d\t%[^\n]", id, &sec, instr) < 2) continue;
        if (strcmp(id, scenario) != 0) continue;
        if (listen_sec) *listen_sec = sec;
        if (instruction && instr_len) {
            strncpy(instruction, instr, instr_len - 1);
            instruction[instr_len - 1] = '\0';
        }
        fclose(f);
        return 0;
    }
    fclose(f);
    return -1;
}

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

static void on_device(AMDeviceNotificationInfo *info, void *ctxp) {
    Ctx *ctx = (Ctx *)ctxp;
    if (!info || !info->device || info->msg != ADNCI_MSG_CONNECTED) return;
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(info->device);
    char udid[128] = {0};
    if (idRef) {
        CFStringGetCString(idRef, udid, sizeof(udid), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }
    if (ctx->target_udid[0] && strcmp(udid, ctx->target_udid) != 0) return;
    if (ctx->matched) return;
    if (AMDeviceRetain) AMDeviceRetain(info->device);
    ctx->matched = info->device;
    ctx->done = true;
}

static int send_observe(void *conn, const char *name) {
    CFStringRef n = CFStringCreateWithCString(kCFAllocatorDefault, name, kCFStringEncodingUTF8);
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("ObserveNotification"));
    CFDictionarySetValue(req, CFSTR("Name"), n);
    int rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    CFRelease(req);
    CFRelease(n);
    return rc;
}

static void log_message(CFDictionaryRef dict, int idx, const struct timeval *start) {
    struct timeval now;
    gettimeofday(&now, NULL);
    long elapsed_ms = (now.tv_sec - start->tv_sec) * 1000L + (now.tv_usec - start->tv_usec) / 1000L;
    char ts[32];
    struct tm tm;
    gmtime_r(&now.tv_sec, &tm);
    strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &tm);

    printf("event_index\t%d\n", idx);
    printf("event_timestamp\t%s\n", ts);
    printf("event_elapsed_ms\t%ld\n", elapsed_ms);
    if (!dict) {
        printf("event_dict\tnull\n");
        return;
    }
    CFTypeRef cmd = CFDictionaryGetValue(dict, CFSTR("Command"));
    CFTypeRef name = CFDictionaryGetValue(dict, CFSTR("Name"));
    if (cmd && CFGetTypeID(cmd) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)cmd, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("event_Command\t%s\n", buf);
    }
    if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
        char buf[128] = {0};
        CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("event_Name\t%s\n", buf);
    }
}

static int listen_loop(int fd, int timeout_ms, int *out_msgs, char observed[][128], int obs_cap) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    int msgs = 0;
    int obs_count = 0;
    while (1) {
        gettimeofday(&now, NULL);
        long elapsed = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (elapsed >= timeout_ms) break;
        int remain = timeout_ms - (int)elapsed;
        struct timeval tv = { remain / 1000, (remain % 1000) * 1000 };
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) continue;

        unsigned char hdr[4];
        if (recv(fd, hdr, 4, MSG_WAITALL) != 4) break;
        uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                       ((uint32_t)hdr[2] << 8) | hdr[3];
        if (len == 0 || len > 1024 * 1024) break;
        unsigned char *body = malloc(len);
        if (!body) break;
        ssize_t br = recv(fd, body, len, MSG_WAITALL);
        CFDictionaryRef dict = NULL;
        if (br > 0) {
            CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br);
            if (data) {
                CFPropertyListRef plist = CFPropertyListCreateWithData(
                    kCFAllocatorDefault, data, kCFPropertyListImmutable, NULL, NULL);
                if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID())
                    dict = (CFDictionaryRef)plist;
                else if (plist)
                    CFRelease(plist);
                CFRelease(data);
            }
        }
        free(body);
        msgs++;
        log_message(dict, msgs, &start);
        if (dict) {
            CFTypeRef name = CFDictionaryGetValue(dict, CFSTR("Name"));
            if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
                char buf[128] = {0};
                CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8);
                bool dup = false;
                for (int i = 0; i < obs_count; i++) {
                    if (strcmp(observed[i], buf) == 0) { dup = true; break; }
                }
                if (!dup && obs_count < obs_cap) {
                    strncpy(observed[obs_count++], buf, 127);
                }
            }
            CFRelease(dict);
        }
    }
    *out_msgs = msgs;
    return obs_count;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    const char *scenario = "baseline";
    int listen_sec = 60;
    char instruction[384] = "Keine Aktion — Kontrolllauf";
    char default_catalog[512];
    const char *root = getenv("LUNAPOD_ROOT");
    if (!root || !root[0]) root = ".";
    snprintf(default_catalog, sizeof(default_catalog), "%s/tools/notification_catalog.txt", root);
    const char *catalog = default_catalog;

    int argi = 1;
    if (argc >= 2 && strchr(argv[1], '-') && strlen(argv[1]) > 20) {
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
        argi = 2;
    }
    if (argc > argi && argv[argi][0]) scenario = argv[argi++];
    if (argc > argi && argv[argi][0]) listen_sec = atoi(argv[argi++]);
    if (argc > argi && argv[argi][0]) catalog = argv[argi++];

    if (load_scenario(catalog, scenario, &listen_sec, instruction, sizeof(instruction)) != 0) {
        if (argc <= argi) listen_sec = 60;
    }
    if (listen_sec < 5) listen_sec = 5;
    if (listen_sec > 600) listen_sec = 600;

    printf("PROBE_START\tnotification_multi_observe\n");
    printf("service\t%s\n", kService);
    printf("scenario\t%s\n", scenario);
    printf("scenario_instruction\t%s\n", instruction);
    printf("listen_timeout_sec\t%d\n", listen_sec);
    printf("observe_count\t%d\n", (int)(sizeof(kObserveNames) / sizeof(kObserveNames[0])) - 1);
    printf("ACTION_REQUIRED\t%s\n", instruction);
    fflush(stdout);

    CFMutableDictionaryRef subopts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, subopts);
    CFRelease(subopts);
    if (sub != 0) return 3;
    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) { printf("FATAL\tno_device\n"); return 4; }

    if (AMDeviceConnect(ctx.matched) != 0) return 5;
    if (AMDeviceStartSession(ctx.matched) != 0) {
        AMDeviceDisconnect(ctx.matched);
        return 6;
    }

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(ctx.matched, svc, NULL, &conn);
    printf("SecureStart_rc\t%d\n", src);
    int fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("socket_fd\t%d\n", fd);

    if (src == 0 && conn) {
        for (int i = 0; kObserveNames[i]; i++) {
            int orc = send_observe(conn, kObserveNames[i]);
            printf("observe_send\t%s\trc=%d\n", kObserveNames[i], orc);
        }
        char observed[32][128];
        memset(observed, 0, sizeof(observed));
        int msgs = 0;
        int obs_count = 0;
        if (fd >= 0) obs_count = listen_loop(fd, listen_sec * 1000, &msgs, observed, 32);
        printf("recv_messages\t%d\n", msgs);
        printf("SUMMARY_observed_count\t%d\n", obs_count);
        for (int i = 0; i < obs_count; i++)
            printf("SUMMARY_observed\t%s\n", observed[i]);
        for (int i = 0; kObserveNames[i]; i++) {
            bool seen = false;
            for (int j = 0; j < obs_count; j++) {
                if (strcmp(kObserveNames[i], observed[j]) == 0) { seen = true; break; }
            }
            if (!seen)
                printf("SUMMARY_not_observed\t%s\n", kObserveNames[i]);
        }
    }

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
