/*
 * installation_proxy_staged_probe.c
 * AFC staging (minimal dummy zip) + Install/Uninstall with Browse before/after.
 * No real IPA; maps error chain past MissingPackagePath.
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

enum { kPlistXml = 100, kTimeoutMs = 15000 };

static const char *kInstService = "com.apple.mobile.installation_proxy";
static const char *kAfcService = "com.apple.afc";
static const char *kStagingRel = "PublicStaging/com.luna.probe.dummy";
static const char *kBundleId = "com.luna.probe.dummy";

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
    char payload_path[512];
    AMDeviceRef matched;
    bool done;
} Ctx;

static const char *kMagic = "CFA6LPAA";
enum {
    kAfcOpStatus = 1, kAfcOpData = 2, kAfcOpReadDir = 3,
    kAfcOpMakeDir = 9, kAfcOpFileOpen = 0x0d, kAfcOpFileOpenRes = 0x0e,
    kAfcOpFileWrite = 0x10, kAfcOpFileClose = 0x14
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

static int afc_recv(int fd, uint64_t *op_out, unsigned char **body_out, size_t *body_len_out) {
    *body_out = NULL;
    *body_len_out = 0;
    AfcHeader rh;
    if (recv_all(fd, &rh, sizeof(rh), 5000) != 0) return -1;
    uint64_t op = le64toh_u(rh.operation);
    uint64_t entire = le64toh_u(rh.entire_length);
    if (op_out) *op_out = op;
    size_t bl = 0;
    if (entire > sizeof(AfcHeader)) bl = (size_t)(entire - sizeof(AfcHeader));
    if (bl > 0) {
        unsigned char *body = malloc(bl + 1);
        if (!body) return -1;
        if (recv_all(fd, body, bl, 5000) != 0) { free(body); return -1; }
        body[bl] = 0;
        *body_out = body;
        *body_len_out = bl;
    }
    return 0;
}

static int afc_status_ok(unsigned char *body, size_t bl) {
    if (!body || bl < 8) return 0;
    return le64toh_u(*(uint64_t *)body) == 0;
}

static void afc_list_dir(int fd, const char *path, const char *label) {
    printf("AFC_LIST_BEGIN\t%s\tpath=%s\n", label, path);
    size_t plen = strlen(path) + 1;
    if (afc_send(fd, kAfcOpReadDir, path, plen, 0) != 0) {
        printf("AFC_LIST_END\tfail_send\n");
        return;
    }
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) {
        printf("AFC_LIST_END\tfail_recv\n");
        return;
    }
    printf("afc_op\t%llu\n", (unsigned long long)op);
    if (op == kAfcOpStatus) {
        printf("afc_status\t%llu\n", (unsigned long long)(bl >= 8 ? le64toh_u(*(uint64_t *)body) : 999));
        free(body);
        printf("AFC_LIST_END\tstatus\n");
        return;
    }
    int n = 0;
    for (size_t i = 0; i < bl; i++)
        if (body[i] == '\0' && i > 0 && body[i - 1] != '\0') n++;
    if (bl > 0 && body[bl - 1] == '\0') n++;
    printf("afc_entries\t%d\n", n);
    const char *s = (const char *)body;
    for (int i = 0; i < 16 && s < (const char *)body + bl && *s; i++) {
        printf("afc_entry\t%s\n", s);
        s += strlen(s) + 1;
    }
    free(body);
    printf("AFC_LIST_END\tok\n");
}

static int afc_make_dir(int fd, const char *path) {
    size_t plen = strlen(path) + 1;
    if (afc_send(fd, kAfcOpMakeDir, path, plen, 0) != 0) return -1;
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) return -1;
    int ok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    printf("afc_make_dir\t%s\tok=%d\tcode=%llu\n", path, ok,
           (unsigned long long)(bl >= 8 ? le64toh_u(*(uint64_t *)body) : 999));
    free(body);
    return ok ? 0 : -1;
}

static int afc_upload_file(int fd, const char *remote_path, const unsigned char *data, size_t len) {
    size_t plen = strlen(remote_path) + 1;
    unsigned char *open_body = malloc(plen + 8);
    if (!open_body) return -1;
    *(uint64_t *)open_body = htole64_u(3); /* WRONLY */
    memcpy(open_body + 8, remote_path, plen);
    if (afc_send(fd, kAfcOpFileOpen, open_body, plen + 8, 0) != 0) {
        free(open_body);
        return -1;
    }
    free(open_body);

    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) return -1;
    if (op != kAfcOpFileOpenRes || bl < 8) {
        printf("afc_open_fail\top=%llu\tbl=%zu\n", (unsigned long long)op, bl);
        free(body);
        return -1;
    }
    uint64_t handle = le64toh_u(*(uint64_t *)body);
    free(body);
    printf("afc_open_handle\t%llu\n", (unsigned long long)handle);

    unsigned char wh[8];
    *(uint64_t *)wh = htole64_u(handle);
    AfcHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, kMagic, 8);
    h.entire_length = htole64_u(sizeof(AfcHeader) + 8 + len);
    h.this_length = htole64_u(sizeof(AfcHeader) + 8);
    h.packet_num = htole64_u(1);
    h.operation = htole64_u(kAfcOpFileWrite);
    if (send_all(fd, &h, sizeof(h)) != 0 || send_all(fd, wh, 8) != 0) return -1;
    if (len > 0 && send_all(fd, data, len) != 0) return -1;

    op = 0; body = NULL; bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) {
        printf("afc_write_status_recv\tfail\n");
        return -1;
    }
    int wok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    printf("afc_write\tbytes=%zu\tok=%d\n", len, wok);
    free(body);
    if (!wok) return -1;

    *(uint64_t *)wh = htole64_u(handle);
    if (afc_send(fd, kAfcOpFileClose, wh, 8, 3) != 0) {
        printf("afc_close_send\tfail\n");
        return 0; /* write succeeded; close best-effort */
    }
    for (int attempt = 0; attempt < 3; attempt++) {
        op = 0; body = NULL; bl = 0;
        if (afc_recv(fd, &op, &body, &bl) != 0) {
            printf("afc_close_recv\tattempt=%d\tfail\n", attempt);
            free(body);
            continue;
        }
        int cok = (op == kAfcOpStatus && afc_status_ok(body, bl));
        printf("afc_close\tok=%d\top=%llu\n", cok, (unsigned long long)op);
        free(body);
        return 0;
    }
    printf("afc_close\twarn\twrite_ok_close_unconfirmed\n");
    return 0;
}

