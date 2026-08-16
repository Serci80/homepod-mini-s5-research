/*
 * phase2_protocol_fingerprint.c
 * Read-only: SecureStart + socket fingerprint per service (no send, no mount).
 */
#include <CoreFoundation/CoreFoundation.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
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
extern int AMDeviceGetInterfaceType(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    const char *name;
    const char *catalog;
} ServiceSpec;

static const ServiceSpec kServices[] = {
    { "com.apple.mobile.insecure_notification_proxy", "mux_classic" },
    { "com.apple.mobile.notification_proxy", "mux_classic" },
    { "com.apple.mobile.file_relay", "mux_classic" },
    { "com.apple.mobile.heartbeat", "mux_classic" },
    { "com.apple.mobile.house_arrest", "mux_classic" },
    { "com.apple.mobile.mobile_image_mounter", "mux_classic" },
    { "com.apple.mobile.ldwatch", "mux_classic" },
    { "com.apple.mobile.restored", "mux_classic" },
    { "com.apple.osanalytics.logTransfer", "rsd_name" },
    { "com.apple.osanalytics.logRelay", "rsd_name" },
    { "com.apple.mobile.lockdown.remote.untrusted", "rsd_name" },
    { "com.apple.internal.dt.coredevice.untrusted.tunnelservice", "rsd_name" },
    { "com.apple.mobile.insecure_notification_proxy.shim.remote", "rsd_name" },
    { "com.apple.mobile.insecure_notification_proxy.remote", "rsd_name" },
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

static void print_sockaddr(int fd, const char *label) {
    struct sockaddr_storage ss;
    socklen_t sl = sizeof(ss);
    if (getsockname(fd, (struct sockaddr *)&ss, &sl) != 0) {
        printf("%s_getsockname_err\t%d\n", label, errno);
        return;
    }
    char buf[128] = {0};
    if (ss.ss_family == AF_INET6) {
        struct sockaddr_in6 *s6 = (struct sockaddr_in6 *)&ss;
        inet_ntop(AF_INET6, &s6->sin6_addr, buf, sizeof(buf));
        printf("%s_family\tAF_INET6\n", label);
        printf("%s_addr\t%s\n", label, buf);
        printf("%s_port\t%u\n", label, ntohs(s6->sin6_port));
    } else if (ss.ss_family == AF_INET) {
        struct sockaddr_in *s4 = (struct sockaddr_in *)&ss;
        inet_ntop(AF_INET, &s4->sin_addr, buf, sizeof(buf));
        printf("%s_family\tAF_INET\n", label);
        printf("%s_addr\t%s\n", label, buf);
        printf("%s_port\t%u\n", label, ntohs(s4->sin_port));
    } else {
        printf("%s_family\t%d\n", label, (int)ss.ss_family);
    }
}

static void describe_magic(const unsigned char *buf, ssize_t n) {
    if (n <= 0) {
        printf("framing\tno_data\n");
        return;
    }
    if (n >= 8 && memcmp(buf, "bplist00", 8) == 0) {
        printf("framing\tbplist00\n");
        return;
    }
    if (n >= 6 && memcmp(buf, "<?xml", 5) == 0) {
        printf("framing\tplist_xml\n");
        return;
    }
    if (n >= 4) {
        uint32_t be = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                      ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];
        printf("first_u32_be\t%u\n", be);
        if (be > 0 && be < 65536) printf("framing\thint_length_prefix_be\n");
    }
    printf("framing\tunknown_binary\n");
}

static ssize_t recv_timeout(int fd, int ms, unsigned char *out, size_t cap) {
    struct timeval tv = { ms / 1000, (ms % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) return 0;
    return recv(fd, out, cap, 0);
}

static void probe_one(AMDeviceRef dev, const ServiceSpec *svc) {
    printf("FINGERPRINT_BEGIN\t%s\n", svc->name);
    printf("catalog_tag\t%s\n", svc->catalog);
    CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, svc->name, kCFStringEncodingUTF8);
    void *conn = NULL;
    int rc = AMDeviceSecureStartService(dev, s, NULL, &conn);
    printf("SecureStart_rc\t%d\n", rc);
    printf("SecureStart_hex\t0x%08x\n", (unsigned)rc);
    printf("errno_after_start\t%d\n", errno);
    if (rc == 0 && conn) {
        int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
        printf("socket_fd\t%d\n", fd);
        if (fd >= 0) {
            int stype = 0;
            socklen_t sl = sizeof(stype);
            getsockopt(fd, SOL_SOCKET, SO_TYPE, &stype, &sl);
            printf("socket_type\t%d\n", stype);
            print_sockaddr(fd, "local");
            print_sockaddr(fd, "peer");
            unsigned char buf[256];
            ssize_t n = recv_timeout(fd, 500, buf, sizeof(buf));
            printf("recv_500ms_bytes\t%zd\n", n < 0 ? 0 : n);
            if (n > 0) {
                printf("first_bytes_hex\t");
                for (ssize_t i = 0; i < n && i < 64; i++) printf("%02x", buf[i]);
                printf("\n");
                describe_magic(buf, n);
            } else if (n == 0) {
                printf("recv_event\tEOF_immediate\n");
            } else {
                printf("recv_event\terror errno=%d\n", errno);
            }
            if (n == 0) {
                ssize_t n2 = recv_timeout(fd, 2000, buf, sizeof(buf));
                printf("recv_extra_2s_bytes\t%zd\n", n2 < 0 ? 0 : n2);
            }
        }
        if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
        printf("disconnect\tinvalidated\n");
    } else {
        printf("socket_fd\tnone\n");
        printf("connect_possible\tno\n");
    }
    CFRelease(s);
    printf("FINGERPRINT_END\t%s\n", svc->name);
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tphase2_protocol_fingerprint\n");
    printf("ts_utc\t");
    time_t t = time(NULL);
    printf("%s", ctime(&t));

    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, opts);
    CFRelease(opts);
    if (sub != 0) { printf("FATAL\tsubscribe %d\n", sub); return 3; }
    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) { printf("FATAL\tno_device\n"); return 4; }

    printf("interface_type\t%d\n", AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(ctx.matched) : -1);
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
