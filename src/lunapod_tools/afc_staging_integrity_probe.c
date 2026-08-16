/*
 * afc_staging_integrity_probe.c
 * Upload fixture via AFC, read back, compare size + SHA256 with local file.
 * Confirms whether PackageExtractionFailed is device-side vs upload corruption.
 */
#include <CommonCrypto/CommonDigest.h>
#include <CoreFoundation/CoreFoundation.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

enum { kTimeoutMs = 15000, kPlistXml = 100 };
enum { kAfcFopenRdonly = 1, kAfcFopenWronly = 3 };

static const char *kAfcService = "com.apple.afc";
static const char *kInstService = "com.apple.mobile.installation_proxy";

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
extern int AMDeviceStartService(AMDeviceRef d, CFStringRef service, int *fd, void *unused) __attribute__((weak_import));
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    char local_path[512];
    char remote_path[256];
    AMDeviceRef matched;
    bool done;
} Ctx;

static const char *kMagic = "CFA6LPAA";
enum {
    kAfcOpStatus = 1, kAfcOpData = 2, kAfcOpMakeDir = 9,
    kAfcOpGetFileInfo = 0x0a, kAfcOpFileOpen = 0x0d, kAfcOpFileOpenRes = 0x0e,
    kAfcOpFileRead = 0x0f, kAfcOpFileClose = 0x14, kAfcOpGetFileHash = 0x1d
};

typedef struct __attribute__((packed)) {
    char magic[8];
    uint64_t entire_length;
    uint64_t this_length;
    uint64_t packet_num;
    uint64_t operation;
} AfcHeader;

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

static int send_all(int fd, const void *buf, size_t len) {
    const unsigned char *p = buf;
    while (len > 0) {
        ssize_t n = send(fd, p, len, 0);
        if (n < 0) return -1;
        p += n;
        len -= (size_t)n;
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
    while (len > 0) {
        ssize_t n = recv(fd, p, len, MSG_WAITALL);
        if (n <= 0) return -1;
        p += n;
        len -= (size_t)n;
    }
    return 0;
}

static int afc_send(int fd, uint64_t op, const void *body, size_t body_len, uint64_t pkt_num) {
    AfcHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, kMagic, 8);
    h.entire_length = htole64_u(sizeof(AfcHeader) + body_len);
    h.this_length = htole64_u(sizeof(AfcHeader) + body_len);
    h.packet_num = htole64_u(pkt_num);
    h.operation = htole64_u(op);
    if (send_all(fd, &h, sizeof(h)) != 0) return -1;
    if (body_len && send_all(fd, body, body_len) != 0) return -1;
    return 0;
}

static int afc_recv_packet(int fd, uint64_t *op_out, unsigned char **body_out, size_t *body_len_out) {
    *body_out = NULL;
    *body_len_out = 0;
    AfcHeader rh;
    if (recv_all(fd, &rh, sizeof(rh), 5000) != 0) return -1;
    uint64_t op = le64toh_u(rh.operation);
    uint64_t entire = le64toh_u(rh.entire_length);
    if (op_out) *op_out = op;
    size_t bl = entire > sizeof(AfcHeader) ? (size_t)(entire - sizeof(AfcHeader)) : 0;
    if (bl > 0) {
        unsigned char *body = malloc(bl);
        if (!body) return -1;
        if (recv_all(fd, body, bl, 5000) != 0) { free(body); return -1; }
        *body_out = body;
        *body_len_out = bl;
    }
    return 0;
}

static int afc_status_ok(unsigned char *body, size_t bl) {
    return body && bl >= 8 && le64toh_u(*(uint64_t *)body) == 0;
}

static int afc_make_dir(int fd, const char *path) {
    size_t plen = strlen(path) + 1;
    if (afc_send(fd, kAfcOpMakeDir, path, plen, 0) != 0) return -1;
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    int ok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    free(body);
    return ok ? 0 : -1;
}

