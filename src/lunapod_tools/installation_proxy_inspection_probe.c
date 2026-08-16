/*
 * installation_proxy_inspection_probe.c
 * Stage IPA-shaped ZIPs (Payload/...app, no Mach-O) and Install to map inspection errors.
 */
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

enum { kPlistXml = 100, kTimeoutMs = 20000 };

static const char *kInstService = "com.apple.mobile.installation_proxy";
static const char *kAfcService = "com.apple.afc";
static const char *kWatchBundle = "com.luna.probe.inspection";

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
    char fixtures_dir[512];
    AMDeviceRef matched;
    bool done;
} Ctx;

typedef struct {
    const char *label;
    const char *zip_name;
    const char *staging_name;
    bool clientopts_bundle_id;
    const char *client_bundle_override;
    const char *app_type;
} InspectCase;

static const char *kMagic = "CFA6LPAA";
enum {
    kAfcOpStatus = 1, kAfcOpData = 2, kAfcOpMakeDir = 9,
    kAfcOpFileOpen = 0x0d, kAfcOpFileOpenRes = 0x0e,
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
    size_t bl = entire > sizeof(AfcHeader) ? (size_t)(entire - sizeof(AfcHeader)) : 0;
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
    return body && bl >= 8 && le64toh_u(*(uint64_t *)body) == 0;
}

static int afc_make_dir(int fd, const char *path) {
    size_t plen = strlen(path) + 1;
    if (afc_send(fd, kAfcOpMakeDir, path, plen, 0) != 0) return -1;
    uint64_t op = 0;
    unsigned char *body = NULL;
    size_t bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) return -1;
    int ok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    free(body);
    return ok ? 0 : -1;
}

static int afc_upload_file(int fd, const char *remote_path, const unsigned char *data, size_t len) {
    size_t plen = strlen(remote_path) + 1;
    unsigned char *open_body = malloc(plen + 8);
    if (!open_body) return -1;
    *(uint64_t *)open_body = htole64_u(3);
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
    h.operation = htole64_u(kAfcOpFileWrite);
    if (send_all(fd, &h, sizeof(h)) != 0 || send_all(fd, wh, 8) != 0) return -1;
    if (len > 0 && send_all(fd, data, len) != 0) return -1;

    op = 0; body = NULL; bl = 0;
    if (afc_recv(fd, &op, &body, &bl) != 0) return -1;
    int wok = (op == kAfcOpStatus && afc_status_ok(body, bl));
    free(body);
    if (!wok) return -1;

    *(uint64_t *)wh = htole64_u(handle);
    afc_send(fd, kAfcOpFileClose, wh, 8, 3);
    op = 0; body = NULL; bl = 0;
    afc_recv(fd, &op, &body, &bl);
    free(body);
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

static void cf_print(CFTypeRef v, const char *label) {
    if (!v || CFGetTypeID(v) != CFStringGetTypeID()) return;
    char buf[1024] = {0};
    CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
    printf("%s\t%s\n", label, buf);
}

static void cf_print_number(CFTypeRef v, const char *label) {
    if (!v || CFGetTypeID(v) != CFNumberGetTypeID()) return;
    int n = 0;
    CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &n);
    printf("%s\t%d\n", label, n);
}

static void dump_response_keys(CFDictionaryRef resp, int page) {
    if (!resp) return;
    CFIndex n = CFDictionaryGetCount(resp);
    CFStringRef *keys = calloc((size_t)n, sizeof(CFStringRef));
    CFTypeRef *vals = calloc((size_t)n, sizeof(CFTypeRef));
    if (!keys || !vals) {
        free(keys);
        free(vals);
        return;
    }
    CFDictionaryGetKeysAndValues(resp, (const void **)keys, vals);
    for (CFIndex i = 0; i < n; i++) {
        char kbuf[128] = {0};
        CFStringGetCString(keys[i], kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
        CFTypeRef v = vals[i];
        if (CFGetTypeID(v) == CFStringGetTypeID()) {
            char vbuf[512] = {0};
            CFStringGetCString((CFStringRef)v, vbuf, sizeof(vbuf), kCFStringEncodingUTF8);
            printf("response_kv\tpage=%d\tkey=%s\ttype=string\tval=%s\n", page, kbuf, vbuf);
        } else if (CFGetTypeID(v) == CFNumberGetTypeID()) {
            int num = 0;
            CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &num);
            printf("response_kv\tpage=%d\tkey=%s\ttype=number\tval=%d\n", page, kbuf, num);
        } else {
            printf("response_kv\tpage=%d\tkey=%s\ttype=other\n", page, kbuf);
        }
    }
    free(keys);
    free(vals);
}

