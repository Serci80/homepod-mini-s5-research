/*
 * file_relay_crashreporter_test.c
 *
 * Single read-only file_relay source test (one source, one run).
 * Service: com.apple.mobile.file_relay
 * Protocol per libimobiledevice file_relay.c + MobileDevice plist service framing.
 * Source: Network (non-user-database, documented in file_relay.h)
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
#include <zlib.h>

enum { kPlistXml = 100 };
enum { kTimeoutMs = 15000 };
enum { kMaxRecv = 10 * 1024 * 1024 };

static const char *kService = "com.apple.mobile.file_relay";
static const char *kSource = "CrashReporter";
static const char *kKeySources = "Sources";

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
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format) __attribute__((weak_import));
extern int AMDServiceConnectionReceiveMessage(void *conn, CFDictionaryRef *out, int timeout_ms) __attribute__((weak_import));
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

static void log_dict_keys(CFDictionaryRef dict) {
    if (!dict) { printf("response_dict\tnull\n"); return; }
    CFTypeRef st = CFDictionaryGetValue(dict, CFSTR("Status"));
    CFTypeRef er = CFDictionaryGetValue(dict, CFSTR("Error"));
    if (st && CFGetTypeID(st) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)st, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("response_Status\t%s\n", buf);
    }
    if (er && CFGetTypeID(er) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)er, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("response_Error\t%s\n", buf);
    }
    CFIndex n = CFDictionaryGetCount(dict);
    printf("response_keys_count\t%ld\n", (long)n);
    const void **keys = calloc((size_t)n, sizeof(void *));
    if (!keys) return;
    CFDictionaryGetKeysAndValues(dict, keys, NULL);
    for (CFIndex i = 0; i < n; i++) {
        char k[64] = {0};
        if (CFGetTypeID(keys[i]) == CFStringGetTypeID())
            CFStringGetCString((CFStringRef)keys[i], k, sizeof(k), kCFStringEncodingUTF8);
        printf("response_key\t%s\n", k[0] ? k : "(non-string)");
    }
    free(keys);
}

static void print_hex32(const unsigned char *data, size_t len) {
    printf("socket_first32_hex\t");
    size_t n = len < 32 ? len : 32;
    for (size_t i = 0; i < n; i++) printf("%02x", data[i]);
    printf("\n");
}

static uint32_t be32_read(const unsigned char *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void try_parse_framed_plist(const unsigned char *data, size_t len) {
    if (len < 4) {
        printf("framed_plist\tno_data\n");
        return;
    }
    uint32_t flen = be32_read(data);
    printf("framed_plist_len_prefix\t%u\n", flen);
    if (flen == 0 || flen > 1024 * 1024) {
        printf("framed_plist\tinvalid_length\n");
        return;
    }
    if (len < 4 + flen) {
        printf("framed_plist\tincomplete_body_have_%zu_need_%u\n", len - 4, flen);
        return;
    }
    const unsigned char *body = data + 4;
    if (flen >= 8 && memcmp(body, "bplist00", 8) == 0)
        printf("framed_plist_body\tbinary_plist\n");
    else if (flen >= 5 && memcmp(body, "<?xml", 5) == 0)
        printf("framed_plist_body\txml\n");
    else
        printf("framed_plist_body\tother\n");

    CFDataRef cfd = CFDataCreate(kCFAllocatorDefault, body, flen);
    if (!cfd) return;
    CFErrorRef err = NULL;
    CFPropertyListRef plist = CFPropertyListCreateWithData(
        kCFAllocatorDefault, cfd, kCFPropertyListImmutable, NULL, &err);
    CFRelease(cfd);
    if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID()) {
        printf("framed_plist_parse\tok\n");
        log_dict_keys((CFDictionaryRef)plist);
    } else {
        printf("framed_plist_parse\tfailed\n");
    }
    if (err) CFRelease(err);
    if (plist) CFRelease(plist);
}

static size_t diagnose_residual_socket(int fd, int timeout_ms, unsigned char **out_buf) {
    *out_buf = NULL;
    printf("socket_diag_start\tyes\n");
    printf("socket_fd\t%d\n", fd);

    fd_set rfds;
    struct timeval tv0 = {0, 0};
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    int sel0 = select(fd + 1, &rfds, NULL, NULL, &tv0);
    printf("socket_select_immediate\t%d\n", sel0);

    unsigned char chunk[4096];
    ssize_t n = recv(fd, chunk, sizeof(chunk), MSG_DONTWAIT);
    if (n < 0) {
        printf("socket_recv_immediate\terrno_%d\n", errno);
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
            FD_ZERO(&rfds);
            FD_SET(fd, &rfds);
            int selw = select(fd + 1, &rfds, NULL, NULL, &tv);
            printf("socket_select_wait_ms\t%d\tresult\t%d\n", timeout_ms, selw);
            if (selw > 0)
                n = recv(fd, chunk, sizeof(chunk), 0);
            else if (selw == 0) {
                printf("socket_timeout_no_data\tyes\n");
                printf("recv_outcome\ttimeout_no_data\n");
            }
        }
    }

    if (n == 0) {
        printf("socket_eof\tyes\n");
        printf("socket_close_immediate\tyes\n");
        printf("recv_outcome\teof_immediate\n");
        return 0;
    }
    if (n < 0) {
        printf("socket_recv_failed\tyes\n");
        return 0;
    }

    printf("socket_raw_bytes_first_read\t%zd\n", n);
    print_hex32(chunk, (size_t)n);
    try_parse_framed_plist(chunk, (size_t)n);

    size_t cap = 65536, total = (size_t)n;
    unsigned char *buf = malloc(cap);
    if (!buf) return 0;
    memcpy(buf, chunk, (size_t)n);

    struct timeval start, now;
    gettimeofday(&start, NULL);
    while (total < kMaxRecv) {
        gettimeofday(&now, NULL);
        long el = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (el >= timeout_ms) break;
        int rem = timeout_ms - (int)el;
        struct timeval tv = { rem / 1000, (rem % 1000) * 1000 };
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) continue;
        if (total + 8192 > cap) {
            cap *= 2;
            if (cap > kMaxRecv) cap = kMaxRecv;
            unsigned char *nb = realloc(buf, cap);
            if (!nb) break;
            buf = nb;
        }
        ssize_t r = recv(fd, buf + total, cap - total, 0);
        if (r <= 0) {
            if (r == 0) printf("socket_eof_during_drain\tyes\n");
            else printf("socket_recv_drain_err\t%d\n", errno);
            break;
        }
        total += (size_t)r;
    }

    printf("socket_raw_total_bytes\t%zu\n", total);
    *out_buf = buf;
    return total;
}

static size_t recv_binary(int fd, unsigned char **out_buf, int timeout_ms) {
    size_t cap = 65536, total = 0;
    unsigned char *buf = malloc(cap);
    if (!buf) return 0;
    struct timeval start, now;
    gettimeofday(&start, NULL);
    while (total < kMaxRecv) {
        gettimeofday(&now, NULL);
        long el = (now.tv_sec - start.tv_sec) * 1000L + (now.tv_usec - start.tv_usec) / 1000L;
        if (el >= timeout_ms) break;
        int rem = timeout_ms - (int)el;
        struct timeval tv = { rem / 1000, (rem % 1000) * 1000 };
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) continue;
        if (total + 8192 > cap) {
            cap *= 2;
            if (cap > kMaxRecv) cap = kMaxRecv;
            unsigned char *nb = realloc(buf, cap);
            if (!nb) break;
            buf = nb;
        }
        ssize_t n = recv(fd, buf + total, cap - total, 0);
        if (n <= 0) break;
        total += (size_t)n;
    }
    *out_buf = buf;
    return total;
}

static void redact_name(const char *in, char *out, size_t outlen) {
    size_t j = 0;
    for (size_t i = 0; in[i] && j + 1 < outlen; i++) {
        unsigned char c = (unsigned char)in[i];
        int hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (hex) {
            size_t k = i;
            while (in[k] && ((in[k] >= '0' && in[k] <= '9') || (in[k] >= 'a' && in[k] <= 'f') ||
                   (in[k] >= 'A' && in[k] <= 'F') || in[k] == '-')) k++;
            if (k - i >= 8) {
                const char *tag = "[REDACTED]";
                for (const char *p = tag; *p && j + 1 < outlen; p++) out[j++] = *p;
                i = k - 1;
                continue;
            }
        }
        if (c < 32 || c > 126) c = '_';
        out[j++] = (char)c;
    }
    out[j] = '\0';
}

static int scan_cpio_names(const unsigned char *data, size_t len, FILE *name_out, int *count) {
    size_t off = 0;
    while (off + 110 <= len && *count < 200) {
        if (memcmp(data + off, "070701", 6) != 0 && memcmp(data + off, "070702", 6) != 0) break;
        char namebuf[4096];
        size_t name_len = strnlen((const char *)(data + off + 110), sizeof(namebuf) - 1);
        if (name_len == 0 || off + 110 + name_len > len) break;
        memcpy(namebuf, data + off + 110, name_len);
        namebuf[name_len] = '\0';
        char red[512];
        redact_name(namebuf, red, sizeof(red));
        printf("archive_filename\t%s\n", red);
        if (name_out) fprintf(name_out, "%s\n", red);
        (*count)++;
        size_t hdr = 110 + name_len;
        hdr = (hdr + 3) & ~3u;
        unsigned int filesize = 0, namesize = 0;
        memcpy(&namesize, data + off + 94, 4);
        memcpy(&filesize, data + off + 54, 4);
        (void)namesize;
        off += hdr;
        off = (off + filesize + 3) & ~3u;
        if (strcmp(namebuf, "TRAILER!!!") == 0) break;
    }
    return 0;
}

typedef struct {
    unsigned char *out;
    size_t out_len;
    size_t out_cap;
} InflateBuf;

static int inflate_chunk(InflateBuf *ib, const unsigned char *in, size_t in_len, int final) {
    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    if (inflateInit2(&strm, 15 + 16) != Z_OK) return -1;
    strm.next_in = (Bytef *)in;
    strm.avail_in = (uInt)in_len;
    int ret = Z_OK;
    while (ret != Z_STREAM_END && ib->out_len < kMaxRecv) {
        if (ib->out_len + 16384 > ib->out_cap) {
            size_t nc = ib->out_cap ? ib->out_cap * 2 : 131072;
            if (nc > kMaxRecv) nc = kMaxRecv;
            unsigned char *nb = realloc(ib->out, nc);
            if (!nb) { inflateEnd(&strm); return -1; }
            ib->out = nb;
            ib->out_cap = nc;
        }
        strm.next_out = ib->out + ib->out_len;
        strm.avail_out = (uInt)(ib->out_cap - ib->out_len);
        ret = inflate(&strm, final ? Z_FINISH : Z_NO_FLUSH);
        ib->out_len = ib->out_cap - strm.avail_out;
        if (ret == Z_STREAM_END) break;
        if (ret != Z_OK && ret != Z_BUF_ERROR) break;
    }
    inflateEnd(&strm);
    return (ret == Z_STREAM_END || ret == Z_OK) ? 0 : -1;
}

static void describe_magic(const unsigned char *data, size_t len) {
    if (len >= 2 && data[0] == 0x1f && data[1] == 0x8b) {
        printf("magic_bytes\t1f8b\n");
        printf("archive_type\tgzip\n");
        return;
    }
    if (len >= 6 && memcmp(data, "070701", 6) == 0) {
        printf("magic_bytes\t070701\n");
        printf("archive_type\tcpio_newc\n");
        return;
    }
    printf("magic_bytes\t");
    for (size_t i = 0; i < len && i < 8; i++) printf("%02x", data[i]);
    printf("\n");
    printf("archive_type\tunknown\n");
}

int main(int argc, char **argv) {
    const char *name_inventory_path = NULL;
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0]) strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3 && argv[2][0]) name_inventory_path = argv[2];

    FILE *name_out = name_inventory_path ? fopen(name_inventory_path, "w") : NULL;

    printf("PROBE_START\tfile_relay_crashreporter_test\n");
    printf("service\t%s\n", kService);
    printf("source\t%s\n", kSource);
    printf("source_selection_rationale\tlocal_CrashReporter.plist_plus_dual_OSS_lists\n");
    printf("timeout_ms\t%d\n", kTimeoutMs);
    printf("max_recv_bytes\t%d\n", kMaxRecv);
    printf("request_key\t%s\n", kKeySources);
    printf("request_structure\tplist_dict_Sources_array_of_strings\n");
    printf("framing\t4_byte_be_length_prefix_plus_plist_body\n");
    printf("plist_format_send\txml_v1_0\n");

    CFMutableDictionaryRef subopts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, subopts);
    CFRelease(subopts);
    if (sub != 0) { printf("FATAL\tsubscribe\t%d\n", sub); return 3; }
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

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(ctx.matched, svc, NULL, &conn);
    printf("AMDeviceSecureStartService\t%d\n", src);
    if (src != 0 || !conn) {
        CFRelease(svc);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        printf("PROBE_END\trc=%d\n", src);
        return 7;
    }

    CFMutableArrayRef arr = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    CFStringRef srcStr = CFStringCreateWithCString(kCFAllocatorDefault, kSource, kCFStringEncodingUTF8);
    CFArrayAppendValue(arr, srcStr);
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Sources"), arr);

    size_t body_len = 0;
    CFDataRef body = CFPropertyListCreateData(kCFAllocatorDefault, req, kPlistXml, 0, NULL);
    if (body) { body_len = (size_t)CFDataGetLength(body); CFRelease(body); }
    printf("request_wire_body_bytes\t%zu\n", body_len);

    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);
    CFRelease(srcStr);
    CFRelease(arr);

    CFDictionaryRef resp = NULL;
    int recv_rc = AMDServiceConnectionReceiveMessage(conn, &resp, kTimeoutMs);
    printf("receive_message_rc\t%d\n", recv_rc);
    if (recv_rc != 0)
        printf("receive_message_rc_hex\t0x%08x\n", (unsigned int)recv_rc);
    printf("response_plist\t%s\n", resp ? "yes" : "no");
    log_dict_keys(resp);

    int acknowledged = 0;
    if (resp) {
        CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
        if (st && CFGetTypeID(st) == CFStringGetTypeID()) {
            char buf[64] = {0};
            CFStringGetCString((CFStringRef)st, buf, sizeof(buf), kCFStringEncodingUTF8);
            if (strcmp(buf, "Acknowledged") == 0) acknowledged = 1;
        }
        CFRelease(resp);
    }

    size_t bin_len = 0;
    unsigned char *bin = NULL;
    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    if (acknowledged) {
        printf("binary_recv_fd\t%d\n", fd);
        bin_len = recv_binary(fd, &bin, kTimeoutMs);
    } else {
        printf("binary_recv_skipped\tnot_acknowledged\n");
        if (fd >= 0)
            bin_len = diagnose_residual_socket(fd, kTimeoutMs, &bin);
    }

    printf("recv_total_bytes\t%zu\n", bin_len);
    if (bin_len > 0 && bin) {
        describe_magic(bin, bin_len);
        int file_count = 0;
        if (bin_len >= 2 && bin[0] == 0x1f && bin[1] == 0x8b) {
            InflateBuf ib = {0};
            if (inflate_chunk(&ib, bin, bin_len, 1) == 0 && ib.out_len > 0) {
                printf("decompressed_scan_bytes\t%zu\n", ib.out_len);
                printf("inner_archive_type\tcpio_newc_expected\n");
                scan_cpio_names(ib.out, ib.out_len, name_out, &file_count);
                free(ib.out);
            } else {
                printf("decompressed_scan\tfailed\n");
            }
        } else {
            scan_cpio_names(bin, bin_len, name_out, &file_count);
        }
        printf("file_count\t%d\n", file_count);
        free(bin);
    } else {
        printf("file_count\t0\n");
    }

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    if (name_out) fclose(name_out);
    printf("closed_clean\tyes\n");
    printf("PROBE_END\trc=0\n");
    return 0;
}
