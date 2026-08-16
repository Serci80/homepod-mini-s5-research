/*
 * secure_start_notification_probe.c
 *
 * Single live probe: AMDeviceSecureStartService for the classic basename
 *   com.apple.mobile.insecure_notification_proxy
 * (no direct ".shim.remote" argument; MobileDevice selects RSD/shim internally).
 *
 * Receive-only: wait <=3s, send nothing, no Observe/Post/Shutdown.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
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

/* Signatures: nm -gU MobileDevice + tools/service_key_test.c (project) */
extern int AMDeviceNotificationSubscribeWithOptions(
    AMDeviceNotificationCallback cb, unsigned int u0, unsigned int u1,
    void *ctx, AMDeviceNotificationRef *out, CFDictionaryRef options) __attribute__((weak_import));
extern int AMDeviceNotificationUnsubscribe(AMDeviceNotificationRef n) __attribute__((weak_import));
extern int AMDeviceConnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceSecureStartService(
    AMDeviceRef d, CFStringRef service, CFDictionaryRef options, void **conn_out) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));

static const char *kBaseService = "com.apple.mobile.insecure_notification_proxy";
static const char *kShimSuffix = ".shim.remote";

typedef int (*AMDeviceIsBackedByRSDFn)(AMDeviceRef);

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

static AMDeviceIsBackedByRSDFn load_is_backed_by_rsd(void) {
    void *h = dlopen("/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice",
                     RTLD_LAZY | RTLD_LOCAL);
    if (!h) return NULL;
    return (AMDeviceIsBackedByRSDFn)dlsym(h, "_AMDeviceIsBackedByRSD");
}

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
    fprintf(stderr, "MATCH iface=%d\n",
            AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(info->device) : -1);
}

static void describe_magic(const unsigned char *buf, ssize_t n) {
    if (n <= 0) {
        printf("magic_structural\tnone\n");
        return;
    }
    if (n >= 8 && memcmp(buf, "bplist00", 8) == 0) {
        printf("magic_structural\tbplist00_header\n");
        return;
    }
    if (n >= 5 && memcmp(buf, "<?xml", 5) == 0) {
        printf("magic_structural\txml_decl\n");
        return;
    }
    printf("magic_first8_hex\t");
    for (ssize_t i = 0; i < n && i < 8; i++) printf("%02x", buf[i]);
    printf("\n");
    int printable = 1;
    for (ssize_t i = 0; i < n && i < 16; i++) {
        if (buf[i] < 9 || (buf[i] > 13 && buf[i] < 32)) printable = 0;
    }
    printf("magic_printable_prefix16\t%s\n", printable ? "yes" : "no");
}

static void describe_socket(int fd) {
    int stype = -1;
    socklen_t slen = sizeof(stype);
    if (getsockopt(fd, SOL_SOCKET, SO_TYPE, &stype, &slen) == 0) {
        printf("socket_so_type\t%d\n", stype);
    } else {
        printf("socket_so_type_err\t%d\n", errno);
    }

    struct sockaddr_storage local, peer;
    socklen_t llen = sizeof(local), plen = sizeof(peer);
    char lbuf[256] = {0}, pbuf[256] = {0};

    if (getsockname(fd, (struct sockaddr *)&local, &llen) == 0) {
        if (local.ss_family == AF_UNIX) snprintf(lbuf, sizeof(lbuf), "AF_UNIX");
        else if (local.ss_family == AF_INET) snprintf(lbuf, sizeof(lbuf), "AF_INET");
        else if (local.ss_family == AF_INET6) snprintf(lbuf, sizeof(lbuf), "AF_INET6");
        else snprintf(lbuf, sizeof(lbuf), "family_%u", (unsigned)local.ss_family);
    } else {
        snprintf(lbuf, sizeof(lbuf), "getsockname_err_%d", errno);
    }

    if (getpeername(fd, (struct sockaddr *)&peer, &plen) == 0) {
        if (peer.ss_family == AF_UNIX) snprintf(pbuf, sizeof(pbuf), "AF_UNIX");
        else if (peer.ss_family == AF_INET) snprintf(pbuf, sizeof(pbuf), "AF_INET");
        else if (peer.ss_family == AF_INET6) snprintf(pbuf, sizeof(pbuf), "AF_INET6");
        else snprintf(pbuf, sizeof(pbuf), "family_%u", (unsigned)peer.ss_family);
    } else {
        snprintf(pbuf, sizeof(pbuf), "getpeername_err_%d", errno);
    }

    printf("socket_local_family\t%s\n", lbuf);
    printf("socket_peer_family\t%s\n", pbuf);
}

/* AMDServiceConnectionSetServiceName stores CString at conn+0x28 (disassembly 0xf7a1c). */
static void log_resolved_service_name(void *conn) {
    if (!conn) {
        printf("resolved_service_name\t(none)\n");
        return;
    }
    const char *name = (const char *)((unsigned char *)conn + 0x28);
    char buf[200] = {0};
    strncpy(buf, name, sizeof(buf) - 1);
    printf("resolved_service_name\t%s\n", buf[0] ? buf : "(empty)");
    if (strstr(buf, kShimSuffix)) {
        printf("shim_suffix_observed\tyes\n");
    } else {
        printf("shim_suffix_observed\tno\n");
    }
}

