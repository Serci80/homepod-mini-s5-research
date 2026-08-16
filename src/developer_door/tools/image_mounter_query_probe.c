/*
 * image_mounter_query_probe.c
 * Read-only mobile_image_mounter queries — no MountImage, no Upload, no Restore.
 * Commands per libimobiledevice mobile_image_mounter.c:
 *   QueryDeveloperModeStatus, LookupImage, QueryNonce,
 *   QueryPersonalizationIdentifiers, QueryPersonalizationManifest, QueryCryptexNonce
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

static const char *kService = "com.apple.mobile.mobile_image_mounter";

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

static void log_data_field(const char *label, CFTypeRef v) {
    if (!v || CFGetTypeID(v) != CFDataGetTypeID()) return;
    CFIndex len = CFDataGetLength((CFDataRef)v);
    printf("response_%s_length\t%ld\n", label, (long)len);
    if (len <= 0) return;
    const UInt8 *p = CFDataGetBytePtr((CFDataRef)v);
    printf("response_%s_hex_prefix\t", label);
    CFIndex n = len < 32 ? len : 32;
    for (CFIndex i = 0; i < n; i++) printf("%02x", p[i]);
    if (len > 32) printf("...");
    printf("\n");
}

static void log_dict(CFDictionaryRef dict) {
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    const char *keys[] = {
        "Status", "Error", "DetailedError", "DeveloperModeStatus",
        "PersonalizationNonce", "ImageSignature", NULL
    };
    for (int i = 0; keys[i]; i++) {
        CFStringRef k = CFStringCreateWithCString(kCFAllocatorDefault, keys[i], kCFStringEncodingUTF8);
        CFTypeRef v = CFDictionaryGetValue(dict, k);
        if (v && CFGetTypeID(v) == CFStringGetTypeID()) {
            char buf[256] = {0};
            CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
            printf("response_%s\t%s\n", keys[i], buf);
        } else if (v && CFGetTypeID(v) == CFBooleanGetTypeID()) {
            printf("response_%s\t%s\n", keys[i], CFBooleanGetValue((CFBooleanRef)v) ? "true" : "false");
        } else if (v && CFGetTypeID(v) == CFDataGetTypeID()) {
            log_data_field(keys[i], v);
        }
        CFRelease(k);
    }

    CFTypeRef ids = CFDictionaryGetValue(dict, CFSTR("PersonalizationIdentifiers"));
    if (ids && CFGetTypeID(ids) == CFDictionaryGetTypeID()) {
        CFDictionaryRef idict = (CFDictionaryRef)ids;
        CFIndex n = CFDictionaryGetCount(idict);
        printf("response_PersonalizationIdentifiers_count\t%ld\n", (long)n);
        const void **karr = calloc((size_t)n, sizeof(void *));
        const void **varr = calloc((size_t)n, sizeof(void *));
        if (karr && varr) {
            CFDictionaryGetKeysAndValues(idict, karr, varr);
            for (CFIndex i = 0; i < n; i++) {
                char kb[128] = {0};
                if (CFGetTypeID(karr[i]) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)karr[i], kb, sizeof(kb), kCFStringEncodingUTF8);
                printf("response_PersonalizationIdentifiers_key\t%s\n", kb[0] ? kb : "(non-string)");
                if (varr[i] && CFGetTypeID(varr[i]) == CFStringGetTypeID()) {
                    char vb[256] = {0};
                    CFStringGetCString((CFStringRef)varr[i], vb, sizeof(vb), kCFStringEncodingUTF8);
                    printf("response_PersonalizationIdentifiers_value\t%s\n", vb);
                } else if (varr[i] && CFGetTypeID(varr[i]) == CFDataGetTypeID()) {
                    log_data_field("PersonalizationIdentifiers_entry", varr[i]);
                }
            }
        }
        free(karr);
        free(varr);
    }

    CFIndex n = CFDictionaryGetCount(dict);
    printf("response_key_count\t%ld\n", (long)n);
    const void **karr = calloc((size_t)n, sizeof(void *));
    if (!karr) return;
    CFDictionaryGetKeysAndValues(dict, karr, NULL);
    for (CFIndex i = 0; i < n; i++) {
        char kb[128] = {0};
        if (CFGetTypeID(karr[i]) == CFStringGetTypeID())
            CFStringGetCString((CFStringRef)karr[i], kb, sizeof(kb), kCFStringEncodingUTF8);
        printf("response_key\t%s\n", kb[0] ? kb : "(non-string)");
    }
    free(karr);
}

static int recv_plist_response(int fd, int timeout_ms, CFDictionaryRef *out_dict) {
    *out_dict = NULL;
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
    if (sel < 0) {
        printf("recv_select_err\t%d\n", errno);
        return -1;
    }
    if (sel == 0) {
        printf("recv_event\ttimeout\n");
        return 1;
    }

    unsigned char hdr[4];
    ssize_t hr = recv(fd, hdr, 4, MSG_WAITALL);
    if (hr == 0) {
        printf("recv_event\tEOF_on_header\n");
        return 2;
    }
    if (hr < 0) {
        printf("recv_header_err\t%d\n", errno);
        return -1;
    }
    if (hr < 4) {
        printf("recv_header_short\t%zd\n", hr);
        return -1;
    }

    uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                   ((uint32_t)hdr[2] << 8) | (uint32_t)hdr[3];
    printf("recv_message_len_prefix\t%u\n", len);
    if (len == 0 || len > 1024 * 1024) {
        printf("recv_len_invalid\tyes\n");
        return -1;
    }

    unsigned char *body = malloc(len);
    if (!body) return -1;
    ssize_t br = recv(fd, body, len, MSG_WAITALL);
    if (br < 0) {
        printf("recv_body_err\t%d\n", errno);
        free(body);
        return -1;
    }
    printf("recv_message_body_bytes\t%zd\n", br);
    if (br >= 8 && memcmp(body, "bplist00", 8) == 0)
        printf("recv_body_magic\tbplist00\n");
    else if (br >= 5 && memcmp(body, "<?xml", 5) == 0)
        printf("recv_body_magic\txml\n");
    else
        printf("recv_body_magic\tother\n");

    CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br > 0 ? br : 0);
    free(body);
    if (!data) return -1;

    CFErrorRef err = NULL;
    CFPropertyListRef plist = CFPropertyListCreateWithData(
        kCFAllocatorDefault, data, kCFPropertyListImmutable, NULL, &err);
    CFRelease(data);
    if (!plist || CFGetTypeID(plist) != CFDictionaryGetTypeID()) {
        printf("response_parse\tfailed\n");
        if (err) CFRelease(err);
        if (plist) CFRelease(plist);
        return -1;
    }
    if (err) CFRelease(err);
    *out_dict = (CFDictionaryRef)plist;
    return 0;
}

static int run_query(void *conn, int fd, const char *label, CFDictionaryRef req) {
    printf("QUERY_BEGIN\t%s\n", label);
    fflush(stdout);
    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    if (send_rc != 0) {
        printf("QUERY_END\t%s\tsend_fail\n", label);
        return send_rc;
    }
    if (fd < 0) {
        printf("recv_skipped\tno_fd\n");
        printf("QUERY_END\t%s\tno_fd\n", label);
        return -1;
    }
    CFDictionaryRef resp = NULL;
    int recv_rc = recv_plist_response(fd, kTimeoutMs, &resp);
    printf("receive_socket_rc\t%d\n", recv_rc);
    log_dict(resp);
    if (resp) CFRelease(resp);
    printf("QUERY_END\t%s\n", label);
    fflush(stdout);
    return recv_rc;
}

static CFDictionaryRef make_command(const char *command) {
    CFMutableDictionaryRef d = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, command, kCFStringEncodingUTF8);
    CFDictionarySetValue(d, CFSTR("Command"), cmd);
    CFRelease(cmd);
    return d;
}

static CFDictionaryRef make_lookup(const char *image_type) {
    CFMutableDictionaryRef d = (CFMutableDictionaryRef)make_command("LookupImage");
    CFStringRef t = CFStringCreateWithCString(kCFAllocatorDefault, image_type, kCFStringEncodingUTF8);
    CFDictionarySetValue(d, CFSTR("ImageType"), t);
    CFRelease(t);
    return d;
}

static CFDictionaryRef make_personalized_query(const char *command, const char *personalized_image_type) {
    CFMutableDictionaryRef d = (CFMutableDictionaryRef)make_command(command);
    if (personalized_image_type && personalized_image_type[0]) {
        CFStringRef t = CFStringCreateWithCString(
            kCFAllocatorDefault, personalized_image_type, kCFStringEncodingUTF8);
        CFDictionarySetValue(d, CFSTR("PersonalizedImageType"), t);
        CFRelease(t);
    }
    return d;
}

static CFDictionaryRef make_personalization_manifest(const char *image_type, const char *personalized_image_type) {
    CFMutableDictionaryRef d = (CFMutableDictionaryRef)make_personalized_query(
        "QueryPersonalizationManifest", personalized_image_type);
    if (image_type && image_type[0]) {
        CFStringRef t = CFStringCreateWithCString(kCFAllocatorDefault, image_type, kCFStringEncodingUTF8);
        CFDictionarySetValue(d, CFSTR("ImageType"), t);
        CFRelease(t);
    }
    return d;
}

typedef struct {
    const char *label;
    CFDictionaryRef (*build)(void);
    CFDictionaryRef req;
} QueryStep;

static CFDictionaryRef build_q_dev_mode(void) { return make_command("QueryDeveloperModeStatus"); }
static CFDictionaryRef build_lookup_developer(void) { return make_lookup("Developer"); }
static CFDictionaryRef build_lookup_personalized(void) { return make_lookup("Personalized"); }
static CFDictionaryRef build_lookup_dev_disk(void) { return make_lookup("DeveloperDiskImage"); }
static CFDictionaryRef build_query_nonce(void) {
    return make_personalized_query("QueryNonce", "DeveloperDiskImage");
}
static CFDictionaryRef build_query_ids(void) {
    return make_personalized_query("QueryPersonalizationIdentifiers", "DeveloperDiskImage");
}
static CFDictionaryRef build_query_manifest(void) {
    return make_personalization_manifest("DeveloperDiskImage", "DeveloperDiskImage");
}
static CFDictionaryRef build_query_cryptex_nonce(void) { return make_command("QueryCryptexNonce"); }

static CFDictionaryRef build_lookup_cryptex(void) { return make_lookup("Cryptex"); }
static CFDictionaryRef build_query_nonce_cryptex(void) {
    return make_personalized_query("QueryNonce", "Cryptex");
}
static CFDictionaryRef build_query_ids_cryptex(void) {
    return make_personalized_query("QueryPersonalizationIdentifiers", "Cryptex");
}
static CFDictionaryRef build_query_manifest_cryptex(void) {
    return make_personalization_manifest("Cryptex", "Cryptex");
}

static QueryStep kQueries[] = {
    { "QueryDeveloperModeStatus", build_q_dev_mode, NULL },
    { "LookupImage_Developer", build_lookup_developer, NULL },
    { "LookupImage_Personalized", build_lookup_personalized, NULL },
    { "LookupImage_DeveloperDiskImage", build_lookup_dev_disk, NULL },
    { "LookupImage_Cryptex", build_lookup_cryptex, NULL },
    { "QueryNonce_DeveloperDiskImage", build_query_nonce, NULL },
    { "QueryNonce_Cryptex", build_query_nonce_cryptex, NULL },
    { "QueryPersonalizationIdentifiers_DeveloperDiskImage", build_query_ids, NULL },
    { "QueryPersonalizationIdentifiers_Cryptex", build_query_ids_cryptex, NULL },
    { "QueryPersonalizationManifest_DeveloperDiskImage", build_query_manifest, NULL },
    { "QueryPersonalizationManifest_Cryptex", build_query_manifest_cryptex, NULL },
    { "QueryCryptexNonce", build_query_cryptex_nonce, NULL },
    { NULL, NULL, NULL }
};

static const char *kCandidateCommands[] = {
    "CopyDevices", "QueryKey", "QueryValue", "QueryType", NULL
};

static const char *kCandidateImageTypes[] = {
    "Restore", "System", "Update", "Diag", "DeveloperMode",
    "PersonalizedDeveloperMode", "TrustCache", "StaticTrustCache", "OSE", NULL
};

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\timage_mounter_api_sweep\n");
    printf("service\t%s\n", kService);
    printf("mode\tread_only_queries_no_mount_no_roll\n");
    printf("oss_source\tlibimobiledevice mobile_image_mounter.c\n");
    printf("passes\t2\n");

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

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(ctx.matched, svc, NULL, &conn);
    printf("AMDeviceSecureStartService\t%d\n", src);
    if (src != 0 || !conn) {
        CFRelease(svc);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        return 7;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("socket_fd\t%d\n", fd);
    printf("query_count\t%d\n", (int)(sizeof(kQueries) / sizeof(kQueries[0]) - 1));

    for (int pass = 1; pass <= 2; pass++) {
        printf("PASS_BEGIN\t%d\n", pass);
        for (int i = 0; kQueries[i].label; i++) {
            char label[128];
            snprintf(label, sizeof(label), "pass%d_%s", pass, kQueries[i].label);
            CFDictionaryRef req = kQueries[i].build();
            run_query(conn, fd, label, req);
            CFRelease(req);
        }
        printf("PASS_END\t%d\n", pass);
    }

    printf("CANDIDATE_SWEEP_BEGIN\n");
    for (int i = 0; kCandidateCommands[i]; i++) {
        char label[128];
        snprintf(label, sizeof(label), "candidate_%s", kCandidateCommands[i]);
        CFDictionaryRef req = make_command(kCandidateCommands[i]);
        run_query(conn, fd, label, req);
        CFRelease(req);
    }
    for (int i = 0; kCandidateImageTypes[i]; i++) {
        char label[128];
        snprintf(label, sizeof(label), "candidate_LookupImage_%s", kCandidateImageTypes[i]);
        CFDictionaryRef req = make_lookup(kCandidateImageTypes[i]);
        run_query(conn, fd, label, req);
        CFRelease(req);
    }
    printf("CANDIDATE_SWEEP_END\n");

    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    CFRelease(svc);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
