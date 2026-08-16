/*
 * ddi_service_discovery.c
 * Read-only SecureStart sweep: baseline RSD/Mux + DDI-bundle RemoteServices.
 * Maps which names accept connections while DDI state is as-is on device.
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
    const char *category;
} ServiceSpec;

static const ServiceSpec kServices[] = {
    /* Baseline RSD (ncm-1 dumpstate 2026-07-10) */
    { "com.apple.osanalytics.logTransfer", "baseline_rsd" },
    { "com.apple.osanalytics.logRelay", "baseline_rsd" },
    { "com.apple.mobile.lockdown.remote.untrusted", "baseline_rsd" },
    { "com.apple.internal.dt.coredevice.untrusted.tunnelservice", "baseline_rsd" },
    { "com.apple.mobile.insecure_notification_proxy.remote", "baseline_rsd" },
    { "com.apple.mobile.insecure_notification_proxy.shim.remote", "baseline_rsd" },
    /* Baseline Mux (MobileDevice) */
    { "com.apple.mobile.file_relay", "baseline_mux" },
    { "com.apple.mobile.heartbeat", "baseline_mux" },
    { "com.apple.mobile.house_arrest", "baseline_mux" },
    { "com.apple.mobile.insecure_notification_proxy", "baseline_mux" },
    { "com.apple.mobile.notification_proxy", "baseline_mux" },
    { "com.apple.mobile.mobile_image_mounter", "baseline_mux" },
    { "com.apple.mobile.installation_proxy", "baseline_mux" },
    { "com.apple.mobile.assertion_agent", "baseline_mux" },
    { "com.apple.mobile.ramrod", "baseline_mux" },
    { "com.apple.mobile.storage_mounter_proxy.bridge", "baseline_mux" },
    { "com.apple.mobile.ldwatch", "baseline_mux" },
    { "com.apple.mobile.restored", "baseline_mux" },
    /* DDI tvOS_DDI LaunchDaemon RemoteServices (expected when ddiServices enabled) */
    { "com.apple.coredevice.debugserverproxy", "ddi_expected" },
    { "com.apple.internal.dt.remote.debugproxy", "ddi_expected" },
    { "com.apple.coredevice.appservice", "ddi_expected" },
    { "com.apple.coredevice.openstdiosocket", "ddi_expected" },
    { "com.apple.coredevice.deviceinfo", "ddi_expected" },
    { "com.apple.coredevice.diagnosticsservice", "ddi_expected" },
    { "com.apple.coredevice.fileservice.control", "ddi_expected" },
    { "com.apple.coredevice.fileservice.data", "ddi_expected" },
    { "com.apple.dt.testmanagerd.remote", "ddi_expected" },
    { "com.apple.dt.testmanagerd.remote.automation", "ddi_expected" },
    { "com.apple.gputools.remote.agent", "ddi_expected" },
    { "com.apple.instruments.dtservicehub", "ddi_expected" },
    { "com.apple.dt.remoteFetchSymbols", "ddi_expected" },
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
    printf("category\t%s\n", svc->category);
    CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, svc->name, kCFStringEncodingUTF8);
    void *conn = NULL;
    int rc = AMDeviceSecureStartService(dev, s, NULL, &conn);
    printf("SecureStart_rc\t%d\n", rc);
    printf("SecureStart_hex\t0x%08x\n", (unsigned)rc);
    printf("connect_ok\t%s\n", (rc == 0 && conn) ? "yes" : "no");
    if (rc == 0 && conn) {
        int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
        printf("socket_fd\t%d\n", fd);
        if (fd >= 0) {
            size_t rb = recv_wait(fd, 500);
            printf("recv_500ms_bytes\t%zu\n", rb);
            printf("recv_event\t%s\n", rb == 0 ? "none_or_EOF" : "data");
        }
        if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    }
    CFRelease(s);
    printf("SERVICE_END\t%s\n", svc->name);
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tddi_service_discovery\n");
    printf("mode\tSecureStart_read_only_recv_500ms\n");
    printf("ddi_context\timage_mounter_LookupImage_Complete_devicectl_ddiServicesAvailable_false\n");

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

    int n = 0;
    for (int i = 0; kServices[i].name; i++) n++;
    printf("service_count\t%d\n", n);

    for (int i = 0; kServices[i].name; i++)
        probe_one(ctx.matched, &kServices[i]);

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
