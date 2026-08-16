/*
 * house_arrest_vend_probe.c
 * Read-only house_arrest VendContainer/VendDocuments + optional AFC list.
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

static uint64_t htole64_u(uint64_t v) {
#if __BIG_ENDIAN__
    return ((v & 0xffULL) << 56) | (((v >> 8) & 0xffULL) << 48) |
           (((v >> 16) & 0xffULL) << 40) | (((v >> 24) & 0xffULL) << 32) |
           (((v >> 32) & 0xffULL) << 24) | (((v >> 40) & 0xffULL) << 16) |
           (((v >> 48) & 0xffULL) << 8) | ((v >> 56) & 0xffULL);
#else
    return v;
#endif
}

static uint64_t le64toh_u(uint64_t v) { return htole64_u(v); }

static const char *kService = "com.apple.mobile.house_arrest";
static const char *kMagic = "CFA6LPAA";
enum { kAfcOpStatus = 1, kAfcOpData = 2, kAfcOpReadDir = 3, kAfcOpGetDevinfo = 7 };

typedef struct __attribute__((packed)) {
    char magic[8];
    uint64_t entire_length;
    uint64_t this_length;
    uint64_t packet_num;
    uint64_t operation;
} AfcHeader;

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

typedef struct {
    const char *command;
    const char *bundle_id;
} VendSpec;

static const VendSpec kVends[] = {
    { "VendContainer", "com.apple.DiagnosticsService" },
    { "VendDocuments", "com.apple.DiagnosticsService" },
    { "VendContainer", "com.apple.HPSetup" },
    { "VendDocuments", "com.apple.HPSetup" },
    { "VendContainer", "com.apple.Music" },
    { "VendDocuments", "com.apple.NowPlayingCap" },
    { NULL, NULL }
};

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

static void log_dict(CFDictionaryRef dict) {
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    const char *keys[] = { "Status", "Error", "DetailedError", NULL };
    for (int i = 0; keys[i]; i++) {
        CFStringRef k = CFStringCreateWithCString(kCFAllocatorDefault, keys[i], kCFStringEncodingUTF8);
        CFTypeRef v = CFDictionaryGetValue(dict, k);
        if (v && CFGetTypeID(v) == CFStringGetTypeID()) {
            char buf[256] = {0};
            CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
            printf("response_%s\t%s\n", keys[i], buf);
        }
        CFRelease(k);
    }
}

static int send_all(int fd, const void *buf, size_t len) {
    const unsigned char *p = buf;
    size_t left = len;
    while (left > 0) {
        ssize_t n = send(fd, p, left, 0);
        if (n < 0) return -1;
        p += n;
        left -= (size_t)n;
    }
    return 0;
}

static int recv_all(int fd, void *buf, size_t len, int timeout_ms) {
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) return -1;
    unsigned char *p = buf;
    size_t left = len;
    while (left > 0) {
        ssize_t n = recv(fd, p, left, MSG_WAITALL);
        if (n <= 0) return -1;
        p += n;
        left -= (size_t)n;
    }
    return 0;
}

static void afc_try_list(int fd, const char *path, const char *label) {
    printf("AFC_BEGIN\t%s\tpath=%s\n", label, path);
    size_t plen = strlen(path) + 1;
    AfcHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, kMagic, 8);
    h.entire_length = htole64_u(sizeof(AfcHeader) + plen);
    h.this_length = htole64_u(sizeof(AfcHeader) + plen);
    h.packet_num = htole64_u(0);
    h.operation = htole64_u(kAfcOpReadDir);

  if (send_all(fd, &h, sizeof(h)) != 0 || send_all(fd, path, plen) != 0) {
        printf("afc_send\tfail\n");
        printf("AFC_END\t%s\n", label);
        return;
    }

    AfcHeader rh;
    if (recv_all(fd, &rh, sizeof(rh), 5000) != 0) {
        printf("afc_recv_header\tfail\n");
        printf("AFC_END\t%s\n", label);
        return;
    }
    uint64_t op = le64toh_u(rh.operation);
    uint64_t entire = le64toh_u(rh.entire_length);
    uint64_t thisl = le64toh_u(rh.this_length);
    printf("afc_response_op\t%llu\n", (unsigned long long)op);
    printf("afc_response_entire_length\t%llu\n", (unsigned long long)entire);

    size_t body_len = 0;
    if (entire > sizeof(AfcHeader)) body_len = (size_t)(entire - sizeof(AfcHeader));
    else if (thisl > sizeof(AfcHeader)) body_len = (size_t)(thisl - sizeof(AfcHeader));

    if (body_len == 0 || body_len > 65536) {
        printf("afc_body_len\t%zu\n", body_len);
        printf("AFC_END\t%s\n", label);
        return;
    }
    unsigned char *body = calloc(1, body_len + 1);
    if (!body) {
        printf("AFC_END\t%s\n", label);
        return;
    }
    if (recv_all(fd, body, body_len, 5000) != 0) {
        printf("afc_recv_body\tfail\n");
        free(body);
        printf("AFC_END\t%s\n", label);
        return;
    }
    printf("afc_body_bytes\t%zu\n", body_len);
    if (op == kAfcOpStatus && body_len >= 8) {
        uint64_t code = le64toh_u(*(uint64_t *)body);
        printf("afc_status_code\t%llu\n", (unsigned long long)code);
    } else {
        int entries = 0;
        for (size_t i = 0; i < body_len; i++) {
            if (body[i] == '\0' && i > 0 && body[i - 1] != '\0') entries++;
        }
        if (body_len > 0 && body[body_len - 1] == '\0') entries++;
        printf("afc_dir_entries_approx\t%d\n", entries);
        const char *s = (const char *)body;
        for (int i = 0; i < 8 && s < (const char *)body + body_len && *s; i++) {
            printf("afc_entry\t%s\n", s);
            s += strlen(s) + 1;
        }
    }
    free(body);
    printf("AFC_END\t%s\n", label);
}

static void probe_vend(AMDeviceRef dev, const VendSpec *spec) {
    printf("VEND_BEGIN\t%s\t%s\n", spec->command, spec->bundle_id);
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    printf("SecureStart_rc\t%d\n", src);
    if (src != 0 || !conn) {
        CFRelease(svc);
        printf("VEND_END\tfail_start\n");
        return;
    }
    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("socket_fd\t%d\n", fd);

    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, spec->command, kCFStringEncodingUTF8);
    CFStringRef bid = CFStringCreateWithCString(kCFAllocatorDefault, spec->bundle_id, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("Command"), cmd);
    CFDictionarySetValue(req, CFSTR("Identifier"), bid);
    CFRelease(cmd);
    CFRelease(bid);

    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    int vend_ok = 0;
    if (send_rc == 0 && fd >= 0) {
        CFDictionaryRef resp = NULL;
        int rr = recv_plist(fd, kTimeoutMs, &resp);
        printf("receive_socket_rc\t%d\n", rr);
        log_dict(resp);
        if (resp) {
            CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
            char status[64] = {0};
            if (st && CFGetTypeID(st) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)st, status, sizeof(status), kCFStringEncodingUTF8);
            if (strcmp(status, "Complete") == 0) vend_ok = 1;
            CFRelease(resp);
        }
    }

    if (vend_ok && fd >= 0) {
        printf("vend_mode\tAFC\n");
        afc_try_list(fd, "/", "root");
        if (strcmp(spec->command, "VendDocuments") == 0)
            afc_try_list(fd, "/Documents", "documents");
        afc_try_list(fd, "/Library", "library");
    } else {
        printf("vend_mode\tno_afc\n");
    }

    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    printf("VEND_END\t%s\n", spec->bundle_id);
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\thouse_arrest_vend_probe\n");
    printf("service\t%s\n", kService);
    printf("mode\tread_only_vend_afc_list\n");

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

    for (int i = 0; kVends[i].command; i++)
        probe_vend(ctx.matched, &kVends[i]);

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