static int start_afc(AMDeviceRef dev, int *fd_out, const char *via) {
    *fd_out = -1;
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kAfcService, kCFStringEncodingUTF8);
    int fd = -1;
    int rc = -1;
    if (strcmp(via, "StartService") == 0 && AMDeviceStartService) {
        rc = AMDeviceStartService(dev, svc, &fd, NULL);
        printf("AFC_START\tStartService\trc=%d\tfd=%d\n", rc, fd);
    } else {
        void *conn = NULL;
        rc = AMDeviceSecureStartService(dev, svc, NULL, &conn);
        fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
        printf("AFC_START\tSecureStart\trc=%d\tfd=%d\n", rc, fd);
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

static void dump_request_xml(CFDictionaryRef req) {
    CFDataRef xml = CFPropertyListCreateData(kCFAllocatorDefault, req, kCFPropertyListXMLFormat_v1_0, 0, NULL);
    if (!xml) return;
    const UInt8 *p = CFDataGetBytePtr(xml);
    CFIndex n = CFDataGetLength(xml);
    printf("request_xml_begin\n");
    fwrite(p, 1, (size_t)n, stdout);
    printf("\nrequest_xml_end\n");
    CFRelease(xml);
}

static void cf_print(CFTypeRef v, const char *label) {
    if (!v) return;
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        char buf[512] = {0};
        CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("%s\t%s\n", label, buf);
    }
}

static int start_inst(AMDeviceRef dev, void **conn_out, int *fd_out) {
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kInstService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int rc = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    *conn_out = conn;
    *fd_out = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    return rc;
}

static void close_inst(void *conn) {
    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
}

