/*
 * installation_proxy_browse_probe.c
 * Read-only installation_proxy Browse — no install/uninstall.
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
enum { kTimeoutMs = 15000 };

static const char *kService = "com.apple.mobile.installation_proxy";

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
    if (len == 0 || len > 4 * 1024 * 1024) return -1;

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

static void log_status_dict(CFDictionaryRef dict, int page) {
    printf("response_page\t%d\n", page);
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    CFTypeRef st = CFDictionaryGetValue(dict, CFSTR("Status"));
    if (st && CFGetTypeID(st) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)st, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("response_Status\t%s\n", buf);
    }
    CFTypeRef amt = CFDictionaryGetValue(dict, CFSTR("CurrentAmount"));
    if (amt && CFGetTypeID(amt) == CFNumberGetTypeID()) {
        long long v = 0;
        CFNumberGetValue((CFNumberRef)amt, kCFNumberLongLongType, &v);
        printf("response_CurrentAmount\t%lld\n", v);
    }
    CFTypeRef list = CFDictionaryGetValue(dict, CFSTR("CurrentList"));
    if (list && CFGetTypeID(list) == CFArrayGetTypeID()) {
        CFIndex n = CFArrayGetCount((CFArrayRef)list);
        printf("response_CurrentList_count\t%ld\n", (long)n);
        for (CFIndex i = 0; i < n && i < 5; i++) {
            CFTypeRef item = CFArrayGetValueAtIndex((CFArrayRef)list, i);
            if (item && CFGetTypeID(item) == CFDictionaryGetTypeID()) {
                CFTypeRef bid = CFDictionaryGetValue((CFDictionaryRef)item, CFSTR("CFBundleIdentifier"));
                if (bid && CFGetTypeID(bid) == CFStringGetTypeID()) {
                    char bb[128] = {0};
                    CFStringGetCString((CFStringRef)bid, bb, sizeof(bb), kCFStringEncodingUTF8);
                    printf("response_app_bundle_id\t%s\n", bb);
                }
            }
        }
        if (n > 5) printf("response_app_bundle_id_truncated\tyes\n");
    }
    CFTypeRef err = CFDictionaryGetValue(dict, CFSTR("Error"));
    if (err && CFGetTypeID(err) == CFStringGetTypeID()) {
        char eb[256] = {0};
        CFStringGetCString((CFStringRef)err, eb, sizeof(eb), kCFStringEncodingUTF8);
        printf("response_Error\t%s\n", eb);
    }
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tinstallation_proxy_browse_probe\n");
    printf("service\t%s\n", kService);
    printf("command\tBrowse\n");
    printf("client_options\tApplicationType=Any\n");

    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, opts);
    CFRelease(opts);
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
    printf("AMDeviceSecureStartService\t%d\n", src);
    if (src != 0 || !conn) {
        CFRelease(svc);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        return 7;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("socket_fd\t%d\n", fd);

    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Browse"));
    CFMutableDictionaryRef client_opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(client_opts, CFSTR("ApplicationType"), CFSTR("Any"));
    CFDictionarySetValue(req, CFSTR("ClientOptions"), client_opts);
    CFRelease(client_opts);

    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    int total_apps = 0;
    int pages = 0;
    if (send_rc == 0 && fd >= 0) {
        for (int i = 0; i < 20; i++) {
            CFDictionaryRef resp = NULL;
            int rr = recv_plist(fd, kTimeoutMs, &resp);
            printf("receive_socket_rc\t%d\n", rr);
            if (rr != 0) break;
            pages++;
            log_status_dict(resp, pages);
            const char *status = NULL;
            char stbuf[64] = {0};
            if (resp) {
                CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
                if (st && CFGetTypeID(st) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)st, stbuf, sizeof(stbuf), kCFStringEncodingUTF8);
                status = stbuf;
                CFTypeRef list = CFDictionaryGetValue(resp, CFSTR("CurrentList"));
                if (list && CFGetTypeID(list) == CFArrayGetTypeID())
                    total_apps += (int)CFArrayGetCount((CFArrayRef)list);
            }
            if (resp) CFRelease(resp);
            if (status && strcmp(status, "Complete") == 0) break;
            if (status && strcmp(status, "BrowsingApplications") != 0) break;
        }
    }
    printf("browse_pages\t%d\n", pages);
    printf("browse_total_apps\t%d\n", total_apps);

    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