static int wait_recv_only(int fd, int timeout_sec) {
    fd_set rfds;
    struct timeval tv;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;

    int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
    if (sel < 0) {
        printf("select_err\t%d\n", errno);
        printf("recv_bytes\t0\n");
        return -1;
    }
    if (sel == 0) {
        printf("recv_within_timeout\tno\n");
        printf("recv_bytes\t0\n");
        return 0;
    }

    unsigned char buf[4096];
    ssize_t n = recv(fd, buf, sizeof(buf), 0);
    if (n < 0) {
        printf("recv_err\t%d\n", errno);
        printf("recv_bytes\t0\n");
        return -1;
    }
    if (n == 0) {
        printf("recv_within_timeout\tyes\n");
        printf("recv_bytes\t0\n");
        printf("recv_note\tEOF\n");
        return 0;
    }
    printf("recv_within_timeout\tyes\n");
    printf("recv_bytes\t%zd\n", n);
    describe_magic(buf, n);
    return 0;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0]) {
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\tsecure_start_notification_probe\n");
    printf("mode\treceive_only\n");
    printf("timeout_sec\t3\n");
    printf("base_service_name\t%s\n", kBaseService);
    printf("options_dict\tNULL\n");
    printf("api\tAMDeviceSecureStartService\n");
    printf("api_signature\tint AMDeviceSecureStartService(AMDeviceRef, CFStringRef, CFDictionaryRef, void **)\n");
    printf("api_source\tnm -gU MobileDevice; tools/service_key_test.c\n");

    if (!AMDeviceSecureStartService) {
        printf("FATAL\tAMDeviceSecureStartService_unavailable\n");
        return 2;
    }

    AMDeviceIsBackedByRSDFn is_rsd_fn = load_is_backed_by_rsd();

    CFMutableDictionaryRef options = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, options);
    CFRelease(options);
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

    printf("INTERFACE_TYPE\t%d\n",
           AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(ctx.matched) : -1);

    int paired = AMDeviceIsPaired ? AMDeviceIsPaired(ctx.matched) : -1;
    printf("AMDeviceIsPaired\t%d\n", paired);

    int rsd_flag = -1;
    if (is_rsd_fn) {
        rsd_flag = is_rsd_fn(ctx.matched);
        printf("AMDeviceIsBackedByRSD\t%d\n", rsd_flag);
    } else {
        printf("AMDeviceIsBackedByRSD\tunavailable\n");
    }

    CFTypeRef pt = AMDeviceCopyValue ? AMDeviceCopyValue(ctx.matched, NULL, CFSTR("ProductType")) : NULL;
    char ptbuf[64] = {0};
    if (pt && CFGetTypeID(pt) == CFStringGetTypeID())
        CFStringGetCString((CFStringRef)pt, ptbuf, sizeof(ptbuf), kCFStringEncodingUTF8);
    if (pt) CFRelease(pt);
    printf("ProductType\t%s\n", ptbuf);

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
    errno = 0;
    int src = AMDeviceSecureStartService(ctx.matched, svc, NULL, &conn);
    int saved_errno = errno;
    printf("AMDeviceSecureStartService\t%d\n", src);
    printf("AMDeviceSecureStartService_hex\t0x%08x\n", (unsigned)src);
    printf("errno_after_SecureStartService\t%d\n", saved_errno);

    if (src != 0) {
        printf("service_object_present\tno\n");
        printf("fd_present\tno\n");
        printf("resolved_service_name\t(n/a)\n");
        printf("shim_path_triggered\tnicht beobachtbar (StartService fehlgeschlagen)\n");
        CFRelease(svc);
        printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
        printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        printf("PROBE_END\trc=%d\n", src);
        return src != 0 ? 10 : 0;
    }

    printf("service_object_present\t%s\n", conn ? "yes" : "no");
    log_resolved_service_name(conn);

    if (rsd_flag == 1) {
        printf("rsd_shim_path_expected\tja (BackedByRSD=1; statische Analyse: Suffix bei NULL-Options)\n");
    } else if (rsd_flag == 0) {
        printf("rsd_shim_path_expected\tnein (BackedByRSD=0)\n");
    } else {
        printf("rsd_shim_path_expected\tnicht bestimmbar\n");
    }

    int fd = -1;
    if (conn && AMDServiceConnectionGetSocket)
        fd = AMDServiceConnectionGetSocket(conn);
    printf("fd_present\t%s\n", (fd >= 0) ? "yes" : "no");
    printf("fd\t%d\n", fd);

    if (fd >= 0) {
        describe_socket(fd);
        wait_recv_only(fd, 3);
        int cl = close(fd);
        printf("close_rc\t%d\n", cl);
        printf("closed_clean\t%s\n", cl == 0 ? "yes" : "no");
    } else {
        printf("socket_probe\tskipped_no_fd\n");
        printf("closed_clean\tn/a\n");
    }

    if (conn && AMDServiceConnectionInvalidate) {
        AMDServiceConnectionInvalidate(conn);
        printf("service_invalidated\tyes\n");
    } else {
        printf("service_invalidated\tno\n");
    }

    CFRelease(svc);
    printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
    printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
