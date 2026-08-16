/*
 * property_inventory_probe.c
 * Read-only Lockdown GetValue for a fixed candidate list (TSV file).
 * Columns: key_source, domain, key
 * domain "(global)" => NULL domain for AMDeviceCopyValue.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <stdbool.h>
#include <ctype.h>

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
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef d, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

typedef struct {
    char source[64];
    char domain[128];
    char key[128];
} Candidate;

static bool is_sensitive_key(const char *key) {
    if (!key) return false;
    static const char *subs[] = {
        "Nonce", "UUID", "ChipID", "Serial", "DeviceID", "MAC", "Address",
        "BUID", "IMEI", "ECID", "WiFi", "Bluetooth", "Ethernet", NULL
    };
    for (int i = 0; subs[i]; i++) {
        if (strcasestr(key, subs[i])) return true;
    }
    return false;
}

static const char *cf_type_name(CFTypeRef obj) {
    if (!obj) return "-";
    CFTypeID t = CFGetTypeID(obj);
    if (t == CFStringGetTypeID()) return "CFString";
    if (t == CFNumberGetTypeID()) return "CFNumber";
    if (t == CFBooleanGetTypeID()) return "CFBoolean";
    if (t == CFDataGetTypeID()) return "CFData";
    if (t == CFDictionaryGetTypeID()) return "CFDictionary";
    if (t == CFArrayGetTypeID()) return "CFArray";
    return "CFType";
}

static void format_value(CFTypeRef obj, const char *key, char *buf, size_t n, bool *sensitive_only) {
    buf[0] = '\0';
    *sensitive_only = false;
    if (!obj) { snprintf(buf, n, "-"); return; }
    if (is_sensitive_key(key)) {
        *sensitive_only = true;
        snprintf(buf, n, "present");
        return;
    }
    CFTypeID t = CFGetTypeID(obj);
    if (t == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)obj, buf, (CFIndex)n, kCFStringEncodingUTF8);
    } else if (t == CFNumberGetTypeID()) {
        long long v = 0;
        CFNumberGetValue((CFNumberRef)obj, kCFNumberLongLongType, &v);
        snprintf(buf, n, "%lld", v);
    } else if (t == CFBooleanGetTypeID()) {
        snprintf(buf, n, CFBooleanGetValue((CFBooleanRef)obj) ? "true" : "false");
    } else if (t == CFDataGetTypeID()) {
        snprintf(buf, n, "<CFData length=%ld>", (long)CFDataGetLength((CFDataRef)obj));
    } else if (t == CFDictionaryGetTypeID()) {
        snprintf(buf, n, "<CFDictionary count=%ld>", (long)CFDictionaryGetCount((CFDictionaryRef)obj));
    } else if (t == CFArrayGetTypeID()) {
        snprintf(buf, n, "<CFArray count=%ld>", (long)CFArrayGetCount((CFArrayRef)obj));
    } else {
        snprintf(buf, n, "<CFType>");
    }
}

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

static int load_candidates(const char *path, Candidate **out, size_t *out_n) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[512];
    size_t cap = 256, n = 0;
    Candidate *arr = calloc(cap, sizeof(Candidate));
    if (!arr) { fclose(f); return -1; }
    if (!fgets(line, sizeof(line), f)) { fclose(f); free(arr); return -1; }
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *p1 = strchr(line, '\t');
        char *p2 = p1 ? strchr(p1 + 1, '\t') : NULL;
        if (!p1 || !p2) continue;
        *p1 = 0; *p2 = 0;
        if (n >= cap) {
            cap *= 2;
            Candidate *tmp = realloc(arr, cap * sizeof(Candidate));
            if (!tmp) break;
            arr = tmp;
        }
        strncpy(arr[n].source, line, sizeof(arr[n].source) - 1);
        strncpy(arr[n].domain, p1 + 1, sizeof(arr[n].domain) - 1);
        strncpy(arr[n].key, p2 + 1, sizeof(arr[n].key) - 1);
        n++;
    }
    fclose(f);
    *out = arr;
    *out_n = n;
    return 0;
}

static CFTypeRef query(AMDeviceRef dev, const char *domain, const char *key, long *err_code, char *err_detail, size_t edlen) {
    CFStringRef dref = NULL, kref = NULL;
    if (domain && domain[0] && strcmp(domain, "(global)") != 0)
        dref = CFStringCreateWithCString(kCFAllocatorDefault, domain, kCFStringEncodingUTF8);
    if (key && key[0])
        kref = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
    CFTypeRef val = AMDeviceCopyValue ? AMDeviceCopyValue(dev, dref, kref) : NULL;
    if (!val) {
        *err_code = -1;
        snprintf(err_detail, edlen, "NULL_value");
    }
    if (dref) CFRelease(dref);
    if (kref) CFRelease(kref);
    return val;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s candidates.tsv [udid]\n", argv[0]);
        return 2;
    }
    Candidate *cands = NULL;
    size_t nc = 0;
    if (load_candidates(argv[1], &cands, &nc) != 0 || nc == 0) {
        printf("FATAL\tcannot_load_candidates\n");
        return 3;
    }

    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 3 && argv[2][0])
        strncpy(ctx.target_udid, argv[2], sizeof(ctx.target_udid) - 1);

    printf("PROBE_START\tproperty_inventory_lockdown\n");
    printf("SOURCE\tLockdown_GetValue_via_MobileDevice\n");
    printf("CANDIDATES\t%zu\n", nc);

    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, opts);
    CFRelease(opts);
    printf("SUBSCRIBE\t%d\n", sub);
    if (sub != 0) return 4;
    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) { printf("FATAL\tno_device\n"); free(cands); return 5; }

    int rc = AMDeviceConnect(ctx.matched);
    printf("AMDeviceConnect\t%d\n", rc);
    if (rc != 0) { if (AMDeviceRelease) AMDeviceRelease(ctx.matched); free(cands); return 6; }
    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        free(cands);
        return 7;
    }

    for (size_t i = 0; i < nc; i++) {
        long err_code = 0;
        char err_detail[256] = {0};
        CFTypeRef val = query(ctx.matched, cands[i].domain, cands[i].key, &err_code, err_detail, sizeof(err_detail));
        const char *readable = val ? "yes" : "no";
        const char *status = val ? "OK" : "FAIL";
        char vbuf[512];
        bool sens = false;
        if (val) {
            format_value(val, cands[i].key, vbuf, sizeof(vbuf), &sens);
        } else {
            if (is_sensitive_key(cands[i].key)) snprintf(vbuf, sizeof(vbuf), "not_present");
            else snprintf(vbuf, sizeof(vbuf), "-");
        }
        printf("ENTRY\tkey_source=%s\tdomain=%s\tkey=%s\tchannel=lockdown\treadable=%s\tstatus=%s\trc=%ld\ttype=%s\tvalue=%s\tsensitive_only=%s\tdetail=%s\n",
               cands[i].source, cands[i].domain, cands[i].key, readable, status,
               val ? 0L : err_code, val ? cf_type_name(val) : "-", vbuf,
               sens || is_sensitive_key(cands[i].key) ? "yes" : "no",
               err_detail[0] ? err_detail : "-");
        if (val) CFRelease(val);
    }

    AMDeviceStopSession(ctx.matched);
    AMDeviceDisconnect(ctx.matched);
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=0\n");
    free(cands);
    return 0;
}
