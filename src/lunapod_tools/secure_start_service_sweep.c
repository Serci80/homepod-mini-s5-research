/*
 * secure_start_service_sweep.c
 *
 * Read-only sweep: AMDeviceSecureStartService per fixed service list.
 * Receive-only <=2s per service. No SetValue/Reboot/Restore.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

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
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    const char *name;
    const char *source;
} ServiceSpec;

static const ServiceSpec kServices[] = {
    /* ncm-1 RSD inventory */
    { "com.apple.osanalytics.logTransfer", "remotectl_show_ncm1" },
    { "com.apple.osanalytics.logRelay", "remotectl_show_ncm1_local" },
    { "com.apple.mobile.lockdown.remote.untrusted", "remotectl_show_ncm1" },
    { "com.apple.internal.dt.coredevice.untrusted.tunnelservice", "remotectl_show_ncm1" },
    { "com.apple.mobile.insecure_notification_proxy", "remotectl_show_ncm1_control" },
  { "com.apple.mobile.insecure_notification_proxy.shim.remote", "remotectl_show_ncm1" },
    /* MobileDevice diagnostic/host strings — not on RSD list */
    { "com.apple.mobile.file_relay", "MobileDevice_strings" },
    { "com.apple.mobile.heartbeat", "MobileDevice_strings" },
    { "com.apple.mobile.ldwatch", "MobileDevice_strings" },
    { "com.apple.mobile.notification_proxy", "MobileDevice_strings" },
    { "com.apple.mobile.house_arrest", "MobileDevice_strings" },
    { "com.apple.mobile.mobile_image_mounter", "MobileDevice_strings" },
    { "com.apple.mobile.restored", "MobileDevice_strings" },
    { NULL, NULL }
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

static size_t recv_wait(int fd, int ms) {
    size_t total = 0;
    struct timeval start, now;
    gettimeofday(&start, NULL);
    while (1) {
        gettimeofday(&now, NULL);
        long el = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (el >= ms) break;
        int rem = ms - (int)el;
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

static void probe_one(AMDeviceRef dev, const ServiceSpec *svc) {
    printf("SERVICE_BEGIN\t%s\n", svc->name);
    printf("name_source\t%s\n", svc->source);
    CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, svc->name, kCFStringEncodingUTF8);
    void *conn = NULL;
    int rc = AMDeviceSecureStartService(dev, s, NULL, &conn);
    printf("AMDeviceSecureStartService\t%d\n", rc);
    printf("AMDeviceSecureStartService_hex\t0x%08x\n", (unsigned)rc);
    printf("errno_after\t%d\n", errno);
    int fd = -1;
    if (rc == 0 && conn) {
        fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
        printf("fd_present\t%s\n", fd >= 0 ? "yes" : "no");
        printf("fd\t%d\n", fd);
        if (fd >= 0) {
            size_t rb = recv_wait(fd, 2000);
            printf("recv_bytes_2s\t%zu\n", rb);
        }
        if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    } else {
        printf("fd_present\tno\n");
    }
    CFRelease(s);
    printf("SERVICE_END\t%s\n", svc->name);
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tsecure_start_service_sweep\n");
    printf("api\tAMDeviceSecureStartService\n");
    printf("mode\treceive_only_2s_per_service\n");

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

    if (AMDeviceConnect(ctx.matched) != 0) { printf("FATAL\tconnect\n"); return 5; }
    if (AMDeviceStartSession(ctx.matched) != 0) {
        AMDeviceDisconnect(ctx.matched);
        return 6;
    }

    for (int i = 0; kServices[i].name; i++)
        probe_one(ctx.matched, &kServices[i]);

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
