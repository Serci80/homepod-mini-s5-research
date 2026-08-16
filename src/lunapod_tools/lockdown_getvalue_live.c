/*
 * lockdown_getvalue_live.c
 * Read-only Lockdown GetValue probe via MobileDevice.
 * Allowed: Connect, StartSession, CopyValue/CopyValueWithError, StopSession, Disconnect.
 * Forbidden: StartService, Pair/Unpair, SetValue/RemoveValue, etc.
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
/* Returns retained CFTypeRef value, or NULL on failure. */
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

    int iface = AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(info->device) : -1;
    fprintf(stderr, "EVENT connected udid=%s interfaceType=%d\n", udid[0] ? udid : "(none)", iface);

    bool match = false;
    if (ctx->target_udid[0] && udid[0] && strcmp(udid, ctx->target_udid) == 0) {
        match = true;
    } else if (!ctx->target_udid[0]) {
        match = true;
    }

    if (match && !ctx->matched) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched = info->device;
        ctx->done_waiting = true;
        fprintf(stderr, "MATCH retained device udid=%s\n", udid[0] ? udid : "(none)");
    }
}

/* Returns 0 on OK, amd_err or -1 on failure. Writes value into out_buf if OK. */
static int query_one(AMDeviceRef device, const char *key, char *out_buf, size_t out_len) {
    if (out_buf && out_len) out_buf[0] = '\0';

    CFStringRef keyRef = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
    if (!keyRef) {
        printf("KEY\t%s\tERROR\tCFStringCreateFailed\ttype=-\tvalue=-\tapi=-\tamd_err=-\n", key);
        return -1;
    }

    CFTypeRef value = NULL;
    CFErrorRef error = NULL;
    const char *api = "AMDeviceCopyValue";

    /* Prefer classic CopyValue (CFTypeRef return). Fall back to WithError. */
    if (AMDeviceCopyValue) {
        value = AMDeviceCopyValue(device, NULL, keyRef);
        api = "AMDeviceCopyValue";
    }
    if (!value && AMDeviceCopyValueWithError) {
        api = "AMDeviceCopyValueWithError";
        value = AMDeviceCopyValueWithError(device, NULL, keyRef, &error);
    }

    if (!value) {
        char errbuf[512] = {0};
        long err_code = 0;
        if (error) {
            err_code = (long)CFErrorGetCode(error);
            CFStringRef desc = CFErrorCopyDescription(error);
            if (desc) {
                CFStringGetCString(desc, errbuf, sizeof(errbuf), kCFStringEncodingUTF8);
                CFRelease(desc);
            }
            CFRelease(error);
        }
        printf("KEY\t%s\tFAIL\ttype=-\tvalue=-\tapi=%s\terr_code=%ld\tdetail=%s\n",
               key, api, err_code, errbuf[0] ? errbuf : "NULL_value");
        CFRelease(keyRef);
        return err_code != 0 ? (int)err_code : -1;
    }

    if (error) CFRelease(error);

    char valbuf[1024];
    cf_to_c(value, valbuf, sizeof(valbuf));
    if (out_buf && out_len) {
        strncpy(out_buf, valbuf, out_len - 1);
        out_buf[out_len - 1] = '\0';
    }
    printf("KEY\t%s\tOK\ttype=%s\tvalue=%s\tapi=%s\terr_code=0\n",
           key, cf_type_name(value), valbuf, api);
    CFRelease(value);
    CFRelease(keyRef);
    return 0;
}

static void cleanup_session(AMDeviceRef device, bool session_started, bool connected) {
    if (session_started) {
        int stop_rc = AMDeviceStopSession(device);
        printf("AMDeviceStopSession\t%d\n", stop_rc);
    }
    if (connected) {
        int disc_rc = AMDeviceDisconnect(device);
        printf("AMDeviceDisconnect\t%d\n", disc_rc);
    }
    if (AMDeviceRelease) AMDeviceRelease(device);
}