static int afc_upload_file(int fd, const char *remote_path, const unsigned char *data, size_t len) {
    size_t plen = strlen(remote_path) + 1;
    unsigned char *open_body = malloc(plen + 8);
    if (!open_body) return -1;
    *(uint64_t *)open_body = htole64_u(kAfcFopenWronly);
    memcpy(open_body + 8, remote_path, plen);
    if (afc_send(fd, kAfcOpFileOpen, open_body, plen + 8, 0) != 0) {
        free(open_body);
        return -1;
    }
    free(open_body);

    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    if (op != kAfcOpFileOpenRes || bl < 8) {
        free(body);
        return -1;
    }
    uint64_t handle = le64toh_u(*(uint64_t *)body);
    free(body);

    unsigned char wh[8];
    *(uint64_t *)wh = htole64_u(handle);

    AfcHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, kMagic, 8);
    h.entire_length = htole64_u(sizeof(AfcHeader) + 8 + len);
    h.this_length = htole64_u(sizeof(AfcHeader) + 8);
    h.packet_num = htole64_u(1);
    h.operation = htole64_u(0x10);
    if (send_all(fd, &h, sizeof(h)) != 0 || send_all(fd, wh, 8) != 0) return -1;
    if (len > 0 && send_all(fd, data, len) != 0) return -1;

    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    int wok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    if (!wok)
        printf("afc_write_status\t%llu\n", (unsigned long long)(bl >= 8 ? le64toh_u(*(uint64_t *)body) : 999));
    free(body);
    if (!wok) return -1;

    *(uint64_t *)wh = htole64_u(handle);
    afc_send(fd, kAfcOpFileClose, wh, 8, 3);
    afc_recv_packet(fd, &op, &body, &bl);
    free(body);
    return 0;
}

static int afc_get_file_info(int fd, const char *path, uint64_t *size_out) {
    size_t plen = strlen(path) + 1;
    if (afc_send(fd, kAfcOpGetFileInfo, path, plen, 0) != 0) return -1;
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    if (op == kAfcOpStatus) {
        printf("afc_get_file_info_status\t%llu\n",
               (unsigned long long)(bl >= 8 ? le64toh_u(*(uint64_t *)body) : 999));
        free(body);
        return -1;
    }
    uint64_t sz = 0;
    const char *s = (const char *)body;
    const char *end = (const char *)body + bl;
    while (s < end && *s) {
        const char *key = s;
        s += strlen(key) + 1;
        if (s >= end || !*s) break;
        const char *val = s;
        s += strlen(val) + 1;
        if (strcmp(key, "st_size") == 0) {
            sz = strtoull(val, NULL, 10);
            printf("afc_info_key\t%s\t%s\n", key, val);
        }
    }
    free(body);
    if (size_out) *size_out = sz;
    return sz > 0 ? 0 : -1;
}

static int afc_open_read(int fd, const char *path, uint64_t *handle_out) {
    size_t plen = strlen(path) + 1;
    unsigned char *open_body = malloc(plen + 8);
    if (!open_body) return -1;
    *(uint64_t *)open_body = htole64_u(kAfcFopenRdonly);
    memcpy(open_body + 8, path, plen);
    if (afc_send(fd, kAfcOpFileOpen, open_body, plen + 8, 0) != 0) {
        free(open_body);
        return -1;
    }
    free(open_body);

    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    if (op != kAfcOpFileOpenRes || bl < 8) {
        printf("afc_open_read_fail\top=%llu\tbl=%zu\n", (unsigned long long)op, bl);
        free(body);
        return -1;
    }
    *handle_out = le64toh_u(*(uint64_t *)body);
    printf("afc_read_handle\t%llu\n", (unsigned long long)*handle_out);
    free(body);
    return 0;
}

static int afc_read_chunk(int fd, uint64_t handle, unsigned char *buf, size_t want, size_t *got_out) {
    unsigned char req[16];
    *(uint64_t *)req = htole64_u(handle);
    *(uint64_t *)(req + 8) = htole64_u(want);
    if (afc_send(fd, kAfcOpFileRead, req, sizeof(req), 0) != 0) return -1;

    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv_packet(fd, &op, &body, &bl) != 0) return -1;
    if (op == kAfcOpStatus) {
        *got_out = 0;
        free(body);
        return 0;
    }
    if (op != kAfcOpData) {
        free(body);
        return -1;
    }
    size_t copy = bl < want ? bl : want;
    memcpy(buf, body, copy);
    *got_out = copy;
    free(body);
    return 0;
}

static int afc_close_handle(int fd, uint64_t handle) {
    unsigned char wh[8];
    *(uint64_t *)wh = htole64_u(handle);
    afc_send(fd, kAfcOpFileClose, wh, 8, 0);
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    afc_recv_packet(fd, &op, &body, &bl);
    free(body);
    return 0;
}

