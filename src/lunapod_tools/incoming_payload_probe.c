/*
 * incoming_payload_probe.c
 * Safe capability probe: which open services accept incoming payloads?
 * No IPA, no binary blobs, no Roll*, no successful Mount/Install.
 *
 * Payload levels:
 *   L0 empty dict
 *   L1 Command key only
 *   L2 Command + empty ClientOptions/ImageType shell
 *   L3 Command + dummy metadata (paths/IDs only, no executable data)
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

enum { kPlistXml = 100, kTimeoutMs = 8000 };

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
    const char *service;
    const char *command;
    int level;
    const char *level_name;
    const char *payload_desc;
} TestSpec;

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

static CFStringRef cfstr(const char *s) {
    return CFStringCreateWithCString(kCFAllocatorDefault, s, kCFStringEncodingUTF8);
}

static CFMutableDictionaryRef empty_dict(void) {
    return CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
}

static CFMutableDictionaryRef cmd_only(const char *command) {
    CFMutableDictionaryRef d = empty_dict();
    CFDictionarySetValue(d, CFSTR("Command"), cfstr(command));
    return d;
}

static CFMutableDictionaryRef build_request(const TestSpec *t) {
    CFMutableDictionaryRef d = empty_dict();
    if (t->level == 0) return d;

    const char *cmd = t->command;
    if (!cmd || !cmd[0]) return d;

    CFDictionarySetValue(d, CFSTR("Command"), cfstr(cmd));

    if (t->level == 1) return d;

    /* L2/L3 service-specific shells */
    if (!strcmp(t->service, "com.apple.mobile.installation_proxy")) {
        CFMutableDictionaryRef opts = empty_dict();
        if (t->level >= 3) {
            if (!strcmp(cmd, "Install") || !strcmp(cmd, "Upgrade")) {
                CFDictionarySetValue(opts, CFSTR("CFBundleIdentifier"), cfstr("com.luna.probe.dummy"));
                CFDictionarySetValue(opts, CFSTR("PackagePath"), cfstr("/var/luna_probe/nonexistent.ipa"));
                CFDictionarySetValue(opts, CFSTR("ApplicationType"), cfstr("User"));
            } else if (!strcmp(cmd, "Uninstall")) {
                CFMutableArrayRef bids = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
                CFArrayAppendValue(bids, cfstr("com.luna.probe.dummy"));
                CFDictionarySetValue(opts, CFSTR("BundleIDs"), bids);
                CFRelease(bids);
            } else if (!strcmp(cmd, "Browse") || !strcmp(cmd, "Lookup")) {
                CFDictionarySetValue(opts, CFSTR("ApplicationType"), cfstr("Any"));
            } else if (!strcmp(cmd, "Archive") || !strcmp(cmd, "RestoreArchive")) {
                CFDictionarySetValue(opts, CFSTR("CFBundleIdentifier"), cfstr("com.luna.probe.dummy"));
            }
        }
        CFDictionarySetValue(d, CFSTR("ClientOptions"), opts);
        CFRelease(opts);
    } else if (!strcmp(t->service, "com.apple.mobile.mobile_image_mounter")) {
        if (t->level >= 2) {
            CFDictionarySetValue(d, CFSTR("ImageType"), cfstr("Developer"));
        }
        if (t->level >= 3) {
            if (!strcmp(cmd, "MountImage")) {
                CFDataRef sig = CFDataCreate(kCFAllocatorDefault, (const UInt8 *)"LUNA_PROBE_DUMMY_SIG", 20);
                CFDictionarySetValue(d, CFSTR("ImageSignature"), sig);
                CFRelease(sig);
                CFDictionarySetValue(d, CFSTR("ImageSize"), CFSTR("0"));
            } else if (!strcmp(cmd, "QueryNonce") || !strcmp(cmd, "QueryPersonalizationIdentifiers")) {
                CFDictionarySetValue(d, CFSTR("PersonalizedImageType"), cfstr("DeveloperDiskImage"));
            } else if (!strcmp(cmd, "Upload")) {
                CFDictionarySetValue(d, CFSTR("ImageType"), cfstr("Developer"));
                CFDictionarySetValue(d, CFSTR("ImageSize"), CFSTR("0"));
            }
        }
    } else if (!strcmp(t->service, "com.apple.mobile.insecure_notification_proxy")) {
        if (t->level >= 2 && !strcmp(cmd, "ObserveNotification")) {
            CFDictionarySetValue(d, CFSTR("Name"), cfstr(""));
        }
        if (t->level >= 3 && !strcmp(cmd, "ObserveNotification")) {
            CFDictionarySetValue(d, CFSTR("Name"), cfstr("com.apple.mobile.lockdown.host_attached"));
        } else if (t->level >= 3 && !strcmp(cmd, "RelayNotification")) {
            CFDictionarySetValue(d, CFSTR("Name"), cfstr("com.apple.mobile.lockdown.host_attached"));
        }
    } else if (!strcmp(t->service, "com.apple.misagent")) {
        if (t->level >= 2) {
            CFDictionarySetValue(d, CFSTR("Profile"), cfstr(""));
        }
        if (t->level >= 3) {
            const char *dummy = "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict><key>PayloadType</key><string>Configuration</string></dict></plist>";
            CFDictionarySetValue(d, CFSTR("Profile"), cfstr(dummy));
            CFDictionarySetValue(d, CFSTR("ProfileType"), cfstr("Configuration"));
        }
    }

    return d;
}

