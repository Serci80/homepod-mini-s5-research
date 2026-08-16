/*
 * installation_proxy_schema_probe.c
 * Correct-schema Install/Upgrade/Uninstall probes (no IPA, no binary).
 * PackagePath / ApplicationIdentifier at TOP LEVEL per libimobiledevice.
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

enum { kPlistXml = 100, kTimeoutMs = 15000 };

static const char *kService = "com.apple.mobile.installation_proxy";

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
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

typedef struct {
    const char *label;
    const char *command;
    const char *package_path;
    const char *application_id;
    const char *bundle_id_opt;
    const char *app_type_opt;
    bool wrong_package_in_clientopts;
} Case;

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

static void cf_print(CFTypeRef v, const char *label) {
    if (!v) return;
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        char buf[512] = {0};
        CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("%s\t%s\n", label, buf);
    } else if (CFGetTypeID(v) == CFBooleanGetTypeID()) {
        printf("%s\t%s\n", label, CFBooleanGetValue((CFBooleanRef)v) ? "true" : "false");
    }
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

static void log_response(CFDictionaryRef dict, int page) {
    printf("response_page\t%d\n", page);
    cf_print(CFDictionaryGetValue(dict, CFSTR("Status")), "response_Status");
    cf_print(CFDictionaryGetValue(dict, CFSTR("Error")), "response_Error");
    cf_print(CFDictionaryGetValue(dict, CFSTR("DetailedError")), "response_DetailedError");
    CFTypeRef pct = CFDictionaryGetValue(dict, CFSTR("PercentComplete"));
    if (pct && CFGetTypeID(pct) == CFNumberGetTypeID()) {
        int p = 0;
        CFNumberGetValue((CFNumberRef)pct, kCFNumberIntType, &p);
        printf("response_PercentComplete\t%d\n", p);
    }
}

static CFMutableDictionaryRef build_request(const Case *c) {
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFStringRef cmd = CFStringCreateWithCString(kCFAllocatorDefault, c->command, kCFStringEncodingUTF8);
    CFDictionarySetValue(req, CFSTR("Command"), cmd);
    CFRelease(cmd);

    if (c->package_path && c->package_path[0]) {
        CFStringRef pp = CFStringCreateWithCString(kCFAllocatorDefault, c->package_path, kCFStringEncodingUTF8);
        if (c->wrong_package_in_clientopts) {
            CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
                kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
            CFDictionarySetValue(opts, CFSTR("PackagePath"), pp);
            CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
            CFRelease(opts);
        } else {
            CFDictionarySetValue(req, CFSTR("PackagePath"), pp);
        }
        CFRelease(pp);
    }

    if (c->application_id && c->application_id[0]) {
        CFStringRef aid = CFStringCreateWithCString(kCFAllocatorDefault, c->application_id, kCFStringEncodingUTF8);
        CFDictionarySetValue(req, CFSTR("ApplicationIdentifier"), aid);
        CFRelease(aid);
    }

    if ((c->bundle_id_opt && c->bundle_id_opt[0]) || (c->app_type_opt && c->app_type_opt[0])) {
        CFMutableDictionaryRef opts = (CFMutableDictionaryRef)CFDictionaryGetValue(req, CFSTR("ClientOptions"));
        if (!opts) {
            opts = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
            CFDictionarySetValue(req, CFSTR("ClientOptions"), opts);
            CFRelease(opts);
        }
        if (c->bundle_id_opt && c->bundle_id_opt[0]) {
            CFStringRef bid = CFStringCreateWithCString(kCFAllocatorDefault, c->bundle_id_opt, kCFStringEncodingUTF8);
            CFDictionarySetValue(opts, CFSTR("CFBundleIdentifier"), bid);
            CFRelease(bid);
        }
        if (c->app_type_opt && c->app_type_opt[0]) {
            CFStringRef at = CFStringCreateWithCString(kCFAllocatorDefault, c->app_type_opt, kCFStringEncodingUTF8);
            CFDictionarySetValue(opts, CFSTR("ApplicationType"), at);
            CFRelease(at);
        }
    }

    return req;
}

static int device_alive(AMDeviceRef dev) {
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = pt != NULL;
    if (pt) CFRelease(pt);
    return ok;
}

static int run_case(AMDeviceRef dev, const Case *c) {
    printf("SCHEMA_PROBE_BEGIN\t%s\n", c->label);
    printf("command\t%s\n", c->command);
    if (c->package_path) printf("package_path\t%s\n", c->package_path);
    if (c->application_id) printf("application_id\t%s\n", c->application_id);
    if (c->bundle_id_opt) printf("clientopts_bundle_id\t%s\n", c->bundle_id_opt);
    if (c->app_type_opt) printf("clientopts_app_type\t%s\n", c->app_type_opt);
    if (c->wrong_package_in_clientopts) printf("schema_note\tPackagePath_wrongly_in_ClientOptions\n");

    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    printf("SecureStart_rc\t%d\n", src);
    if (src != 0 || !conn) {
        printf("SCHEMA_PROBE_END\tfail=start\n");
        return -1;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    CFMutableDictionaryRef req = build_request(c);
    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    int pages = 0;
    char final_status[64] = {0};
    char final_error[128] = {0};
    if (send_rc == 0 && fd >= 0) {
        for (int i = 0; i < 20; i++) {
            CFDictionaryRef resp = NULL;
            int rr = recv_plist(fd, kTimeoutMs, &resp);
            printf("receive_socket_rc\t%d\n", rr);
            if (rr != 0) break;
            pages++;
            log_response(resp, pages);
            if (resp) {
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

    if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
    int alive = device_alive(dev);
    printf("device_alive\t%s\n", alive ? "yes" : "no");
    printf("SCHEMA_PROBE_END\t%s\n", c->label);
    fflush(stdout);
    return alive ? 0 : -1;
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    static const Case cases[] = {
        /* Install — corrected top-level PackagePath */
        { "Install_PackagePath_only",
          "Install", "PublicStaging/com.luna.probe.dummy", NULL, NULL, NULL, false },
        { "Install_PackagePath_full_media",
          "Install", "/private/var/mobile/Media/PublicStaging/com.luna.probe.dummy", NULL, NULL, NULL, false },
        { "Install_PackagePath_plus_bundle",
          "Install", "PublicStaging/com.luna.probe.dummy", NULL, "com.luna.probe.dummy", "User", false },
        { "Install_PackagePath_plus_system_type",
          "Install", "PublicStaging/com.luna.probe.dummy", NULL, "com.luna.probe.dummy", "System", false },
        { "Install_wrong_PackagePath_in_ClientOptions",
          "Install", "PublicStaging/com.luna.probe.dummy", NULL, "com.luna.probe.dummy", "User", true },
        /* Upgrade */
        { "Upgrade_PackagePath_only",
          "Upgrade", "PublicStaging/com.luna.probe.dummy", NULL, NULL, NULL, false },
        { "Upgrade_PackagePath_plus_bundle",
          "Upgrade", "PublicStaging/com.luna.probe.dummy", NULL, "com.luna.probe.dummy", "User", false },
        /* Uninstall — top-level ApplicationIdentifier */
        { "Uninstall_dummy_app",
          "Uninstall", NULL, "com.luna.probe.dummy", NULL, NULL, false },
        { "Uninstall_existing_Music",
          "Uninstall", NULL, "com.apple.Music", NULL, NULL, false },
        { "Uninstall_existing_DiagnosticsService",
          "Uninstall", NULL, "com.apple.DiagnosticsService", NULL, NULL, false },
    };

    printf("PROBE_START\tinstallation_proxy_schema_probe\n");
    printf("mode\tsafe_no_ipa_correct_schema\n");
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

    int fails = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (run_case(ctx.matched, &cases[i]) != 0) fails++;
        usleep(100000);
    }

    printf("FINAL_device_alive\t%s\n", device_alive(ctx.matched) ? "yes" : "no");
    printf("FINAL_failures\t%d\n", fails);
    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    return 0;
}