static int afc_read_file(int fd, const char *path, unsigned char **out, size_t *out_len) {
    uint64_t info_size = 0;
    if (afc_get_file_info(fd, path, &info_size) != 0)
        printf("afc_get_file_info\twarn\tcontinuing\n");

    uint64_t handle = 0;
    if (afc_open_read(fd, path, &handle) != 0) return -1;

    size_t cap = info_size ? (size_t)info_size + 64 : 4096;
    size_t len = 0;
    unsigned char *data = malloc(cap);
    if (!data) return -1;

    size_t target = info_size ? (size_t)info_size : cap;
    while (len < target || !info_size) {
        unsigned char chunk[65536];
        size_t want = sizeof(chunk);
        if (info_size && len + want > (size_t)info_size)
            want = (size_t)info_size - len;
        size_t got = 0;
        if (afc_read_chunk(fd, handle, chunk, want, &got) != 0) {
            printf("afc_read_chunk_fail\tat_offset\t%zu\n", len);
            free(data);
            afc_close_handle(fd, handle);
            return -1;
        }
        printf("afc_read_chunk\tgot\t%zu\n", got);
        if (got == 0) break;
        if (len + got > cap) {
            cap = len + got + 4096;
            unsigned char *p = realloc(data, cap);
            if (!p) { free(data); afc_close_handle(fd, handle); return -1; }
            data = p;
        }
        memcpy(data + len, chunk, got);
        len += got;
        if (info_size && len >= (size_t)info_size) break;
        if (!info_size && got < want) break;
    }
    afc_close_handle(fd, handle);
    *out = data;
    *out_len = len;
    if (len == 0) {
        printf("afc_read_file\tzero_bytes\n");
        return -1;
    }
    return 0;
}

static void sha256_hex(const unsigned char *data, size_t len, char *hex_out) {
    unsigned char digest[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(data, (CC_LONG)len, digest);
    for (int i = 0; i < CC_SHA256_DIGEST_LENGTH; i++)
        sprintf(hex_out + i * 2, "%02x", digest[i]);
    hex_out[CC_SHA256_DIGEST_LENGTH * 2] = 0;
}

static int read_local(const char *path, unsigned char **out, size_t *out_len) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    size_t cap = 8192, len = 0;
    unsigned char *data = malloc(cap);
    if (!data) { close(fd); return -1; }
    unsigned char buf[4096];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0) { free(data); close(fd); return -1; }
        if (n == 0) break;
        if (len + (size_t)n > cap) {
            cap = (len + (size_t)n) * 2;
            unsigned char *p = realloc(data, cap);
            if (!p) { free(data); close(fd); return -1; }
            data = p;
        }
        memcpy(data + len, buf, (size_t)n);
        len += (size_t)n;
    }
    close(fd);
    *out = data;
    *out_len = len;
    return 0;
}

static int start_afc(AMDeviceRef dev, int *fd_out) {
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kAfcService, kCFStringEncodingUTF8);
    int fd = -1;
    int rc = AMDeviceStartService ? AMDeviceStartService(dev, svc, &fd, NULL) : -1;
    if (rc != 0 || fd < 0) {
        void *conn = NULL;
        rc = AMDeviceSecureStartService(dev, svc, NULL, &conn);
        fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
        if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    }
    CFRelease(svc);
    if (rc != 0 || fd < 0) return -1;
    *fd_out = fd;
    return 0;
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

