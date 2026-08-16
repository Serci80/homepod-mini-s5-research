/*
 * installation_proxy_exhaustive_probe.c
 * Read-only exhaustive installation_proxy API map: all Browse/Lookup variants, full attributes.
 */
#include <CoreFoundation/CoreFoundation.h>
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

static const char *kService = "com.apple.mobile.installation_proxy";

static const char *kReturnAttrs[] = {
    "CFBundleIdentifier", "Path", "Container", "ApplicationType",
    "UIFileSharingEnabled", "CFBundleExecutable", "CFBundleName",
    "CFBundleVersion", "CFBundleShortVersionString", "SignerIdentity",
    "StaticDiskUsage", "DynamicDiskUsage", "ApplicationDSID", "BuildMachineOSBuild",
    "CFBundleSupportedPlatforms", "MinimumOSVersion", "UIDeviceFamily",
    "DTPlatformName", "DTSDKName", "Placeholder", "BundlePath",
    "CFBundlePackageType", "EnvironmentVariables", "Entitlements", NULL
};

static const char *kAllBundles[] = {
    "com.apple.DiagnosticsService",
    "com.apple.HPSetup",
    "com.apple.Music",
    "com.apple.NowPlayingCap",
    "com.apple.podcasts",
    "com.apple.Home",
    "com.apple.ChannelDemoCap",
    NULL
};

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
    if (len == 0 || len > 8 * 1024 * 1024) return -1;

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

static void cf_print(CFTypeRef v, const char *prefix) {
    if (!v) return;
    CFTypeID tid = CFGetTypeID(v);
    if (tid == CFStringGetTypeID()) {
        char buf[512] = {0};
        CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("%s\t%s\n", prefix, buf);
    } else if (tid == CFBooleanGetTypeID()) {
        printf("%s\t%s\n", prefix, CFBooleanGetValue((CFBooleanRef)v) ? "true" : "false");
    } else if (tid == CFNumberGetTypeID()) {
        long long n = 0;
        CFNumberGetValue((CFNumberRef)v, kCFNumberLongLongType, &n);
        printf("%s\t%lld\n", prefix, n);
    } else if (tid == CFDataGetTypeID()) {
        printf("%s\t<data len=%ld>\n", prefix, (long)CFDataGetLength((CFDataRef)v));
    }
}

static void log_all_keys(CFDictionaryRef app, const char *prefix) {
    if (!app) return;
    CFIndex n = CFDictionaryGetCount(app);
    const void **keys = calloc((size_t)n, sizeof(void *));
    const void **vals = calloc((size_t)n, sizeof(void *));
    if (!keys || !vals) { free(keys); free(vals); return; }
    CFDictionaryGetKeysAndValues(app, keys, vals);
    for (CFIndex i = 0; i < n; i++) {
        char kbuf[256] = {0};
        if (CFGetTypeID(keys[i]) == CFStringGetTypeID())
            CFStringGetCString((CFStringRef)keys[i], kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
        char label[384];
        snprintf(label, sizeof(label), "%s_%s", prefix, kbuf[0] ? kbuf : "key");
        cf_print((CFTypeRef)vals[i], label);
    }
    free(keys);
    free(vals);
}

static void log_app_entry(CFDictionaryRef app, int idx) {
    printf("app_index\t%d\n", idx);
    log_all_keys(app, "app");
}

static void log_response_dict(CFDictionaryRef dict, int page) {
    if (!dict) {
        printf("response_dict\tnull\n");
        return;
    }
    printf("response_page\t%d\n", page);
    cf_print(CFDictionaryGetValue(dict, CFSTR("Status")), "response_Status");
    cf_print(CFDictionaryGetValue(dict, CFSTR("Error")), "response_Error");
    cf_print(CFDictionaryGetValue(dict, CFSTR("DetailedError")), "response_DetailedError");

    CFTypeRef list = CFDictionaryGetValue(dict, CFSTR("CurrentList"));
    if (list && CFGetTypeID(list) == CFArrayGetTypeID()) {
        CFIndex n = CFArrayGetCount((CFArrayRef)list);
        printf("response_CurrentList_count\t%ld\n", (long)n);
        for (CFIndex i = 0; i < n; i++) {
            CFTypeRef item = CFArrayGetValueAtIndex((CFArrayRef)list, i);
            if (item && CFGetTypeID(item) == CFDictionaryGetTypeID())
                log_app_entry((CFDictionaryRef)item, (int)i);
        }
        return;
    }

    CFTypeRef lookup = CFDictionaryGetValue(dict, CFSTR("LookupResult"));
    if (lookup && CFGetTypeID(lookup) == CFDictionaryGetTypeID()) {
        CFDictionaryRef ld = (CFDictionaryRef)lookup;
        CFIndex n = CFDictionaryGetCount(ld);
        printf("response_LookupResult_count\t%ld\n", (long)n);
        const void **keys = calloc((size_t)n, sizeof(void *));
        const void **vals = calloc((size_t)n, sizeof(void *));
        if (keys && vals) {
            CFDictionaryGetKeysAndValues(ld, keys, vals);
            for (CFIndex i = 0; i < n; i++) {
                char kb[128] = {0};
                if (CFGetTypeID(keys[i]) == CFStringGetTypeID())
                    CFStringGetCString((CFStringRef)keys[i], kb, sizeof(kb), kCFStringEncodingUTF8);
                printf("lookup_bundle\t%s\n", kb);
                if (vals[i] && CFGetTypeID(vals[i]) == CFDictionaryGetTypeID())
                    log_app_entry((CFDictionaryRef)vals[i], (int)i);
            }
        }
        free(keys);
        free(vals);
    }
}

static CFMutableDictionaryRef make_return_attributes(void) {
    CFMutableArrayRef arr = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    for (int i = 0; kReturnAttrs[i]; i++) {
        CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, kReturnAttrs[i], kCFStringEncodingUTF8);
        CFArrayAppendValue(arr, s);
        CFRelease(s);
    }
    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("ReturnAttributes"), arr);
    CFRelease(arr);
    return opts;
}