static int browse_count(AMDeviceRef dev, const char *label, bool check_dummy) {
    void *conn = NULL;
    int fd = -1;
    int src = start_inst(dev, &conn, &fd);
    printf("BROWSE_BEGIN\t%s\tSecureStart=%d\n", label, src);
    if (src != 0 || !conn || fd < 0) {
        close_inst(conn);
        printf("BROWSE_END\tfail\n");
        return -1;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Browse"));
    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("ApplicationType"), CFSTR("Any"));
    CFMutableArrayRef attrs = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    CFArrayAppendValue(attrs, CFSTR("CFBundleIdentifier"));
    CFDictionarySetValue(opts, CFSTR("ReturnAttributes"), attrs);
    CFRelease(attrs);
    CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
    CFRelease(opts);
    AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    CFRelease(req);

    int total = 0;
    int found_dummy = 0;
    for (int i = 0; i < 30; i++) {
        CFDictionaryRef resp = NULL;
        if (recv_plist(fd, kTimeoutMs, &resp) != 0) break;
        CFTypeRef list = resp ? CFDictionaryGetValue(resp, CFSTR("CurrentList")) : NULL;
        if (list && CFGetTypeID(list) == CFArrayGetTypeID()) {
            CFIndex n = CFArrayGetCount((CFArrayRef)list);
            total += (int)n;
            for (CFIndex j = 0; j < n; j++) {
                CFTypeRef item = CFArrayGetValueAtIndex((CFArrayRef)list, j);
                if (!item || CFGetTypeID(item) != CFDictionaryGetTypeID()) continue;
                CFTypeRef bid = CFDictionaryGetValue((CFDictionaryRef)item, CFSTR("CFBundleIdentifier"));
                char buf[128] = {0};
                if (bid && CFGetTypeID(bid) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)bid, buf, sizeof(buf), kCFStringEncodingUTF8);
                if (buf[0]) printf("browse_app\t%s\n", buf);
                if (check_dummy && strcmp(buf, kBundleId) == 0) found_dummy = 1;
            }
        }
        char status[64] = {0};
        if (resp) {
            CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
            if (st && CFGetTypeID(st) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)st, status, sizeof(status), kCFStringEncodingUTF8);
            CFRelease(resp);
        }
        if (status[0] && strcmp(status, "Complete") == 0) break;
    }
    printf("browse_total\t%d\n", total);
    printf("browse_has_dummy\t%s\n", found_dummy ? "yes" : "no");
    close_inst(conn);
    printf("BROWSE_END\t%s\n", label);
    return found_dummy;
}

static void run_inst_command(AMDeviceRef dev, const char *label, const char *command,
                             const char *package_path, const char *app_id) {
    printf("INST_CMD_BEGIN\t%s\n", label);
    void *conn = NULL;
    int fd = -1;
    int src = start_inst(dev, &conn, &fd);
    printf("SecureStart_rc\t%d\n", src);
    if (src != 0 || !conn || fd < 0) {
        close_inst(conn);
        printf("INST_CMD_END\tfail\n");
        return;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, command, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("Command"), cmd);
    CFRelease(cmd);
    if (package_path && package_path[0]) {
        CFStringRef pp = CFStringCreateWithCString(kCFAllocatorDefault, package_path, kCFStringEncodingUTF8);
        CFDictionarySetValue(req, CFSTR("PackagePath"), pp);
        CFRelease(pp);
        CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
            kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CFStringRef bid = CFStringCreateWithCString(kCFAllocatorDefault, kBundleId, kCFStringEncodingUTF8);
        CFDictionarySetValue(opts, CFSTR("CFBundleIdentifier"), bid);
        CFRelease(bid);
        CFDictionarySetValue(opts, CFSTR("ApplicationType"), CFSTR("User"));
        CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
        CFRelease(opts);
    }
    if (app_id && app_id[0]) {
        CFStringRef aid = CFStringCreateWithCString(kCFAllocatorDefault, app_id, kCFStringEncodingUTF8);
        CFDictionarySetValue(req, CFSTR("ApplicationIdentifier"), aid);
        CFRelease(aid);
    }
    dump_request_xml(req);
    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    char final_status[64] = {0};
    char final_error[128] = {0};
    int pages = 0;
    if (send_rc == 0) {
        for (int i = 0; i < 20; i++) {
            CFDictionaryRef resp = NULL;
            int rr = recv_plist(fd, kTimeoutMs, &resp);
            printf("receive_socket_rc\t%d\n", rr);
            if (rr != 0) break;
            pages++;
            printf("response_page\t%d\n", pages);
            if (resp) {
                cf_print(CFDictionaryGetValue(resp, CFSTR("Status")), "response_Status");
                cf_print(CFDictionaryGetValue(resp, CFSTR("Error")), "response_Error");
                cf_print(CFDictionaryGetValue(resp, CFSTR("DetailedError")), "response_DetailedError");
                CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
                CFTypeRef er = CFDictionaryGetValue(resp, CFSTR("Error"));
                if (st && CFGetTypeID(st) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)st, final_status, sizeof(final_status), kCFStringEncodingUTF8);
                if (er && CFGetTypeID(er) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)er, final_error, sizeof(final_error), kCFStringEncodingUTF8);
                CFRelease(resp);
            }
            if (final_error[0]) break;
            if (final_status[0] && strcmp(final_status, "Complete") == 0) break;
        }
    }
    printf("response_pages\t%d\n", pages);
    printf("final_status\t%s\n", final_status[0] ? final_status : "(none)");
    printf("final_error\t%s\n", final_error[0] ? final_error : "(none)");
    close_inst(conn);
    printf("INST_CMD_END\t%s\n", label);
}

