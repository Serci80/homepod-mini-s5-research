/*
 * notification_observe_extended_probe.c
 * Observe multiple lockdown notifications for an extended window (default 60s).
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
    NULL
};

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

static void log_message(CFDictionaryRef dict, int idx) {
    printf("event_index\t%d\n", idx);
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

static int listen_loop(int fd, int timeout_ms, int *out_msgs) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    int msgs = 0;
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
        log_message(dict, msgs);
        if (dict) CFRelease(dict);
    }
    *out_msgs = msgs;
    return 0;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    int listen_sec = 60;
    if (argc >= 2 && argv[1][0]) strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3) listen_sec = atoi(argv[2]);
    if (listen_sec < 5) listen_sec = 5;
    if (listen_sec > 300) listen_sec = 300;

    printf("PROBE_START\tnotification_observe_extended_probe\n");
    printf("service\t%s\n", kService);
    printf("listen_timeout_sec\t%d\n", listen_sec);
    printf("observe_count\t%d\n", (int)(sizeof(kObserveNames) / sizeof(kObserveNames[0])) - 1);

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
        int msgs = 0;
        if (fd >= 0) listen_loop(fd, listen_sec * 1000, &msgs);
        printf("recv_messages\t%d\n", msgs);
    }

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