static CFMutableDictionaryRef make_client_opts(const char *app_type, bool with_attrs) {
    CFMutableDictionaryRef opts = with_attrs ? make_return_attributes() :
        CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (app_type && app_type[0]) {
        CFStringRef t = CFStringCreateWithCString(kCFAllocatorDefault, app_type, kCFStringEncodingUTF8);
        CFDictionarySetValue(opts, CFSTR("ApplicationType"), t);
        CFRelease(t);
    }
    return opts;
}

static CFMutableDictionaryRef make_lookup_opts(bool with_attrs) {
    CFMutableDictionaryRef opts = with_attrs ? make_return_attributes() :
        CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFMutableArrayRef bids = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    for (int i = 0; kAllBundles[i]; i++) {
        CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, kAllBundles[i], kCFStringEncodingUTF8);
        CFArrayAppendValue(bids, s);
        CFRelease(s);
    }
    CFDictionarySetValue(opts, CFSTR("BundleIDs"), bids);
    CFRelease(bids);
    return opts;
}

static int start_service(AMDeviceRef dev, void **conn_out, int *fd_out) {
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int rc = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    *conn_out = conn;
    *fd_out = (conn && AMDServiceConnectionGetSocket) ? AMDServiceConnectionGetSocket(conn) : -1;
    return rc;
}

static void close_service(void *conn) {
    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
}

static int send_command(void *conn, CFDictionaryRef req) {
    return AMDServiceConnectionSendMessage(conn, req, kPlistXml);
}

static int recv_pages(int fd, const char *label, int sync_one) {
    int pages = 0;
    int total = 0;
    printf("QUERY_BEGIN\t%s\n", label);
    fflush(stdout);
    for (int i = 0; i < 30; i++) {
        CFDictionaryRef resp = NULL;
        int rr = recv_plist(fd, kTimeoutMs, &resp);
        printf("receive_socket_rc\t%d\n", rr);
        if (rr != 0) break;
        pages++;
        log_response_dict(resp, pages);
        char status[64] = {0};
        if (resp) {
            CFTypeRef st = CFDictionaryGetValue(resp, CFSTR("Status"));
            if (st && CFGetTypeID(st) == CFStringGetTypeID())
                CFStringGetCString((CFStringRef)st, status, sizeof(status), kCFStringEncodingUTF8);
            CFTypeRef list = CFDictionaryGetValue(resp, CFSTR("CurrentList"));
            if (list && CFGetTypeID(list) == CFArrayGetTypeID())
                total += (int)CFArrayGetCount((CFArrayRef)list);
        }
        if (resp) CFRelease(resp);
        if (sync_one) break;
        if (status[0] && strcmp(status, "Complete") == 0) break;
        if (status[0] && strcmp(status, "BrowsingApplications") != 0 && !sync_one) break;
    }
    printf("pages\t%d\n", pages);
    printf("apps_in_pages\t%d\n", total);
    printf("QUERY_END\t%s\n", label);
    fflush(stdout);
    return pages;
}

