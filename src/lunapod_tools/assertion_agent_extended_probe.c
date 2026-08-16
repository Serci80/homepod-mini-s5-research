/*
 * assertion_agent_extended_probe.c
 * Probe assertion_agent protocol: invalid command, create/remove with known keys.
 */
#include <CoreFoundation/CoreFoundation.h>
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

static const char *kAssertionTypes[] = {
    "AMDPowerAssertionTypeWirelessSync",
    "PreventUserIdleSystemSleep",
    "PreventUserIdleDisplaySleep",
    "NoIdleSleep",
    NULL
};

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
        } else if (vals[i] && CFGetTypeID(vals[i]) == CFNumberGetTypeID()) {
            long long v = 0;
            CFNumberGetValue((CFNumberRef)vals[i], kCFNumberLongLongType, &v);
            printf("response_number\t%lld\n", v);
        }
    }
    free(keys);
    free(vals);
}

static void run_exchange(AMDeviceRef dev, const char *label, CFDictionaryRef req) {
    printf("QUERY_BEGIN\t%s\n", label);
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    printf("SecureStart_rc\t%d\n", src);
    int fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    if (src != 0 || !conn) {
        CFRelease(svc);
        printf("QUERY_END\t%s\n", label);
        return;
    }
    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    if (send_rc == 0 && fd >= 0) {
        CFDictionaryRef resp = NULL;
        int rr = recv_plist(fd, kTimeoutMs, &resp);
        printf("receive_socket_rc\t%d\n", rr);
        log_dict(resp);
        if (resp) CFRelease(resp);
    }
    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    printf("QUERY_END\t%s\n", label);
}

static CFMutableDictionaryRef make_create(const char *type, double timeout) {
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("CommandKey"), CFSTR("CommandCreateAssertion"));
    CFDictionarySetValue(req, CFSTR("AssertionNameKey"), CFSTR("LunaPodProbe"));
    CFDictionarySetValue(req, CFSTR("AssertionDetailKey"), CFSTR("read_only_probe"));
    CFStringRef t = CFStringCreateWithCString(kCFAllocatorDefault, type, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("AssertionTypeKey"), t);
    CFRelease(t);
    double to = timeout;
    CFNumberRef num = CFNumberCreate(kCFAllocatorDefault, kCFNumberDoubleType, &to);
    CFDictionarySetValue(req, CFSTR("AssertionTimeoutKey"), num);
    CFRelease(num);
    return req;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tassertion_agent_extended_probe\n");
    printf("service\t%s\n", kService);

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

    CFMutableDictionaryRef bad = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(bad, CFSTR("CommandKey"), CFSTR("CommandListAssertions"));
    run_exchange(ctx.matched, "ListAssertions", bad);
    CFRelease(bad);

    CFMutableDictionaryRef req0 = make_create("AMDPowerAssertionTypeWirelessSync", 2.0);
    run_exchange(ctx.matched, "CreateAssertion_WirelessSync", req0);
    CFRelease(req0);

    CFMutableDictionaryRef rem = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(rem, CFSTR("CommandKey"), CFSTR("CommandRemoveAssertion"));
    CFDictionarySetValue(rem, CFSTR("AssertionNameKey"), CFSTR("LunaPodProbe"));
    run_exchange(ctx.matched, "RemoveAssertion", rem);
    CFRelease(rem);

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
