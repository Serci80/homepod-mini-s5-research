/*
 * lockdown_domains_probe.c
 * Read-only Lockdown domain/property inventory via MobileDevice.
 * Allowed: Connect, StartSession, CopyValue/CopyValueWithError, StopSession, Disconnect.
 * Forbidden: StartService, SetValue, RemoveValue, Pair/Unpair, etc.
 *
 * Documented query set (small):
 *  A) Global domain (NULL) — selected keys
 *  B) Named domains with key=NULL (full domain dict if supported)
 *  C) Named domains with a few known property keys if (B) fails or to expand dict keys
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

typedef struct am_device *AMDeviceRef;
typedef struct am_device_notification *AMDeviceNotificationRef;

enum {
    ADNCI_MSG_CONNECTED = 1,
    ADNCI_MSG_DISCONNECTED = 2,
    ADNCI_MSG_UNSUBSCRIBED = 3
};

typedef struct {
    AMDeviceRef device;
    unsigned int msg;
    unsigned int unused[3];
} AMDeviceNotificationInfo;

typedef void (*AMDeviceNotificationCallback)(AMDeviceNotificationInfo *info, void *context);

extern int AMDeviceNotificationSubscribeWithOptions(
    AMDeviceNotificationCallback callback,
    unsigned int unused0,
    unsigned int unused1,
    void *context,
    AMDeviceNotificationRef *outNotification,
    CFDictionaryRef options) __attribute__((weak_import));

extern int AMDeviceNotificationSubscribe(
    AMDeviceNotificationCallback callback,
    unsigned int unused0,
    unsigned int unused1,
    void *context,
    AMDeviceNotificationRef *outNotification) __attribute__((weak_import));

extern int AMDeviceNotificationUnsubscribe(AMDeviceNotificationRef notification) __attribute__((weak_import));
extern int AMDeviceConnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef device, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValueWithError(AMDeviceRef device, CFStringRef domain, CFStringRef key, CFErrorRef *error) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef device) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done_waiting;
} ProbeContext;

static void cf_to_c(CFTypeRef obj, char *buf, size_t buflen) {
    buf[0] = '\0';
    if (!obj || buflen == 0) return;
    CFTypeID tid = CFGetTypeID(obj);
    if (tid == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)obj, buf, (CFIndex)buflen, kCFStringEncodingUTF8);
    } else if (tid == CFNumberGetTypeID()) {
        long long v = 0;
        CFNumberGetValue((CFNumberRef)obj, kCFNumberLongLongType, &v);
        snprintf(buf, buflen, "%lld", v);
    } else if (tid == CFBooleanGetTypeID()) {
        snprintf(buf, buflen, "%s", CFBooleanGetValue((CFBooleanRef)obj) ? "true" : "false");
    } else if (tid == CFDataGetTypeID()) {
        snprintf(buf, buflen, "<CFData length=%ld>", (long)CFDataGetLength((CFDataRef)obj));
    } else if (tid == CFDictionaryGetTypeID()) {
        snprintf(buf, buflen, "<CFDictionary count=%ld>", (long)CFDictionaryGetCount((CFDictionaryRef)obj));
    } else if (tid == CFArrayGetTypeID()) {
        snprintf(buf, buflen, "<CFArray count=%ld>", (long)CFArrayGetCount((CFArrayRef)obj));
    } else {
        CFStringRef desc = CFCopyDescription(obj);
        if (desc) {
            CFStringGetCString(desc, buf, (CFIndex)buflen, kCFStringEncodingUTF8);
            CFRelease(desc);
        } else {
            snprintf(buf, buflen, "<CFTypeID %lu>", (unsigned long)tid);
        }
    }
}

static const char *cf_type_name(CFTypeRef obj) {
    if (!obj) return "NULL";
    CFTypeID tid = CFGetTypeID(obj);
    if (tid == CFStringGetTypeID()) return "CFString";
    if (tid == CFNumberGetTypeID()) return "CFNumber";
    if (tid == CFBooleanGetTypeID()) return "CFBoolean";
    if (tid == CFDataGetTypeID()) return "CFData";
    if (tid == CFDictionaryGetTypeID()) return "CFDictionary";
    if (tid == CFArrayGetTypeID()) return "CFArray";
    return "CFType";
}

/* Redact sensitive scalar values in output. */
static void redact_value(const char *key, char *valbuf, size_t buflen) {
    if (!key || !valbuf) return;
    if (strcmp(key, "SerialNumber") == 0 ||
        strcmp(key, "UniqueDeviceID") == 0 ||
        strcmp(key, "UniqueChipID") == 0 ||
        strcmp(key, "WiFiAddress") == 0 ||
        strcmp(key, "BluetoothAddress") == 0 ||
        strcmp(key, "EthernetMacAddress") == 0) {
        snprintf(valbuf, buflen, "[REDACTED]");
    }
}

