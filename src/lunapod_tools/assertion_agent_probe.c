/*
 * assertion_agent_probe.c
 * Read-only assertion_agent probe — no successful assertion creation.
 * Sends incomplete CommandCreateAssertion to elicit error response only.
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
enum { kTimeoutMs = 10000 };

static const char *kService = "com.apple.mobile.assertion_agent";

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
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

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

static int recv_plist(int fd, int timeout_ms, CFDictionaryRef *out) {
    *out = NULL;
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) return 1;

    unsigned char hdr[4];
    if (recv(fd, hdr, 4, MSG_WAITALL) != 4) return 2;
    uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                   ((uint32_t)hdr[2] << 8) | hdr[3];
    if (len == 0 || len > 1024 * 1024) return -1;

    unsigned char *body = malloc(len);
    if (!body) return -1;
    ssize_t br = recv(fd, body, len, MSG_WAITALL);
    if (br < 0) { free(body); return -1; }

    CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br > 0 ? br : 0);
    free(body);
    if (!data) return -1;

    CFPropertyListRef plist = CFPropertyListCreateWithData(
        kCFAllocatorDefault, data, kCFPropertyListImmutable, NULL, NULL);
    CFRelease(data);
    if (!plist || CFGetTypeID(plist) != CFDictionaryGetTypeID()) {
        if (plist) CFRelease(plist);
        return -1;
    }
    *out = (CFDictionaryRef)plist;
    return 0;
}

static void log_dict(CFDictionaryRef dict) {
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    CFIndex n = CFDictionaryGetCount(dict);
    printf("response_key_count\t%ld\n", (long)n);
    const void **keys = calloc((size_t)n, sizeof(void *));
    const void **vals = calloc((size_t)n, sizeof(void *));
    if (!keys || !vals) {
        free(keys);
        free(vals);
        return;
    }
    CFDictionaryGetKeysAndValues(dict, keys, vals);
    for (CFIndex i = 0; i < n; i++) {
        char kb[128] = {0};
        if (CFGetTypeID(keys[i]) == CFStringGetTypeID())
            CFStringGetCString((CFStringRef)keys[i], kb, sizeof(kb), kCFStringEncodingUTF8);
        printf("response_key\t%s\n", kb[0] ? kb : "(non-string)");
        if (vals[i] && CFGetTypeID(vals[i]) == CFStringGetTypeID()) {
            char vb[256] = {0};
            CFStringGetCString((CFStringRef)vals[i], vb, sizeof(vb), kCFStringEncodingUTF8);
            printf("response_value\t%s\n", vb);
        }
    }
    free(keys);
    free(vals);
}

static size_t recv_idle(int fd, int timeout_ms) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    size_t total = 0;
    while (1) {
        gettimeofday(&now, NULL);
        long el = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (el >= timeout_ms) break;
        int rem = timeout_ms - (int)el;
        struct timeval tv = { rem / 1000, (rem % 1000) * 1000 };
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) continue;
        char buf[256];
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        total += (size_t)n;
    }
    return total;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tassertion_agent_probe\n");
    printf("service\t%s\n", kService);
    printf("mode\tincomplete_create_no_assertion_held\n");
    printf("note\tCommandCreateAssertion without required keys — expect error\n");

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
    if (src != 0 || !conn) {
        CFRelease(svc);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        return 7;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("socket_fd\t%d\n", fd);
    size_t idle = fd >= 0 ? recv_idle(fd, 500) : 0;
    printf("idle_recv_500ms_bytes\t%zu\n", idle);

    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("CommandCreateAssertion"));
    CFDictionarySetValue(req, CFSTR("AssertionNameKey"), CFSTR("LunaPodReadOnlyProbe"));
    /* Intentionally omit AssertionTypeKey / timeout — should not create assertion */

    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    if (send_rc == 0 && fd >= 0) {
        CFDictionaryRef resp = NULL;
        int rr = recv_plist(fd, kTimeoutMs, &resp);
        printf("receive_socket_rc\t%d\n", rr);
        log_dict(resp);
        if (resp) CFRelease(resp);
    }

    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
