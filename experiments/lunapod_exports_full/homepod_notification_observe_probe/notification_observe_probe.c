/*
 * notification_observe_probe.c
 *
 * Single live probe: AMDeviceSecureStartService(basename) + one ObserveNotification.
 * Framing matches AMDServiceConnectionSendMessage (MobileDevice disassembly).
 *
 * Observe target (documented, connection-state, no user payload):
 *   com.apple.mobile.lockdown.host_attached
 * Source: libimobiledevice notification_proxy.h NP_HOST_ATTACHED
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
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
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format_or_timeout) __attribute__((weak_import));
extern int AMDServiceConnectionReceiveMessage(void *conn, CFDictionaryRef *out, int timeout_ms) __attribute__((weak_import));
extern int AMDSecureObserveNotification(void *conn, CFStringRef name) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));

/* kCFPropertyListXMLFormat_v1_0 == 100 (AMDSecureObserveNotification -> SendMessage) */
enum { kPlistXmlFormat_v1_0 = 100 };

static const char *kBaseService = "com.apple.mobile.insecure_notification_proxy";
static const char *kObserveName = "com.apple.mobile.lockdown.host_attached";
static const char *kKeyCommand = "Command";
static const char *kKeyName = "Name";
static const char *kCmdObserve = "ObserveNotification";
static const char *kCmdRelay = "RelayNotification";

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

static CFDictionaryRef build_observe_dict(void) {
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, kCmdObserve, kCFStringEncodingUTF8);
    CFStringRef name = CFStringCreateWithCString(kCFAllocatorDefault, kObserveName, kCFStringEncodingUTF8);
    CFStringRef kCmd = CFStringCreateWithCString(kCFAllocatorDefault, kKeyCommand, kCFStringEncodingUTF8);
    CFStringRef kName = CFStringCreateWithCString(kCFAllocatorDefault, kKeyName, kCFStringEncodingUTF8);
    if (!cmd || !name || !kCmd || !kName) {
        if (cmd) CFRelease(cmd);
        if (name) CFRelease(name);
        if (kCmd) CFRelease(kCmd);
        if (kName) CFRelease(kName);
        return NULL;
    }
    const void *keys[] = { kCmd, kName };
    const void *vals[] = { cmd, name };
    CFDictionaryRef dict = CFDictionaryCreate(kCFAllocatorDefault, keys, vals, 2,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFRelease(cmd);
    CFRelease(name);
    CFRelease(kCmd);
    CFRelease(kName);
    return dict;
}

static int plist_body_bytes(CFDictionaryRef dict, size_t *out_len, char *prefix8, size_t prefix_cap) {
    CFDataRef data = CFPropertyListCreateData(kCFAllocatorDefault, dict, kPlistXmlFormat_v1_0, 0, NULL);
    if (!data) return -1;
    CFIndex len = CFDataGetLength(data);
  if (len < 0) {
        CFRelease(data);
        return -1;
    }
    *out_len = (size_t)len;
    if (prefix8 && prefix_cap >= 8) {
        size_t n = (size_t)len < 8 ? (size_t)len : 8;
        memcpy(prefix8, CFDataGetBytePtr(data), n);
        prefix8[n] = '\0';
    }
    CFRelease(data);
    return 0;
}

static void log_framing(size_t body_len) {
    uint32_t be = (uint32_t)body_len;
    unsigned char b[4];
    b[0] = (unsigned char)((be >> 24) & 0xff);
    b[1] = (unsigned char)((be >> 16) & 0xff);
    b[2] = (unsigned char)((be >> 8) & 0xff);
    b[3] = (unsigned char)(be & 0xff);
    printf("framing\t4_byte_be_length_prefix_plus_plist_body\n");
    printf("endianness\tbig_endian_length\n");
    printf("plist_format\txml_v1_0\n");
    printf("wire_body_bytes\t%zu\n", body_len);
    printf("wire_total_bytes\t%zu\n", body_len + 4);
    printf("length_prefix_hex\t%02x%02x%02x%02x\n", b[0], b[1], b[2], b[3]);
}

static void describe_prefix(const char *pfx) {
    if (!pfx[0]) {
        printf("body_magic_structural\tempty\n");
        return;
    }
    if (strncmp(pfx, "<?xml v", 7) == 0 || strncmp(pfx, "<?xml", 5) == 0) {
        printf("body_magic_structural\txml_decl\n");
        return;
    }
    if (strncmp(pfx, "bplist00", 8) == 0) {
        printf("body_magic_structural\tbplist00\n");
        return;
    }
    printf("body_magic_first8_hex\t");
    for (int i = 0; i < 8 && pfx[i]; i++) printf("%02x", (unsigned char)pfx[i]);
    printf("\n");
}

static void log_dict_keys_only(CFDictionaryRef dict) {
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    CFIndex n = CFDictionaryGetCount(dict);
    printf("response_dict_keys_count\t%ld\n", (long)n);
    if (n <= 0) return;

    const void **keys = calloc((size_t)n, sizeof(void *));
    if (!keys) return;
    CFDictionaryGetKeysAndValues(dict, keys, NULL);
    for (CFIndex i = 0; i < n; i++) {
        char kbuf[64] = {0};
        if (CFGetTypeID(keys[i]) == CFStringGetTypeID()) {
            CFStringGetCString((CFStringRef)keys[i], kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
            printf("response_key\t%s\n", kbuf);
        } else {
            printf("response_key\t(non-string)\n");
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
        printf("response_Command\t%s\n", buf);
    }
    if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
        char buf[128] = {0};
        CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8);
        if (strcmp(buf, kObserveName) == 0) {
            printf("response_Name\tmatches_observe_target\n");
        } else {
            printf("response_Name\tdifferent_event\n");
        }
    }
    if (kCmd) CFRelease(kCmd);
    if (kName) CFRelease(kName);
}

