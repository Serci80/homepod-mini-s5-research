/*
 * notification_trigger_test.c
 *
 * Single live test: observe one locally documented notification while user
 * performs one defined action (Home app rename -> device_name_changed).
 *
 * Source for observe name:
 *   AMPDevicesAgent strings — com.apple.mobile.lockdown.device_name_changed
 *   /System/Library/PrivateFrameworks/AMPDevices.framework/Versions/A/Support/AMPDevicesAgent
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>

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
extern int AMDSecureObserveNotification(void *conn, CFStringRef name) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

enum { kListenSec = 20 };

static const char *kBaseService = "com.apple.mobile.insecure_notification_proxy";
static const char *kObserveName = "com.apple.mobile.lockdown.device_name_changed";
static const char *kObserveSource = "AMPDevicesAgent_strings";
static const char *kKeyCommand = "Command";
static const char *kKeyName = "Name";
static const char *kCmdRelay = "RelayNotification";
static const char *kUserAction =
    "Home-App: HomePod-Einstellungen oeffnen, Namen einmal aendern (z.B. ein Zeichen anhaengen), speichern.";

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

static void on_device(AMDeviceNotificationInfo *info, void *context) {
    Ctx *ctx = (Ctx *)context;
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
    fprintf(stderr, "MATCH\n");
}

static void print_ts(const char *label) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm tm;
    localtime_r(&tv.tv_sec, &tm);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tm);
    printf("%s\t%s.%03ld\n", label, buf, (long)(tv.tv_usec / 1000));
}

static void log_dict_keys(CFDictionaryRef dict, int msg_index) {
    if (!dict) return;
    CFIndex n = CFDictionaryGetCount(dict);
    printf("event_%d_dict_keys_count\t%ld\n", msg_index, (long)n);
    const void **keys = calloc((size_t)n, sizeof(void *));
    if (!keys) return;
    CFDictionaryGetKeysAndValues(dict, keys, NULL);
    for (CFIndex i = 0; i < n; i++) {
        char kbuf[64] = {0};
        if (CFGetTypeID(keys[i]) == CFStringGetTypeID()) {
            CFStringGetCString((CFStringRef)keys[i], kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
            printf("event_%d_key\t%s\n", msg_index, kbuf);
        }
    }
    free(keys);

    CFStringRef kCmd = CFStringCreateWithCString(kCFAllocatorDefault, kKeyCommand, kCFStringEncodingUTF8);
    CFStringRef kName = CFStringCreateWithCString(kCFAllocatorDefault, kKeyName, kCFStringEncodingUTF8);
    CFTypeRef cmd = CFDictionaryGetValue(dict, kCmd);
    CFTypeRef name = CFDictionaryGetValue(dict, kName);
    if (cmd && CFGetTypeID(cmd) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)cmd, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("event_%d_Command\t%s\n", msg_index, buf);
    }
    if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
        char buf[128] = {0};
        CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8);
        if (strcmp(buf, kObserveName) == 0)
            printf("event_%d_Name\tmatches_observe_target\n", msg_index);
        else
            printf("event_%d_Name\tdifferent_event\n", msg_index);
    }
    if (kCmd) CFRelease(kCmd);
    if (kName) CFRelease(kName);
}

static int listen_relay(int fd, int timeout_ms, size_t *out_bytes, int *out_msgs) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    size_t total = 0;
    int msgs = 0;

    print_ts("listen_start");
    printf("user_action\t%s\n", kUserAction);

    while (1) {
        gettimeofday(&now, NULL);
        long elapsed_ms = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (elapsed_ms >= timeout_ms) break;

        int remain = timeout_ms - (int)elapsed_ms;
        struct timeval tv = { remain / 1000, (remain % 1000) * 1000 };
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (sel <= 0) continue;

        unsigned char hdr[4];
        ssize_t hr = recv(fd, hdr, 4, MSG_WAITALL);
        if (hr <= 0) break;
        if (hr < 4) break;

        uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                       ((uint32_t)hdr[2] << 8) | (uint32_t)hdr[3];
        total += 4;
        msgs++;
        print_ts("event_received");
        printf("event_%d_len_prefix\t%u\n", msgs, len);
        printf("event_%d_wire_bytes_so_far\t%zu\n", msgs, total);

        if (len == 0 || len > 1024 * 1024) break;

        unsigned char *body = malloc(len);
        if (!body) break;
        ssize_t br = recv(fd, body, len, MSG_WAITALL);
        if (br > 0) total += (size_t)br;
        printf("event_%d_body_bytes\t%zd\n", msgs, br);
        printf("event_%d_total_wire_bytes\t%zu\n", msgs, total + (size_t)(br > 0 ? br : 0));

        if (br >= 8 && memcmp(body, "bplist00", 8) == 0)
            printf("event_%d_body_type\tbinary_plist\n", msgs);
        else if (br >= 5 && memcmp(body, "<?xml", 5) == 0)
            printf("event_%d_body_type\txml_plist\n", msgs);
        else
            printf("event_%d_body_type\tother\n", msgs);

        CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br > 0 ? br : 0);
        free(body);
        if (data) {
            CFErrorRef err = NULL;
            CFPropertyListRef plist = CFPropertyListCreateWithData(kCFAllocatorDefault, data,
                kCFPropertyListImmutable, NULL, &err);
            if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID())
                log_dict_keys((CFDictionaryRef)plist, msgs);
            else
                printf("event_%d_parse\tfailed\n", msgs);
            if (err) CFRelease(err);
            if (plist) CFRelease(plist);
            CFRelease(data);
        }
    }

    print_ts("listen_end");
    *out_bytes = total;
    *out_msgs = msgs;
    return 0;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tnotification_trigger_test\n");
    printf("base_service_name\t%s\n", kBaseService);
    printf("observe_notification_name\t%s\n", kObserveName);
    printf("observe_name_source\t%s\n", kObserveSource);
    printf("listen_timeout_sec\t%d\n", kListenSec);

    if (!AMDeviceSecureStartService || !AMDSecureObserveNotification) {
        printf("FATAL\trequired_symbols_missing\n");
        return 2;
    }

    CFMutableDictionaryRef subopts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, subopts);
    CFRelease(subopts);
    printf("SUBSCRIBE\t%d\n", sub);
    if (sub != 0) return 3;

    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) {
        printf("FATAL\tno_device\n");
        return 4;
    }

    int rc = AMDeviceConnect(ctx.matched);
    printf("AMDeviceConnect\t%d\n", rc);
    if (rc != 0) {
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 5;
    }
    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 6;
    }

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kBaseService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(ctx.matched, svc, NULL, &conn);
    printf("AMDeviceSecureStartService\t%d\n", src);
    if (src != 0 || !conn) {
        CFRelease(svc);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return src != 0 ? src : 11;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("fd\t%d\n", fd);

    CFStringRef n = CFStringCreateWithCString(kCFAllocatorDefault, kObserveName, kCFStringEncodingUTF8);
    int send_rc = AMDSecureObserveNotification(conn, n);
    CFRelease(n);
    printf("observe_send_rc\t%d\n", send_rc);
    print_ts("observe_sent");

    size_t recv_total = 0;
    int recv_msgs = 0;
    if (send_rc == 0 && fd >= 0)
        listen_relay(fd, kListenSec * 1000, &recv_total, &recv_msgs);

    printf("recv_total_bytes\t%zu\n", recv_total);
    printf("recv_messages\t%d\n", recv_msgs);

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=%d\n", send_rc == 0 ? 0 : 12);
    return send_rc == 0 ? 0 : 12;
}