int main(int argc, char **argv) {
    const char *keys_after_producttype[] = {
        "ProductVersion",
        "BuildVersion",
        "DeviceClass",
        "HardwareModel",
        "BoardId",
        "ChipID",
        "PasswordProtected",
        "DeviceName",
        "ProtocolVersion",
        NULL
    };

    ProbeContext ctx;
    memset(&ctx, 0, sizeof(ctx));

    if (argc >= 2 && argv[1][0]) {
        strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\n");
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("TARGET_UDID\t%s\n", ctx.target_udid[0] ? ctx.target_udid : "(first-connected)");
    printf("SOURCE\tLockdown GetValue via MobileDevice\n");

    CFMutableDictionaryRef options = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!options) {
        fprintf(stderr, "FATAL CFDictionaryCreateMutable failed\n");
        return 2;
    }
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub_err = -1;
    if (AMDeviceNotificationSubscribeWithOptions) {
        sub_err = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, options);
        printf("SUBSCRIBE_WITH_OPTIONS\terr=%d\n", sub_err);
    } else if (AMDeviceNotificationSubscribe) {
        sub_err = AMDeviceNotificationSubscribe(on_device, 0, 0, &ctx, &note);
        printf("SUBSCRIBE\terr=%d\n", sub_err);
    } else {
        fprintf(stderr, "FATAL no subscribe symbol\n");
        CFRelease(options);
        return 2;
    }
    CFRelease(options);

    if (sub_err != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("PAIRING_ACCEPTED\tnicht geprüft\n");
        printf("FATAL\tsubscribe_failed\t%d\n", sub_err);
        return 3;
    }

    for (int i = 0; i < 50 && !ctx.done_waiting; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }

    if (AMDeviceNotificationUnsubscribe && note) {
        AMDeviceNotificationUnsubscribe(note);
    }

    if (!ctx.matched) {
        printf("SESSION_BUILT\tno\n");
        printf("PAIRING_ACCEPTED\tnicht geprüft\n");
        printf("FATAL\tno_matching_device\n");
        return 4;
    }

    char idbuf[128] = {0};
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(ctx.matched);
    if (idRef) {
        CFStringGetCString(idRef, idbuf, sizeof(idbuf), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }
    printf("SELECTED_UDID\t%s\n", idbuf[0] ? idbuf : "(none)");
    int iface = AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(ctx.matched) : -1;
    printf("INTERFACE_TYPE\t%d\n", iface);

    int paired = -1;
    if (AMDeviceIsPaired) {
        paired = AMDeviceIsPaired(ctx.matched);
        printf("AMDeviceIsPaired\t%d\n", paired);
    } else {
        printf("AMDeviceIsPaired\tnicht verfügbar\n");
    }
    const char *pairing_str = (paired == 1) ? "ja" : ((paired == 0) ? "nein" : "nicht geprüft");

    int rc = AMDeviceConnect(ctx.matched);
    printf("AMDeviceConnect\t%d\n", rc);
    if (rc != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("PAIRING_ACCEPTED\t%s\n", pairing_str);
        printf("FATAL\tconnect_failed\t%d\n", rc);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 5;
    }

    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        printf("SESSION_BUILT\tno\n");
        printf("PAIRING_ACCEPTED\t%s\n", pairing_str);
        printf("FATAL\tstart_session_failed\t%d\n", rc);
        cleanup_session(ctx.matched, false, true);
        return 6;
    }

    printf("SESSION_BUILT\tyes\n");
    printf("PAIRING_ACCEPTED\t%s\n", pairing_str);

    char product_type[128] = {0};
    int qrc = query_one(ctx.matched, "ProductType", product_type, sizeof(product_type));
    if (qrc != 0) {
        printf("UNEXPECTED\tProductType_query_failed\trc=%d\n", qrc);
        cleanup_session(ctx.matched, true, true);
        printf("PROBE_END\tunexpected=yes\n");
        return 7;
    }
    if (strcmp(product_type, "AudioAccessory5,1") != 0) {
        printf("UNEXPECTED\twrong_product_type\t%s\n", product_type);
        cleanup_session(ctx.matched, true, true);
        printf("PROBE_END\tunexpected=yes\n");
        return 7;
    }

    for (int i = 0; keys_after_producttype[i]; i++) {
        qrc = query_one(ctx.matched, keys_after_producttype[i], NULL, 0);
        /* Per-key FAIL is a documented result, not an unexpected fatal unless API crashes.
           Continue through remaining allowed keys. */
        (void)qrc;
    }

    cleanup_session(ctx.matched, true, true);
    printf("PROBE_END\tunexpected=no\n");
    return 0;
}