static int recv_one_message(int fd, int timeout_ms, size_t *out_total, int *out_msgs) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    size_t total = 0;
    int msgs = 0;

    while (1) {
        gettimeofday(&now, NULL);
        long elapsed_ms = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (elapsed_ms >= timeout_ms) break;

        int remain = timeout_ms - (int)elapsed_ms;
        struct timeval tv;
        tv.tv_sec = remain / 1000;
        tv.tv_usec = (remain % 1000) * 1000;

        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (sel < 0) {
            printf("select_err\t%d\n", errno);
            break;
        }
        if (sel == 0) continue;

        unsigned char hdr[4];
        ssize_t hr = recv(fd, hdr, 4, MSG_WAITALL);
        if (hr == 0) {
            printf("recv_note\tEOF_on_header\n");
            break;
        }
        if (hr < 0) {
            printf("recv_header_err\t%d\n", errno);
            break;
        }
        if (hr < 4) {
            printf("recv_header_short\t%zd\n", hr);
            break;
        }
        uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                       ((uint32_t)hdr[2] << 8) | (uint32_t)hdr[3];
        total += 4;
        printf("recv_message_len_prefix\t%u\n", len);

        if (len == 0 || len > 1024 * 1024) {
            printf("recv_len_invalid\tyes\n");
            break;
        }

        unsigned char *body = malloc(len);
        if (!body) break;
        ssize_t br = recv(fd, body, len, MSG_WAITALL);
        if (br < 0) {
            printf("recv_body_err\t%d\n", errno);
            free(body);
            break;
        }
        total += (size_t)(br > 0 ? br : 0);
        printf("recv_message_body_bytes\t%zd\n", br);
        if (br >= 8 && memcmp(body, "bplist00", 8) == 0)
            printf("recv_body_magic\tbplist00\n");
        else if (br >= 5 && memcmp(body, "<?xml", 5) == 0)
            printf("recv_body_magic\txml\n");
        else
            printf("recv_body_magic\tother\n");

        CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br > 0 ? br : 0);
        free(body);
        if (data) {
            CFErrorRef err = NULL;
            CFPropertyListRef plist = CFPropertyListCreateWithData(kCFAllocatorDefault, data,
                kCFPropertyListImmutable, NULL, &err);
            if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID()) {
                log_dict_keys_only((CFDictionaryRef)plist);
            } else {
                printf("response_parse\tfailed\n");
            }
            if (err) CFRelease(err);
            if (plist) CFRelease(plist);
        }
        CFRelease(data);
        msgs++;
        /* continue listening until timeout */
    }

    *out_total = total;
    *out_msgs = msgs;
    return 0;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tnotification_observe_probe\n");
    printf("base_service_name\t%s\n", kBaseService);
    printf("observe_notification_name\t%s\n", kObserveName);
    printf("observe_name_source\tlibimobiledevice notification_proxy.h NP_HOST_ATTACHED\n");
    printf("listen_timeout_sec\t10\n");
    printf("protocol_keys\tCommand,Name\n");
    printf("observe_Command\t%s\n", kCmdObserve);
    printf("expected_relay_Command\t%s\n", kCmdRelay);

    if (!AMDeviceSecureStartService || !AMDServiceConnectionSendMessage) {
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

    printf("AMDeviceIsPaired\t%d\n", AMDeviceIsPaired ? AMDeviceIsPaired(ctx.matched) : -1);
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
    printf("AMDeviceSecureStartService_hex\t0x%08x\n", (unsigned)src);
    printf("errno_after_SecureStartService\t%d\n", errno);
    if (src != 0 || !conn) {
        CFRelease(svc);
        printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
        printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        printf("PROBE_END\trc=%d\n", src != 0 ? src : 11);
        return src != 0 ? src : 11;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("fd_present\t%s\n", fd >= 0 ? "yes" : "no");
    printf("fd\t%d\n", fd);

    int send_rc = -1;
    CFDictionaryRef observe = build_observe_dict();
    if (!observe) {
        printf("FATAL\tobserve_dict_build_failed\n");
        goto cleanup;
    }

    char pfx[9] = {0};
    size_t body_len = 0;
    if (plist_body_bytes(observe, &body_len, pfx, sizeof(pfx)) == 0) {
        log_framing(body_len);
        describe_prefix(pfx);
    }

    if (AMDSecureObserveNotification) {
        CFStringRef n = CFStringCreateWithCString(kCFAllocatorDefault, kObserveName, kCFStringEncodingUTF8);
        send_rc = AMDSecureObserveNotification(conn, n);
        CFRelease(n);
        printf("send_api\tAMDSecureObserveNotification\n");
    } else {
        send_rc = AMDServiceConnectionSendMessage(conn, observe, kPlistXmlFormat_v1_0);
        printf("send_api\tAMDServiceConnectionSendMessage\n");
    }
    printf("send_rc\t%d\n", send_rc);
    printf("send_rc_hex\t0x%08x\n", (unsigned)send_rc);
    printf("errno_after_send\t%d\n", errno);

    size_t recv_total = 0;
    int recv_msgs = 0;
    if (send_rc == 0 && fd >= 0) {
        recv_one_message(fd, 10000, &recv_total, &recv_msgs);
    } else {
        printf("listen_skipped\tyes\n");
    }
    printf("recv_total_bytes\t%zu\n", recv_total);
    printf("recv_messages\t%d\n", recv_msgs);

    CFRelease(observe);

cleanup:
    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
    printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=%d\n", send_rc);
    return send_rc == 0 ? 0 : 12;
}