static void run_install_check(AMDeviceRef dev, const char *package_path) {
    printf("INSTALL_CHECK_BEGIN\n");
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kInstService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    int fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    if (src != 0 || !conn || fd < 0) {
        printf("INSTALL_CHECK\tfail_start\n");
        if (conn) AMDServiceConnectionInvalidate(conn);
        return;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Install"));
    CFStringRef pp = CFStringCreateWithCString(kCFAllocatorDefault, package_path, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("PackagePath"), pp);
    CFRelease(pp);
    AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    CFRelease(req);

    for (int i = 0; i < 5; i++) {
        CFDictionaryRef resp = NULL;
        if (recv_plist(fd, kTimeoutMs, &resp) != 0) break;
        if (resp) {
            CFTypeRef er = CFDictionaryGetValue(resp, CFSTR("Error"));
            if (er && CFGetTypeID(er) == CFStringGetTypeID()) {
                char buf[128] = {0};
                CFStringGetCString((CFStringRef)er, buf, sizeof(buf), kCFStringEncodingUTF8);
                printf("install_error\t%s\n", buf);
            }
            CFRelease(resp);
        }
    }
    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    printf("INSTALL_CHECK_END\n");
}

static int device_alive(AMDeviceRef dev) {
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = pt != NULL;
    if (pt) CFRelease(pt);
    return ok;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3 && argv[2][0])
        strncpy(ctx.local_path, argv[2], sizeof(ctx.local_path) - 1);
    else
        snprintf(ctx.local_path, sizeof(ctx.local_path),
                 "tools/fixtures/extraction_variants/payload_itunes_sinf.zip");
    if (argc >= 4 && argv[3][0])
        strncpy(ctx.remote_path, argv[3], sizeof(ctx.remote_path) - 1);
    else
        snprintf(ctx.remote_path, sizeof(ctx.remote_path),
                 "PublicStaging/com.luna.probe.integrity.check");

    printf("PROBE_START\tafc_staging_integrity_probe\n");
    printf("local_path\t%s\n", ctx.local_path);
    printf("remote_path\t%s\n", ctx.remote_path);

    unsigned char *local = NULL;
    size_t local_len = 0;
    if (read_local(ctx.local_path, &local, &local_len) != 0) {
        printf("FATAL\tlocal_read_fail\n");
        return 2;
    }
    char local_sha[65];
    sha256_hex(local, local_len, local_sha);
    printf("local_bytes\t%zu\n", local_len);
    printf("local_sha256\t%s\n", local_sha);

    CFMutableDictionaryRef subopts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, subopts);
    CFRelease(subopts);
    if (sub != 0) { free(local); return 3; }
    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) { free(local); printf("FATAL\tno_device\n"); return 4; }

    if (AMDeviceConnect(ctx.matched) != 0) { free(local); return 5; }
    if (AMDeviceStartSession(ctx.matched) != 0) {
        AMDeviceDisconnect(ctx.matched);
        free(local);
        return 6;
    }

    int afc_up = -1;
    if (start_afc(ctx.matched, &afc_up) != 0) {
        printf("FATAL\tafc_start_fail\n");
        goto done;
    }
    printf("AFC_UPLOAD_START\tfd=%d\n", afc_up);

    afc_make_dir(afc_up, "PublicStaging");
    if (afc_upload_file(afc_up, ctx.remote_path, local, local_len) != 0) {
        printf("upload\tfail\n");
        close(afc_up);
        goto done;
    }
    printf("upload\tok\n");
    close(afc_up);

    int afc_rd = -1;
    if (start_afc(ctx.matched, &afc_rd) != 0) {
        printf("FATAL\tafc_read_start_fail\n");
        goto done;
    }
    printf("AFC_READ_START\tfd=%d\n", afc_rd);

    uint64_t remote_info_size = 0;
    if (afc_get_file_info(afc_rd, ctx.remote_path, &remote_info_size) == 0)
        printf("remote_st_size\t%llu\n", (unsigned long long)remote_info_size);
    else
        printf("remote_st_size\t(unavailable)\n");

    unsigned char *remote = NULL;
    size_t remote_len = 0;
    if (afc_read_file(afc_rd, ctx.remote_path, &remote, &remote_len) != 0) {
        printf("readback\tfail\n");
        close(afc_rd);
        goto done;
    }
    close(afc_rd);

    char remote_sha[65];
    sha256_hex(remote, remote_len, remote_sha);
    printf("remote_bytes\t%zu\n", remote_len);
    printf("remote_sha256\t%s\n", remote_sha);

    int size_match = (remote_len == local_len);
    int hash_match = (strcmp(local_sha, remote_sha) == 0);
    int byte_match = (size_match && hash_match && memcmp(local, remote, local_len) == 0);

    printf("local_prefix\t");
    for (size_t i = 0; i < 16 && i < local_len; i++) printf("%02x", local[i]);
    printf("\n");
    printf("remote_prefix\t");
    for (size_t i = 0; i < 16 && i < remote_len; i++) printf("%02x", remote[i]);
    printf("\n");
    if (size_match) {
        for (size_t i = 0; i < local_len; i++) {
            if (local[i] != remote[i]) {
                printf("first_diff_offset\t%zu\tlocal=%02x\tremote=%02x\n", i, local[i], remote[i]);
                break;
            }
        }
    }

    if (byte_match)
        printf("integrity\tPASS\tbit_exact\n");
    else if (hash_match && size_match)
        printf("integrity\tPASS\tsha256_match\n");
    else
        printf("integrity\tFAIL\tsize_match=%d\thash_match=%d\n", size_match, hash_match);

    free(remote);

    if (byte_match)
        run_install_check(ctx.matched, ctx.remote_path);

done:
    free(local);
    printf("FINAL_device_alive\t%s\n", device_alive(ctx.matched) ? "yes" : "no");
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