static int device_alive(AMDeviceRef dev) {
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = pt != NULL;
    if (pt) CFRelease(pt);
    return ok;
}

static int read_payload(const char *path, unsigned char **out, size_t *out_len) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    unsigned char buf[4096];
    size_t cap = 4096, len = 0;
    unsigned char *data = malloc(cap);
    if (!data) { close(fd); return -1; }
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

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3 && argv[2][0])
        strncpy(ctx.payload_path, argv[2], sizeof(ctx.payload_path) - 1);
    else
        snprintf(ctx.payload_path, sizeof(ctx.payload_path), "%s", "tools/fixtures/luna_probe_dummy.zip");

    printf("PROBE_START\tinstallation_proxy_staged_probe\n");
    printf("staging_path\t%s\n", kStagingRel);
    printf("payload_path\t%s\n", ctx.payload_path);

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

    /* Phase 0: baseline browse */
    browse_count(ctx.matched, "before_all", true);

    /* Phase 1: AFC staging */
    int afc_fd = -1;
    const char *afc_via = AMDeviceStartService ? "StartService" : "SecureStart";
    if (start_afc(ctx.matched, &afc_fd, afc_via) != 0 && AMDeviceStartService) {
        afc_via = "SecureStart";
        start_afc(ctx.matched, &afc_fd, afc_via);
    }
    printf("afc_via\t%s\n", afc_via);

    int staged = 0;
    if (afc_fd >= 0) {
        afc_list_dir(afc_fd, "/", "afc_root");
        afc_list_dir(afc_fd, "PublicStaging", "afc_staging_before");
        afc_make_dir(afc_fd, "PublicStaging");
        unsigned char *payload = NULL;
        size_t payload_len = 0;
        if (read_payload(ctx.payload_path, &payload, &payload_len) == 0) {
            printf("payload_bytes\t%zu\n", payload_len);
            if (afc_upload_file(afc_fd, kStagingRel, payload, payload_len) == 0)
                staged = 1;
            free(payload);
        } else {
            printf("payload_read\tfail\tpath=%s\n", ctx.payload_path);
        }
        afc_list_dir(afc_fd, "PublicStaging", "afc_staging_after");
        close(afc_fd);
    } else {
        printf("AFC_PHASE\tskipped_no_fd\n");
    }
    printf("staged\t%s\n", staged ? "yes" : "no");

    /* Phase 2: Install — after AFC staging if upload succeeded, else control without file */
    if (staged)
        run_inst_command(ctx.matched, "Install_after_staging", "Install", kStagingRel, NULL);
    else
        run_inst_command(ctx.matched, "Install_no_staging_control", "Install", kStagingRel, NULL);

    browse_count(ctx.matched, "after_install", true);

    /* Phase 3: Uninstall dummy with browse bookends */
    browse_count(ctx.matched, "before_uninstall", true);
    run_inst_command(ctx.matched, "Uninstall_dummy", "Uninstall", NULL, kBundleId);
    browse_count(ctx.matched, "after_uninstall", true);

    printf("FINAL_device_alive\t%s\n", device_alive(ctx.matched) ? "yes" : "no");
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