static void log_cf_string(CFTypeRef v, const char *label) {
    if (!v || CFGetTypeID(v) != CFStringGetTypeID()) return;
    char buf[512] = {0};
    CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8);
    printf("response_%s\t%s\n", label, buf);
}

static int recv_response(int fd, int timeout_ms) {
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
    if (sel <= 0) {
        printf("response_recv\t%s\n", sel == 0 ? "timeout" : "select_error");
        return sel == 0 ? 1 : -1;
    }
    unsigned char hdr[4];
    if (recv(fd, hdr, 4, MSG_WAITALL) != 4) {
        printf("response_recv\tEOF_or_error\n");
        return 2;
    }
    uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                   ((uint32_t)hdr[2] << 8) | hdr[3];
    if (len == 0 || len > 1024 * 1024) {
        printf("response_recv\tinvalid_len\n");
        return 3;
    }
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
    if (!dict) {
        printf("response_recv\tparse_failed\n");
        return 4;
    }
    log_cf_string(CFDictionaryGetValue(dict, CFSTR("Status")), "Status");
    log_cf_string(CFDictionaryGetValue(dict, CFSTR("Error")), "Error");
    log_cf_string(CFDictionaryGetValue(dict, CFSTR("DetailedError")), "DetailedError");
    CFTypeRef err_code = CFDictionaryGetValue(dict, CFSTR("ErrorCode"));
    if (err_code && CFGetTypeID(err_code) == CFNumberGetTypeID()) {
        int ec = 0;
        CFNumberGetValue((CFNumberRef)err_code, kCFNumberIntType, &ec);
        printf("response_ErrorCode\t%d\n", ec);
    }
    CFRelease(dict);
    return 0;
}

static int device_alive(AMDeviceRef dev) {
    if (!dev || !AMDeviceCopyValue) return 0;
    CFTypeRef pt = AMDeviceCopyValue(dev, NULL, CFSTR("ProductType"));
    int ok = (pt != NULL);
    if (pt) CFRelease(pt);
    return ok;
}

