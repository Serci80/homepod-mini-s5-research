/*
 * image_mounter_receivebytes_probe.c
 * ReceiveBytes validation chain — no real DMG, minimal/zero byte upload after Ack.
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

enum { kPlistXml = 100, kTimeoutMs = 15000 };

static const char *kService = "com.apple.mobile.mobile_image_mounter";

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
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

typedef struct {
    const char *label;
    const char *image_type;
    int image_size;
    bool with_dummy_sig;
    bool send_bytes_after_ack;
    int bytes_to_send;
} Case;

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
    if (len == 0 || len > 4 * 1024 * 1024) return 3;

    unsigned char *body = malloc(len);
    if (!body) return -1;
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
    *out = dict;
    return dict ? 0 : 4;
}

static void cf_print(CFTypeRef v, const char *label) {
    if (!v) return;
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        char buf[512] = {0};
        CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("%s\t%s\n", label, buf);
    }
}

static void log_dict(CFDictionaryRef dict) {
    cf_print(CFDictionaryGetValue(dict, CFSTR("Status")), "response_Status");
    cf_print(CFDictionaryGetValue(dict, CFSTR("Error")), "response_Error");
    cf_print(CFDictionaryGetValue(dict, CFSTR("DetailedError")), "response_DetailedError");
}

static CFMutableDictionaryRef build_req(const Case *c) {
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("ReceiveBytes"));
    if (c->image_type && c->image_type[0]) {
        CFStringRef t = CFStringCreateWithCString(kCFAllocatorDefault, c->image_type, kCFStringEncodingUTF8);
        CFDictionarySetValue(req, CFSTR("ImageType"), t);
        CFRelease(t);
    }
    if (c->image_size >= 0) {
        CFNumberRef n = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &c->image_size);
        CFDictionarySetValue(req, CFSTR("ImageSize"), n);
        CFRelease(n);
    }
    if (c->with_dummy_sig) {
        unsigned char sig[16] = {0xDE, 0xAD, 0xBE, 0xEF};
        CFDataRef d = CFDataCreate(kCFAllocatorDefault, sig, sizeof(sig));
        CFDictionarySetValue(req, CFSTR("ImageSignature"), d);
        CFRelease(d);
    }
    return req;
}

static int device_alive(AMDeviceRef dev) {
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = pt != NULL;
    if (pt) CFRelease(pt);
    return ok;
}

static int run_case(AMDeviceRef dev, const Case *c) {
    printf("RB_PROBE_BEGIN\t%s\n", c->label);
    if (c->image_type) printf("image_type\t%s\n", c->image_type);
    if (c->image_size >= 0) printf("image_size\t%d\n", c->image_size);
    printf("dummy_signature\t%s\n", c->with_dummy_sig ? "yes" : "no");
    printf("send_bytes_after_ack\t%s\n", c->send_bytes_after_ack ? "yes" : "no");

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    printf("SecureStart_rc\t%d\n", src);
    if (src != 0 || !conn) {
        printf("RB_PROBE_END\tfail_start\n");
        return -1;
    }
    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;

    CFMutableDictionaryRef req = build_req(c);
    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    char final_status[64] = {0};
    char final_error[128] = {0};
    if (send_rc == 0 && fd >= 0) {
        CFDictionaryRef resp = NULL;
        int rr = recv_plist(fd, kTimeoutMs, &resp);
        printf("receive_plist_rc\t%d\n", rr);
        if (resp) {
            log_dict(resp);
            CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
            CFTypeRef er = CFDictionaryGetValue(resp, CFSTR("Error"));
            if (st && CFGetTypeID(st) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)st, final_status, sizeof(final_status), kCFStringEncodingUTF8);
            if (er && CFGetTypeID(er) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)er, final_error, sizeof(final_error), kCFStringEncodingUTF8);
            CFRelease(resp);
        }
        if (strcmp(final_status, "ReceiveBytesAck") == 0 && c->send_bytes_after_ack && c->bytes_to_send > 0) {
            unsigned char zeros[64];
            memset(zeros, 0, sizeof(zeros));
            int left = c->bytes_to_send;
            while (left > 0) {
                int chunk = left > (int)sizeof(zeros) ? (int)sizeof(zeros) : left;
                ssize_t n = send(fd, zeros, (size_t)chunk, 0);
                printf("raw_send_bytes\t%zd\n", n);
                if (n <= 0) break;
                left -= (int)n;
            }
            printf("raw_send_total\t%d\n", c->bytes_to_send - left);
            resp = NULL;
            rr = recv_plist(fd, kTimeoutMs, &resp);
            printf("post_upload_plist_rc\t%d\n", rr);
            if (resp) {
                log_dict(resp);
                CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
                CFTypeRef er = CFDictionaryGetValue(resp, CFSTR("Error"));
                if (st && CFGetTypeID(st) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)st, final_status, sizeof(final_status), kCFStringEncodingUTF8);
                if (er && CFGetTypeID(er) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)er, final_error, sizeof(final_error), kCFStringEncodingUTF8);
                CFRelease(resp);
            }
        }
    }
    printf("final_status\t%s\n", final_status[0] ? final_status : "(none)");
    printf("final_error\t%s\n", final_error[0] ? final_error : "(none)");

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    int alive = device_alive(dev);
    printf("device_alive\t%s\n", alive ? "yes" : "no");
    printf("RB_PROBE_END\t%s\n", c->label);
    fflush(stdout);
    return alive ? 0 : -1;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    static const Case cases[] = {
        { "RB_empty", NULL, -1, false, false, 0 },
        { "RB_type_only", "Developer", -1, false, false, 0 },
        { "RB_type_size", "Developer", 64, false, false, 0 },
        { "RB_type_size_sig", "Developer", 64, true, false, 0 },
        { "RB_personalized_size_sig", "Personalized", 64, true, false, 0 },
        { "RB_devdisk_size_sig", "DeveloperDiskImage", 64, true, false, 0 },
        { "RB_type_size_sig_send64", "Developer", 64, true, true, 64 },
        { "RB_personalized_send64", "Personalized", 64, true, true, 64 },
    };

    printf("PROBE_START\timage_mounter_receivebytes_probe\n");
    printf("case_count\t%zu\n", sizeof(cases) / sizeof(cases[0]));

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

    int fails = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (run_case(ctx.matched, &cases[i]) != 0) fails++;
        usleep(200000);
    }

    printf("FINAL_device_alive\t%s\n", device_alive(ctx.matched) ? "yes" : "no");
    printf("FINAL_failures\t%d\n", fails);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
