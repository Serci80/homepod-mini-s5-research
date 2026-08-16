/*
 * lockdown_domain_sweep.c — Phase 4 Track 1: full Lockdown domain inventory (read-only).
 * Allowed: Connect, StartSession, CopyValue/CopyValueWithError, StopSession, Disconnect.
 * Forbidden: StartService, SetValue, RemoveValue, Pair/Unpair.
 *
 * Usage:
 *   lockdown_domain_sweep --outdir DIR [--udid UDID] [--run-id ID] [--pass N] [--domains FILE]
 *
 * For each domain: GetValue(domain, NULL) twice (pass 1+2 in one invocation, or separate --pass).
 * OK responses saved as XML plist under outdir/plist/<run_id>/<domain>.pass<N>.plist
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <stdbool.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>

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
    AMDeviceNotificationCallback callback, unsigned int u0, unsigned int u1,
    void *context, AMDeviceNotificationRef *out, CFDictionaryRef options) __attribute__((weak_import));
extern int AMDeviceNotificationUnsubscribe(AMDeviceNotificationRef n) __attribute__((weak_import));
extern int AMDeviceConnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef d) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValueWithError(AMDeviceRef d, CFStringRef domain, CFStringRef key, CFErrorRef *error) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

typedef struct {
    char outdir[1024];
    char run_id[128];
    int pass_num;
    char domains_file[1024];
} Config;

static void on_device(AMDeviceNotificationInfo *info, void *ctxp) {
    Ctx *ctx = (Ctx *)ctxp;
    if (!info || !info->device || info->msg != ADNCI_MSG_CONNECTED) return;
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(info->device);
    char udid[128] = {0};
    if (idRef) {
        CFStringGetCString(idRef, udid, sizeof(udid), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }
    bool match = !ctx->target_udid[0] || (udid[0] && !strcmp(udid, ctx->target_udid));
    if (match && !ctx->matched) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched = info->device;
        ctx->done = true;
    }
}

static int mkdir_p(const char *path) {
    char tmp[1024];
    strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    return (mkdir(tmp, 0755) == 0 || errno == EEXIST) ? 0 : -1;
}

static void sanitize_filename(const char *domain, char *out, size_t n) {
    size_t j = 0;
    if (domain[0] == '\0') {
        snprintf(out, n, "_global_");
        return;
    }
    for (size_t i = 0; domain[i] && j + 1 < n; i++) {
        char c = domain[i];
        if (isalnum((unsigned char)c) || c == '-' || c == '_') out[j++] = c;
        else out[j++] = '_';
    }
    out[j] = '\0';
}

static const char *cf_type_name(CFTypeRef obj) {
    if (!obj) return "NULL";
    CFTypeID t = CFGetTypeID(obj);
    if (t == CFStringGetTypeID()) return "CFString";
    if (t == CFNumberGetTypeID()) return "CFNumber";
    if (t == CFBooleanGetTypeID()) return "CFBoolean";
    if (t == CFDataGetTypeID()) return "CFData";
    if (t == CFDictionaryGetTypeID()) return "CFDictionary";
    if (t == CFArrayGetTypeID()) return "CFArray";
    return "CFType";
}

static size_t cf_payload_size(CFTypeRef obj) {
    if (!obj) return 0;
    CFTypeID t = CFGetTypeID(obj);
    if (t == CFDataGetTypeID()) return (size_t)CFDataGetLength((CFDataRef)obj);
    if (t == CFStringGetTypeID()) return (size_t)CFStringGetLength((CFStringRef)obj);
    if (t == CFDictionaryGetTypeID()) return (size_t)CFDictionaryGetCount((CFDictionaryRef)obj);
    if (t == CFArrayGetTypeID()) return (size_t)CFArrayGetCount((CFArrayRef)obj);
    return 1;
}

static const char *classify_status(CFTypeRef value, long err_code, const char *detail) {
    if (value) return "OK";
    if (!detail) detail = "";
    if (strstr(detail, "Invalid domain") || strstr(detail, "invalid domain") ||
        strstr(detail, "DomainNotFound") || strstr(detail, "domain not found"))
        return "InvalidDomain";
    if (strstr(detail, "not permitted") || strstr(detail, "Permission") ||
        strstr(detail, "access denied") || strstr(detail, "NotAllowed"))
        return "PermissionDenied";
    if (strstr(detail, "not supported") || strstr(detail, "Unsupported") ||
        err_code == -402653177)
        return "Unsupported";
    if (strstr(detail, "MissingValue") || strstr(detail, "missing value"))
        return "Unsupported";
    return "Unsupported";
}

static int save_plist(CFTypeRef value, const char *path) {
    if (!value) return -1;
    CFErrorRef err = NULL;
    CFDataRef data = CFPropertyListCreateData(kCFAllocatorDefault, value,
        kCFPropertyListXMLFormat_v1_0, 0, &err);
    if (!data) {
        if (err) CFRelease(err);
        return -1;
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        CFRelease(data);
        return -1;
    }
    fwrite(CFDataGetBytePtr(data), 1, (size_t)CFDataGetLength(data), f);
    fclose(f);
    CFRelease(data);
    return 0;
}

typedef struct {
    CFTypeRef value;
    long err_code;
    char err_detail[512];
    const char *api;
} QResult;

static QResult query(AMDeviceRef dev, const char *domain) {
    QResult r;
    memset(&r, 0, sizeof(r));
    CFStringRef domRef = NULL;
    if (domain && domain[0]) {
        domRef = CFStringCreateWithCString(kCFAllocatorDefault, domain, kCFStringEncodingUTF8);
    }
    CFErrorRef error = NULL;
    r.api = "AMDeviceCopyValue";
    if (AMDeviceCopyValue) r.value = AMDeviceCopyValue(dev, domRef, NULL);
    if (!r.value && AMDeviceCopyValueWithError) {
        r.api = "AMDeviceCopyValueWithError";
        r.value = AMDeviceCopyValueWithError(dev, domRef, NULL, &error);
    }
    if (!r.value && error) {
        r.err_code = (long)CFErrorGetCode(error);
        CFStringRef desc = CFErrorCopyDescription(error);
        if (desc) {
            CFStringGetCString(desc, r.err_detail, sizeof(r.err_detail), kCFStringEncodingUTF8);
            CFRelease(desc);
        }
        CFRelease(error);
    } else if (error) {
        CFRelease(error);
    }
    if (domRef) CFRelease(domRef);
    return r;
}

static QResult query_key(AMDeviceRef dev, const char *domain, const char *key) {
    QResult r;
    memset(&r, 0, sizeof(r));
    CFStringRef domRef = NULL;
    CFStringRef keyRef = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
    if (domain && domain[0]) {
        domRef = CFStringCreateWithCString(kCFAllocatorDefault, domain, kCFStringEncodingUTF8);
    }
    CFErrorRef error = NULL;
    r.api = "AMDeviceCopyValue";
    if (AMDeviceCopyValue) r.value = AMDeviceCopyValue(dev, domRef, keyRef);
    if (!r.value && AMDeviceCopyValueWithError) {
        r.api = "AMDeviceCopyValueWithError";
        r.value = AMDeviceCopyValueWithError(dev, domRef, keyRef, &error);
    }
    if (!r.value && error) {
        r.err_code = (long)CFErrorGetCode(error);
        CFStringRef desc = CFErrorCopyDescription(error);
        if (desc) {
            CFStringGetCString(desc, r.err_detail, sizeof(r.err_detail), kCFStringEncodingUTF8);
            CFRelease(desc);
        }
        CFRelease(error);
    } else if (error) {
        CFRelease(error);
    }
    if (domRef) CFRelease(domRef);
    CFRelease(keyRef);
    return r;
}

static void emit_dict_keys(const char *domain, CFDictionaryRef dict) {
    CFIndex n = CFDictionaryGetCount(dict);
    const void **keys = calloc((size_t)n, sizeof(void *));
    const void **vals = calloc((size_t)n, sizeof(void *));
    if (!keys || !vals) {
        free(keys);
        free(vals);
        return;
    }
    CFDictionaryGetKeysAndValues(dict, keys, vals);
    for (CFIndex i = 0; i < n; i++) {
        char kbuf[256] = {0};
        CFStringGetCString((CFStringRef)keys[i], kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
        printf("KEY\tdomain=%s\tkey=%s\ttype=%s\tsize=%zu\n",
               domain[0] ? domain : "(global)",
               kbuf, cf_type_name((CFTypeRef)vals[i]), cf_payload_size((CFTypeRef)vals[i]));
    }
    free(keys);
    free(vals);
}

static int load_domains(const char *path, char domains[][256], int max_n) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int n = 0;
    char line[512];
    while (n < max_n && fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '#' || *p == '\0' || *p == '\n') continue;
        size_t len = strcspn(p, "#\n\r");
        if (len == 0) continue;
        if (len >= 256) len = 255;
        memcpy(domains[n], p, len);
        domains[n][len] = '\0';
        while (len > 0 && isspace((unsigned char)domains[n][len - 1])) domains[n][--len] = '\0';
        if (domains[n][0]) n++;
    }
    fclose(f);
    return n;
}

static void usage(const char *argv0) {
    fprintf(stderr, "Usage: %s --outdir DIR [--udid UDID] [--run-id ID] [--pass N] [--domains FILE]\n", argv0);
}

int main(int argc, char **argv) {
    Config cfg;
    memset(&cfg, 0, sizeof(cfg));
    strcpy(cfg.run_id, "baseline");
    cfg.pass_num = 1;
    snprintf(cfg.domains_file, sizeof(cfg.domains_file), "%s/lockdown_domain_candidates.txt",
             getenv("LUNAPOD_ROOT") ? getenv("LUNAPOD_ROOT") : ".");

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--outdir") && i + 1 < argc) strncpy(cfg.outdir, argv[++i], sizeof(cfg.outdir) - 1);
        else if (!strcmp(argv[i], "--udid") && i + 1 < argc) { /* handled via env in runner */ (void)0; i++; }
        else if (!strcmp(argv[i], "--run-id") && i + 1 < argc) strncpy(cfg.run_id, argv[++i], sizeof(cfg.run_id) - 1);
        else if (!strcmp(argv[i], "--pass") && i + 1 < argc) cfg.pass_num = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--domains") && i + 1 < argc) strncpy(cfg.domains_file, argv[++i], sizeof(cfg.domains_file) - 1);
        else if (!strcmp(argv[i], "--help")) { usage(argv[0]); return 0; }
    }

    char *udid_arg = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--udid") && i + 1 < argc) udid_arg = argv[++i];
    }

    if (!cfg.outdir[0]) {
        usage(argv[0]);
        return 2;
    }

    char plist_dir[1200];
    snprintf(plist_dir, sizeof(plist_dir), "%s/plist/%s", cfg.outdir, cfg.run_id);
    mkdir_p(plist_dir);

    char domains[128][256];
    int ndom = load_domains(cfg.domains_file, domains, 128);
    if (ndom == 0) {
        fprintf(stderr, "FATAL no domains in %s\n", cfg.domains_file);
        return 3;
    }

    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (udid_arg) strncpy(ctx.target_udid, udid_arg, sizeof(ctx.target_udid) - 1);

    printf("SWEEP_START\tlockdown_domain_sweep\n");
    printf("RUN_ID\t%s\n", cfg.run_id);
    printf("PASS\t%d\n", cfg.pass_num);
    printf("OUTDIR\t%s\n", cfg.outdir);
    printf("DOMAINS_FILE\t%s\n", cfg.domains_file);
    printf("DOMAIN_COUNT\t%d\n", ndom);
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("PAIRING_REQUIRED\tyes\n");
    printf("DDI_REQUIRED\tno\n");
    printf("DEVELOPER_MODE_REQUIRED\tno_for_lockdown_getvalue\n");

    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions ?
        AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, opts) : -1;
    CFRelease(opts);
    if (sub != 0) {
        printf("FATAL\tsubscribe_failed\t%d\n", sub);
        return 4;
    }
    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note && AMDeviceNotificationUnsubscribe) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) {
        printf("FATAL\tno_device\n");
        return 5;
    }

    int paired = AMDeviceIsPaired ? AMDeviceIsPaired(ctx.matched) : -1;
    printf("AMDeviceIsPaired\t%d\n", paired);
    if (AMDeviceConnect(ctx.matched) != 0) {
        printf("FATAL\tconnect_failed\n");
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 6;
    }
    if (AMDeviceStartSession(ctx.matched) != 0) {
        printf("FATAL\tsession_failed\n");
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 7;
    }

    QResult pt = query_key(ctx.matched, NULL, "ProductType");
    char ptbuf[128] = {0};
    if (pt.value && CFGetTypeID(pt.value) == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)pt.value, ptbuf, sizeof(ptbuf), kCFStringEncodingUTF8);
    }
    if (pt.value) CFRelease(pt.value);
    if (strcmp(ptbuf, "AudioAccessory5,1") != 0) {
        printf("FATAL\twrong_product_type\t%s\n", ptbuf);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 8;
    }

    /* Global domain full dict attempt */
    {
        QResult r = query(ctx.matched, NULL);
        const char *dom = "(global)";
        const char *status = classify_status(r.value, r.err_code, r.err_detail);
        char fname[512];
        char safe[256];
        sanitize_filename("", safe, sizeof(safe));
        snprintf(fname, sizeof(fname), "%s/%s.pass%d.plist", plist_dir, safe, cfg.pass_num);
        int saved = (r.value && !strcmp(status, "OK")) ? save_plist(r.value, fname) : -1;
        size_t resp_size = r.value ? cf_payload_size(r.value) : 0;
        int key_count = (r.value && CFGetTypeID(r.value) == CFDictionaryGetTypeID()) ?
            (int)CFDictionaryGetCount((CFDictionaryRef)r.value) : (r.value ? 1 : 0);
        printf("DOMAIN\tdomain=%s\tstatus=%s\tkeys=%d\tresponse_size=%zu\tpass=%d\trequery=single\tplist_saved=%s\tapi=%s\terr_code=%ld\tdetail=%s\n",
               dom, status, key_count, resp_size, cfg.pass_num,
               saved == 0 ? "yes" : "no", r.api, r.err_code,
               r.err_detail[0] ? r.err_detail : "-");
        if (r.value && CFGetTypeID(r.value) == CFDictionaryGetTypeID())
            emit_dict_keys("", (CFDictionaryRef)r.value);
        if (r.value) CFRelease(r.value);
    }

    for (int d = 0; d < ndom; d++) {
        QResult r1 = query(ctx.matched, domains[d]);
        usleep(50000);
        QResult r2 = query(ctx.matched, domains[d]);
        const char *status = classify_status(r1.value, r1.err_code, r1.err_detail);
        char safe[256];
        sanitize_filename(domains[d], safe, sizeof(safe));
        char fname[512];
        snprintf(fname, sizeof(fname), "%s/%s.pass%d.plist", plist_dir, safe, cfg.pass_num);
        int saved = (r1.value && !strcmp(status, "OK")) ? save_plist(r1.value, fname) : -1;
        size_t resp_size = r1.value ? cf_payload_size(r1.value) : 0;
        int key_count = 0;
        if (r1.value && CFGetTypeID(r1.value) == CFDictionaryGetTypeID())
            key_count = (int)CFDictionaryGetCount((CFDictionaryRef)r1.value);
        else if (r1.value) key_count = 1;

        bool requery_stable = false;
        if (r1.value && r2.value) {
            requery_stable = CFEqual(r1.value, r2.value);
        } else if (!r1.value && !r2.value) {
            requery_stable = (r1.err_code == r2.err_code);
        }

        printf("DOMAIN\tdomain=%s\tstatus=%s\tkeys=%d\tresponse_size=%zu\tpass=%d\trequery_stable=%s\tplist_saved=%s\tapi=%s\terr_code=%ld\tdetail=%s\n",
               domains[d], status, key_count, resp_size, cfg.pass_num,
               requery_stable ? "yes" : "no",
               saved == 0 ? "yes" : "no", r1.api, r1.err_code,
               r1.err_detail[0] ? r1.err_detail : "-");

        if (r1.value && CFGetTypeID(r1.value) == CFDictionaryGetTypeID())
            emit_dict_keys(domains[d], (CFDictionaryRef)r1.value);

        if (r1.value) CFRelease(r1.value);
        if (r2.value) CFRelease(r2.value);
    }

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);

    printf("SWEEP_END\trc=0\n");
    return 0;
}