static void on_device(AMDeviceNotificationInfo *info, void *context) {
    ProbeContext *ctx = (ProbeContext *)context;
    if (!info || !info->device) return;
    if (info->msg != ADNCI_MSG_CONNECTED) return;

    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(info->device);
    char udid[128] = {0};
    if (idRef) {
        CFStringGetCString(idRef, udid, sizeof(udid), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }

    bool match = false;
    if (ctx->target_udid[0] && udid[0] && strcmp(udid, ctx->target_udid) == 0) match = true;
    else if (!ctx->target_udid[0]) match = true;

    if (match && !ctx->matched) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched = info->device;
        ctx->done_waiting = true;
        fprintf(stderr, "MATCH udid=%s iface=%d\n",
                udid[0] ? udid : "(none)",
                AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(info->device) : -1);
    }
}

typedef struct {
    CFTypeRef value;
    long err_code;
    char err_detail[512];
    const char *api;
} QueryResult;

static QueryResult copy_value(AMDeviceRef device, const char *domain, const char *key) {
    QueryResult r;
    memset(&r, 0, sizeof(r));
    r.api = "AMDeviceCopyValue";

    CFStringRef domainRef = NULL;
    CFStringRef keyRef = NULL;
    if (domain && domain[0]) {
        domainRef = CFStringCreateWithCString(kCFAllocatorDefault, domain, kCFStringEncodingUTF8);
    }
    if (key && key[0]) {
        keyRef = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
    }

    CFErrorRef error = NULL;
    if (AMDeviceCopyValue) {
        r.value = AMDeviceCopyValue(device, domainRef, keyRef);
        r.api = "AMDeviceCopyValue";
    }
    if (!r.value && AMDeviceCopyValueWithError) {
        r.api = "AMDeviceCopyValueWithError";
        r.value = AMDeviceCopyValueWithError(device, domainRef, keyRef, &error);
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

    if (domainRef) CFRelease(domainRef);
    if (keyRef) CFRelease(keyRef);
    return r;
}

static void print_result(const char *domain, const char *key, QueryResult *r) {
    const char *dom = (domain && domain[0]) ? domain : "(global)";
    const char *k = (key && key[0]) ? key : "(null-key)";
    if (!r->value) {
        printf("RESULT\tdomain=%s\tkey=%s\tstatus=FAIL\ttype=-\tvalue=-\tapi=%s\terr_code=%ld\tdetail=%s\n",
               dom, k, r->api, r->err_code, r->err_detail[0] ? r->err_detail : "NULL_value");
        return;
    }

    char valbuf[2048];
    cf_to_c(r->value, valbuf, sizeof(valbuf));
    if (key && key[0]) redact_value(key, valbuf, sizeof(valbuf));

    printf("RESULT\tdomain=%s\tkey=%s\tstatus=OK\ttype=%s\tvalue=%s\tapi=%s\terr_code=0\tdetail=-\n",
           dom, k, cf_type_name(r->value), valbuf, r->api);

    /* If dictionary, emit each entry as Domain-Key row. */
    if (CFGetTypeID(r->value) == CFDictionaryGetTypeID()) {
        CFDictionaryRef dict = (CFDictionaryRef)r->value;
        CFIndex count = CFDictionaryGetCount(dict);
        const void **keys = calloc((size_t)count, sizeof(void *));
        const void **vals = calloc((size_t)count, sizeof(void *));
        if (keys && vals) {
            CFDictionaryGetKeysAndValues(dict, keys, vals);
            for (CFIndex i = 0; i < count; i++) {
                char kbuf[256] = {0};
                char vbuf[1024] = {0};
                cf_to_c((CFTypeRef)keys[i], kbuf, sizeof(kbuf));
                cf_to_c((CFTypeRef)vals[i], vbuf, sizeof(vbuf));
                redact_value(kbuf, vbuf, sizeof(vbuf));
                printf("DICT_ENTRY\tdomain=%s\tkey=%s\tstatus=OK\ttype=%s\tvalue=%s\tapi=dict-expand\terr_code=0\tdetail=-\n",
                       dom, kbuf, cf_type_name((CFTypeRef)vals[i]), vbuf);
            }
        }
        free(keys);
        free(vals);
    }
}

static void cleanup_session(AMDeviceRef device, bool session_started, bool connected) {
    if (session_started) printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(device));
    if (connected) printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(device));
    if (AMDeviceRelease) AMDeviceRelease(device);
}