static void run_browse(AMDeviceRef dev, const char *label, const char *app_type, bool with_attrs) {
    void *conn = NULL;
    int fd = -1;
    int src = start_service(dev, &conn, &fd);
    printf("SERVICE_START\t%s\tSecureStart=%d\n", label, src);
    if (src != 0 || !conn || fd < 0) {
        close_service(conn);
        return;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Browse"));
    CFMutableDictionaryRef opts = make_client_opts(app_type, with_attrs);
    CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
    CFRelease(opts);
    int send_rc = send_command(conn, req);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);
    if (send_rc == 0) recv_pages(fd, label, 0);
    close_service(conn);
}

static CFMutableDictionaryRef make_lookup_opts_one(const char *bundle, bool with_attrs) {
    CFMutableDictionaryRef opts = with_attrs ? make_return_attributes() :
        CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFMutableArrayRef bids = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    CFStringRef s = CFStringCreateWithCString(kCFAllocatorDefault, bundle, kCFStringEncodingUTF8);
    CFArrayAppendValue(bids, s);
    CFRelease(s);
    CFDictionarySetValue(opts, CFSTR("BundleIDs"), bids);
    CFRelease(bids);
    return opts;
}

static void run_lookup_one(AMDeviceRef dev, const char *bundle) {
    char label[256];
    snprintf(label, sizeof(label), "Lookup_%s_full", bundle);
    void *conn = NULL;
    int fd = -1;
    int src = start_service(dev, &conn, &fd);
    printf("SERVICE_START\t%s\tSecureStart=%d\n", label, src);
    if (src != 0 || !conn || fd < 0) { close_service(conn); return; }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Lookup"));
    CFMutableDictionaryRef opts = make_lookup_opts_one(bundle, true);
    CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
    CFRelease(opts);
    int send_rc = send_command(conn, req);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);
    if (send_rc == 0) recv_pages(fd, label, 1);
    close_service(conn);
}

static void run_lookup(AMDeviceRef dev, const char *label, bool with_attrs) {
    void *conn = NULL;
    int fd = -1;
    int src = start_service(dev, &conn, &fd);
    printf("SERVICE_START\t%s\tSecureStart=%d\n", label, src);
    if (src != 0 || !conn || fd < 0) {
        close_service(conn);
        return;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("Lookup"));
    CFMutableDictionaryRef opts = make_lookup_opts(with_attrs);
    CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
    CFRelease(opts);
    int send_rc = send_command(conn, req);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);
    if (send_rc == 0) recv_pages(fd, label, 1);
    close_service(conn);
}

static void run_simple_command(AMDeviceRef dev, const char *label, const char *command) {
    void *conn = NULL;
    int fd = -1;
    int src = start_service(dev, &conn, &fd);
    printf("SERVICE_START\t%s\tSecureStart=%d\n", label, src);
    if (src != 0 || !conn || fd < 0) {
        close_service(conn);
        return;
    }
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, command, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("Command"), cmd);
    CFRelease(cmd);
    int send_rc = send_command(conn, req);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);
    if (send_rc == 0) recv_pages(fd, label, 1);
    close_service(conn);
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tinstallation_proxy_exhaustive_probe\n");
    printf("service\t%s\n", kService);
    printf("mode\tread_only\n");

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

    run_browse(ctx.matched, "Browse_Any", "Any", false);
    run_browse(ctx.matched, "Browse_System", "System", false);
    run_browse(ctx.matched, "Browse_Internal", "Internal", false);
    run_browse(ctx.matched, "Browse_User", "User", false);
    run_browse(ctx.matched, "Browse_Any_ReturnAttributes", "Any", true);
    run_browse(ctx.matched, "Browse_System_ReturnAttributes", "System", true);
    run_browse(ctx.matched, "Browse_Internal_ReturnAttributes", "Internal", true);
    run_browse(ctx.matched, "Browse_User_ReturnAttributes", "User", true);
    run_lookup(ctx.matched, "Lookup_AllBundles", true);
    for (int i = 0; kAllBundles[i]; i++)
        run_lookup_one(ctx.matched, kAllBundles[i]);
    run_simple_command(ctx.matched, "LookupArchives", "LookupArchives");
    run_simple_command(ctx.matched, "CheckCapabilities", "CheckCapabilities");

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