static int browse_has_bundle(AMDeviceRef dev, const char *bundle) {
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kInstService, kCFStringEncodingUTF8);
    void *conn = NULL;
    AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    if (!conn) return 0;
    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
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

    int found = 0;
    for (int i = 0; i < 30 && fd >= 0; i++) {
        CFDictionaryRef resp = NULL;
        if (recv_plist(fd, kTimeoutMs, &resp) != 0) break;
        CFTypeRef list = resp ? CFDictionaryGetValue(resp, CFSTR("CurrentList")) : NULL;
        if (list && CFGetTypeID(list) == CFArrayGetTypeID()) {
            CFIndex n = CFArrayGetCount((CFArrayRef)list);
            for (CFIndex j = 0; j < n; j++) {
                CFTypeRef item = CFArrayGetValueAtIndex((CFArrayRef)list, j);
                if (!item || CFGetTypeID(item) != CFDictionaryGetTypeID()) continue;
                CFTypeRef bid = CFDictionaryGetValue((CFDictionaryRef)item, CFSTR("CFBundleIdentifier"));
                char buf[128] = {0};
                if (bid && CFGetTypeID(bid) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)bid, buf, sizeof(buf), kCFStringEncodingUTF8);
                if (strcmp(buf, bundle) == 0) found = 1;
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
    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    return found;
}

static int run_install(AMDeviceRef dev, const char *label, const char *package_path,
                       bool with_client_bundle, const char *client_bundle, const char *app_type) {
    printf("INSTALL_BEGIN\t%s\n", label);
    printf("package_path\t%s\n", package_path);
    printf("application_type\t%s\n", app_type ? app_type : "(none)");
    if (with_client_bundle)
        printf("client_bundle\t%s\n", client_bundle ? client_bundle : kWatchBundle);

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kInstService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    int fd = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    if (src != 0 || !conn || fd < 0) {
        if (conn) AMDServiceConnectionInvalidate(conn);
        printf("INSTALL_END\tfail_start\n");
        return -1;
    }

    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Install"));
    CFStringRef pp = CFStringCreateWithCString(kCFAllocatorDefault, package_path, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("PackagePath"), pp);
    CFRelease(pp);
    if (with_client_bundle) {
        CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
            kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        const char *bid_str = client_bundle && client_bundle[0] ? client_bundle : kWatchBundle;
        CFStringRef bid = CFStringCreateWithCString(kCFAllocatorDefault, bid_str, kCFStringEncodingUTF8);
        CFDictionarySetValue(opts, CFSTR("CFBundleIdentifier"), bid);
        CFRelease(bid);
        CFDictionarySetValue(opts, CFSTR("ApplicationType"), CFSTR("User"));
        if (app_type && app_type[0]) {
            CFStringRef at = CFStringCreateWithCString(kCFAllocatorDefault, app_type, kCFStringEncodingUTF8);
            CFDictionarySetValue(opts, CFSTR("ApplicationType"), at);
            CFRelease(at);
        }
        CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
        CFRelease(opts);
    }
    AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    CFRelease(req);

    char final_status[64] = {0};
    char final_error[128] = {0};
    char detailed[512] = {0};
    char err_desc[512] = {0};
    int pages = 0;
    int recv_rc = 0;
    for (int i = 0; i < 25; i++) {
        CFDictionaryRef resp = NULL;
        recv_rc = recv_plist(fd, kTimeoutMs, &resp);
        if (recv_rc != 0) {
            printf("response_recv_rc\t%d\tpage=%d\n", recv_rc, pages + 1);
            break;
        }
        pages++;
        printf("response_page\t%d\n", pages);
        if (resp) {
            dump_response_keys(resp, pages);
            cf_print(CFDictionaryGetValue(resp, CFSTR("Status")), "response_Status");
            cf_print(CFDictionaryGetValue(resp, CFSTR("Error")), "response_Error");
            cf_print(CFDictionaryGetValue(resp, CFSTR("DetailedError")), "response_DetailedError");
            cf_print(CFDictionaryGetValue(resp, CFSTR("ErrorDescription")), "response_ErrorDescription");
            cf_print_number(CFDictionaryGetValue(resp, CFSTR("PercentComplete")), "response_PercentComplete");
            CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
            CFTypeRef er = CFDictionaryGetValue(resp, CFSTR("Error"));
            CFTypeRef det = CFDictionaryGetValue(resp, CFSTR("DetailedError"));
            CFTypeRef ed = CFDictionaryGetValue(resp, CFSTR("ErrorDescription"));
            if (st && CFGetTypeID(st) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)st, final_status, sizeof(final_status), kCFStringEncodingUTF8);
            if (er && CFGetTypeID(er) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)er, final_error, sizeof(final_error), kCFStringEncodingUTF8);
            if (det && CFGetTypeID(det) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)det, detailed, sizeof(detailed), kCFStringEncodingUTF8);
            if (ed && CFGetTypeID(ed) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)ed, err_desc, sizeof(err_desc), kCFStringEncodingUTF8);
            CFRelease(resp);
        }
        if (final_error[0]) break;
        if (final_status[0] && strcmp(final_status, "Complete") == 0) break;
    }
    printf("response_pages_total\t%d\n", pages);
    printf("final_status\t%s\n", final_status[0] ? final_status : "(none)");
    printf("final_error\t%s\n", final_error[0] ? final_error : "(none)");
    if (detailed[0]) printf("final_detailed\t%s\n", detailed);
    if (err_desc[0]) printf("final_error_description\t%s\n", err_desc);

    int installed = browse_has_bundle(dev, kWatchBundle);
    printf("browse_has_target\t%s\n", installed ? "yes" : "no");

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    printf("INSTALL_END\t%s\n", label);
    return installed ? 1 : 0;
}