static int run_one(AMDeviceRef dev, const TestSpec *t) {
    printf("PROBE_ROW_BEGIN\tservice=%s\tcommand=%s\tlevel=%s\n",
           t->service, t->command ? t->command : "(none)", t->level_name);

    CFStringRef svc = cfstr(t->service);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(dev, svc, NULL, &conn);
    CFRelease(svc);
    printf("SecureStart_rc\t%d\n", src);

    if (src != 0 || !conn) {
        printf("PROBE_ROW_END\tconn=no\tsend_rc=-\trecv_rc=-\tconn_open=no\tdevice_alive=%s\n",
               device_alive(dev) ? "yes" : "no");
        if (conn && AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);
        return src;
    }

    int fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    CFMutableDictionaryRef req = build_request(t);
    printf("payload_desc\t%s\n", t->payload_desc);

    int send_rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    printf("send_rc\t%d\n", send_rc);
    CFRelease(req);

    int recv_rc = -1;
    if (send_rc == 0 && fd >= 0)
        recv_rc = recv_response(fd, kTimeoutMs);

    int conn_ok = (fd >= 0) ? 1 : 0;
    if (AMDServiceConnectionInvalidate) AMDServiceConnectionInvalidate(conn);

    int alive = device_alive(dev);
    printf("PROBE_ROW_END\tconn=%s\tsend_rc=%d\trecv_rc=%d\tconn_open=%s\tdevice_alive=%s\n",
           src == 0 ? "yes" : "no", send_rc, recv_rc,
           conn_ok ? "yes" : "no", alive ? "yes" : "no");
    fflush(stdout);
    return alive ? 0 : -1;
}

static const char *level_names[] = { "L0_empty", "L1_command", "L2_shell", "L3_dummy_meta" };
static const char *level_desc[] = {
    "empty dict {}",
    "Command key only",
    "Command + empty options shell",
    "Command + dummy metadata (no binary)"
};

static void add_tests(TestSpec *tests, int *n, const char *svc, const char *const *cmds, int ncmds) {
    for (int c = 0; c < ncmds; c++) {
        for (int lv = 0; lv <= 3; lv++) {
            tests[*n].service = svc;
            tests[*n].command = cmds[c];
            tests[*n].level = lv;
            tests[*n].level_name = level_names[lv];
            tests[*n].payload_desc = level_desc[lv];
            (*n)++;
        }
    }
}

int main(int argc, char **argv) {
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0])
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tincoming_payload_probe\n");
    printf("mode\tsafe_capability_no_binary_no_install\n");

    const char *inst_cmds[] = {
        "Browse", "Lookup", "Install", "Upgrade", "Uninstall",
        "Archive", "RestoreArchive", "LookupArchives", "RemoveArchive",
        "CheckCapabilities", NULL
    };
    const char *mim_cmds[] = {
        "QueryDeveloperModeStatus", "LookupImage", "QueryNonce",
        "MountImage", "Upload", "CopyDevices", "QueryPersonalizationIdentifiers",
        "QueryCryptexNonce", NULL
    };
    const char *notif_cmds[] = {
        "ObserveNotification", "RelayNotification", "GetValue", NULL
    };
    const char *mis_cmds[] = {
        "Install", "Remove", "Copy", "Lookup", NULL
    };

    TestSpec tests[256];
    int nt = 0;
    add_tests(tests, &nt, "com.apple.mobile.installation_proxy", inst_cmds, 10);
    add_tests(tests, &nt, "com.apple.mobile.mobile_image_mounter", mim_cmds, 8);
    add_tests(tests, &nt, "com.apple.mobile.insecure_notification_proxy", notif_cmds, 3);
    add_tests(tests, &nt, "com.apple.misagent", mis_cmds, 4);

    printf("test_count\t%d\n", nt);

    CFMutableDictionaryRef subopts = empty_dict();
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

    int failures = 0;
    for (int i = 0; i < nt; i++) {
        if (run_one(ctx.matched, &tests[i]) != 0) failures++;
        usleep(50000);
    }

    int alive_final = device_alive(ctx.matched);
    printf("FINAL_device_alive\t%s\n", alive_final ? "yes" : "no");
    printf("FINAL_stability_failures\t%d\n", failures);

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=%d\n", alive_final ? 0 : 1);
    return alive_final ? 0 : 1;
}