int main(int argc, char **argv) {
    /* Documented global keys (NULL domain). */
    const char *global_keys[] = {
        "ProductType",
        "ProductVersion",
        "BuildVersion",
        "DeviceClass",
        "HardwareModel",
        "ProtocolVersion",
        "DeviceName",
        "PasswordProtected",
        "BoardId",
        "ChipID",
        "MobileDeviceMinimumVersion",
        NULL
    };

    /* Documented domains: first try key=NULL (full dict), then listed keys. */
    typedef struct { const char *domain; const char *keys[8]; } DomainSpec;
    DomainSpec domains[] = {
        { "com.apple.disk_usage", { "TotalDiskCapacity", "TotalDataCapacity", "TotalDataAvailable", "AmountRestoreAvailable", NULL } },
        { "com.apple.mobile.battery", { NULL } },
        { "com.apple.mobile.iTunes", { NULL } },
        { "com.apple.international", { NULL } },
        { "com.apple.fairplay", { NULL } },
        { "com.apple.mobile.internal", { NULL } },
        { NULL, { NULL } }
    };

    ProbeContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2 && argv[1][0]) {
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\tlockdown_domains\n");
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("TARGET_UDID\t%s\n", ctx.target_udid[0] ? ctx.target_udid : "(first-connected)");
    printf("SOURCE\tLockdown GetValue via MobileDevice\n");

    CFMutableDictionaryRef options = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!options) return 2;
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub_err = -1;
    if (AMDeviceNotificationSubscribeWithOptions) {
        sub_err = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, options);
        printf("SUBSCRIBE_WITH_OPTIONS\terr=%d\n", sub_err);
    } else {
        sub_err = AMDeviceNotificationSubscribe(on_device, 0, 0, &ctx, &note);
        printf("SUBSCRIBE\terr=%d\n", sub_err);
    }
    CFRelease(options);
    if (sub_err != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("FATAL\tsubscribe_failed\t%d\n", sub_err);
        return 3;
    }

    for (int i = 0; i < 50 && !ctx.done_waiting; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (AMDeviceNotificationUnsubscribe && note) AMDeviceNotificationUnsubscribe(note);

    if (!ctx.matched) {
        printf("SESSION_BUILT\tno\n");
        printf("FATAL\tno_matching_device\n");
        return 4;
    }

    int paired = AMDeviceIsPaired ? AMDeviceIsPaired(ctx.matched) : -1;
    printf("AMDeviceIsPaired\t%d\n", paired);
    printf("INTERFACE_TYPE\t%d\n", AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(ctx.matched) : -1);

    int rc = AMDeviceConnect(ctx.matched);
    printf("AMDeviceConnect\t%d\n", rc);
    if (rc != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("FATAL\tconnect_failed\t%d\n", rc);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 5;
    }

    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("FATAL\tstart_session_failed\t%d\n", rc);
        cleanup_session(ctx.matched, false, true);
        return 6;
    }
    printf("SESSION_BUILT\tyes\n");
    printf("PAIRING_ACCEPTED\t%s\n", paired == 1 ? "ja" : (paired == 0 ? "nein" : "nicht geprüft"));

    /* Verify ProductType first. */
    {
        QueryResult r = copy_value(ctx.matched, NULL, "ProductType");
        print_result(NULL, "ProductType", &r);
        char pt[128] = {0};
        if (r.value) cf_to_c(r.value, pt, sizeof(pt));
        if (r.value) CFRelease(r.value);
        if (strcmp(pt, "AudioAccessory5,1") != 0) {
            printf("UNEXPECTED\twrong_product_type\t%s\n", pt[0] ? pt : "(empty)");
            cleanup_session(ctx.matched, true, true);
            printf("PROBE_END\tunexpected=yes\n");
            return 7;
        }
    }

    printf("SECTION\tglobal_keys\n");
    for (int i = 0; global_keys[i]; i++) {
        if (strcmp(global_keys[i], "ProductType") == 0) continue; /* already done */
        QueryResult r = copy_value(ctx.matched, NULL, global_keys[i]);
        print_result(NULL, global_keys[i], &r);
        if (r.value) CFRelease(r.value);
    }

    printf("SECTION\tnamed_domains\n");
    for (int d = 0; domains[d].domain; d++) {
        const char *dom = domains[d].domain;
        printf("DOMAIN_BEGIN\t%s\n", dom);

        /* B) key = NULL → full domain if supported */
        {
            QueryResult r = copy_value(ctx.matched, dom, NULL);
            print_result(dom, NULL, &r);
            if (r.value) CFRelease(r.value);
        }

        /* C) explicit keys */
        for (int k = 0; domains[d].keys[k]; k++) {
            QueryResult r = copy_value(ctx.matched, dom, domains[d].keys[k]);
            print_result(dom, domains[d].keys[k], &r);
            if (r.value) CFRelease(r.value);
        }
        printf("DOMAIN_END\t%s\n", dom);
    }

    cleanup_session(ctx.matched, true, true);
    printf("PROBE_END\tunexpected=no\n");
    return 0;
}