static int read_file(const char *path, unsigned char **out, size_t *out_len) {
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

static int device_alive(AMDeviceRef dev) {
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = pt != NULL;
    if (pt) CFRelease(pt);
    return ok;
}

static int run_case(AMDeviceRef dev, const Ctx *ctx, const InspectCase *c) {
    char local_path[768];
    char staging_path[256];
    snprintf(local_path, sizeof(local_path), "%s/%s", ctx->fixtures_dir, c->zip_name);
    snprintf(staging_path, sizeof(staging_path), "PublicStaging/%s", c->staging_name);

    printf("CASE_BEGIN\t%s\n", c->label);
    printf("fixture\t%s\n", local_path);
    printf("staging\t%s\n", staging_path);

    int afc_fd = -1;
    if (start_afc(dev, &afc_fd) != 0) {
        printf("CASE_END\tfail_afc\n");
        return -1;
    }
    afc_make_dir(afc_fd, "PublicStaging");

    unsigned char *payload = NULL;
    size_t payload_len = 0;
    if (read_file(local_path, &payload, &payload_len) != 0) {
        close(afc_fd);
        printf("CASE_END\tfail_read_fixture\n");
        return -1;
    }
    printf("zip_bytes\t%zu\n", payload_len);
    int up = afc_upload_file(afc_fd, staging_path, payload, payload_len);
    free(payload);
    close(afc_fd);
    printf("afc_upload\t%s\n", up == 0 ? "ok" : "fail");
    if (up != 0) {
        printf("CASE_END\tfail_upload\n");
        return -1;
    }

    int persisted = run_install(dev, c->label, staging_path, c->clientopts_bundle_id,
                                c->client_bundle_override, c->app_type);
    printf("CASE_END\t%s\tpersisted=%s\n", c->label, persisted ? "yes" : "no");
    return persisted;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3 && argv[2][0])
        strncpy(ctx.fixtures_dir, argv[2], sizeof(ctx.fixtures_dir) - 1);
    else
        snprintf(ctx.fixtures_dir, sizeof(ctx.fixtures_dir), "tools/fixtures/inspection");

    static const InspectCase cases[] = {
        /* Phase 2 — post AFC-fix, target inspection errors */
        { "no_bundle_id_no_client", "no_bundle_id.zip", "com.luna.probe.inspection.nobid_nc", false, NULL, "System" },
        { "no_bundle_id_with_client", "no_bundle_id.zip", "com.luna.probe.inspection.nobid_wc", true, NULL, "System" },
        { "empty_bundle_id", "empty_bundle_id.zip", "com.luna.probe.inspection.emptybid", true, NULL, "System" },
        { "no_exec_key", "no_exec_key.zip", "com.luna.probe.inspection.noexeckey2", true, NULL, "System" },
        { "no_executable", "no_executable.zip", "com.luna.probe.inspection.noexec2", true, NULL, "System" },
        { "malformed_plist", "malformed_plist.zip", "com.luna.probe.inspection.badplist", true, NULL, "System" },
        { "not_dot_app", "not_dot_app.zip", "com.luna.probe.inspection.notapp", true, NULL, "System" },
        { "resources_folder", "resources_folder.zip", "com.luna.probe.inspection.resources", true, NULL, "System" },
        { "no_payload_dir", "no_payload_dir.zip", "com.luna.probe.inspection.nopayload", true, NULL, "System" },
        { "empty_app", "empty_app.zip", "com.luna.probe.inspection.empty2", true, NULL, "System" },
        { "appletvos_no_exec", "appletvos_no_exec.zip", "com.luna.probe.inspection.appletvos2", true, NULL, "System" },
        { "zero_byte_exec", "zero_byte_exec.zip", "com.luna.probe.inspection.zerobyte", true, NULL, "System" },
        { "bundle_id_integer", "bundle_id_integer.zip", "com.luna.probe.inspection.badtype", true, NULL, "System" },
        { "no_bundle_id_user_noclient", "no_bundle_id.zip", "com.luna.probe.inspection.nobid_user", false, NULL, "User" },
        /* Phase 3 — deeper inspection triggers */
        { "no_bundle_id_reachable", "no_bundle_id_reachable.zip", "com.luna.probe.inspection.nobid_reach", false, NULL, "System" },
        { "bundle_id_mismatch", "zero_byte_exec.zip", "com.luna.probe.inspection.bid_mismatch", true, "com.luna.probe.mismatch", "System" },
        { "iphone_only_platform", "iphone_only.zip", "com.luna.probe.inspection.iphoneonly", true, NULL, "System" },
        { "exec_is_directory", "exec_is_directory.zip", "com.luna.probe.inspection.execdir", true, NULL, "System" },
        { "two_apps_payload", "two_apps.zip", "com.luna.probe.inspection.twoapps", true, NULL, "System" },
        { "codesign_folder", "codesign_folder.zip", "com.luna.probe.inspection.codesign", true, NULL, "System" },
        { "uid_family_iphone", "uid_family_iphone.zip", "com.luna.probe.inspection.uidiphone", true, NULL, "System" },
    };

    printf("PROBE_START\tinstallation_proxy_inspection_probe\n");
    printf("fixtures_dir\t%s\n", ctx.fixtures_dir);
    printf("watch_bundle\t%s\n", kWatchBundle);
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

    int before = browse_has_bundle(ctx.matched, kWatchBundle);
    printf("browse_before\t%s\n", before ? "yes" : "no");

    int persisted = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
        if (run_case(ctx.matched, &ctx, &cases[i]) > 0) persisted++;

    int after = browse_has_bundle(ctx.matched, kWatchBundle);
    printf("browse_after\t%s\n", after ? "yes" : "no");
    printf("FINAL_persisted_installs\t%d\n", persisted);
    printf("FINAL_device_alive\t%s\n", device_alive(ctx.matched) ? "yes" : "no");

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return persisted ? 2 : 0;
}
