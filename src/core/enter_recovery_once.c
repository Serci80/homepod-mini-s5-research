/*
 * enter_recovery_once.c
 *
 * Kontrollierter Lockdown-Test für AudioAccessory5,1:
 *   preflight     — Connect + StartSession + GetValue (read-only), kein EnterRecovery
 *   send-once     — genau ein AMDeviceEnterRecovery (Lockdown Request EnterRecovery)
 *
 * Verboten by design: PutIntoDFU, StartService, SetValue, Restore, Pair/Unpair.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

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
    void *context, AMDeviceNotificationRef *outNotification,
    CFDictionaryRef options) __attribute__((weak_import));
extern int AMDeviceNotificationUnsubscribe(AMDeviceNotificationRef notification) __attribute__((weak_import));
extern int AMDeviceConnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceEnterRecovery(AMDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef device, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef device) __attribute__((weak_import));
extern const char *AMDErrorString(int error) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done_waiting;
} ProbeContext;

static void cfstr_to_buf(CFStringRef s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s || n == 0) return;
    CFStringGetCString(s, buf, (CFIndex)n, kCFStringEncodingUTF8);
}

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
    } else {
        snprintf(buf, buflen, "<type %lu>", (unsigned long)tid);
    }
}

static const char *amd_name(int rc) {
    if (AMDErrorString) {
        const char *s = AMDErrorString(rc);
        if (s && s[0]) return s;
    }
    return "unknown";
}

static void on_device(AMDeviceNotificationInfo *info, void *context) {
    ProbeContext *ctx = (ProbeContext *)context;
    if (!info || !info->device || info->msg != ADNCI_MSG_CONNECTED) return;

    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(info->device);
    char udid[128] = {0};
    if (idRef) {
        cfstr_to_buf(idRef, udid, sizeof(udid));
        CFRelease(idRef);
    }

    bool match = false;
    if (ctx->target_udid[0] && udid[0] && strcmp(udid, ctx->target_udid) == 0) match = true;
    else if (!ctx->target_udid[0]) match = true;

    if (match && !ctx->matched) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched = info->device;
        ctx->done_waiting = true;
        fprintf(stderr, "MATCH udid=%s\n", udid[0] ? udid : "(none)");
    }
}

static AMDeviceRef wait_for_device(ProbeContext *ctx) {
    CFMutableDictionaryRef options = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!options) return NULL;
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub_err = -1;
    if (AMDeviceNotificationSubscribeWithOptions) {
        sub_err = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, ctx, &note, options);
    }
    CFRelease(options);
    if (sub_err != 0) return NULL;

    for (int i = 0; i < 80 && !ctx->done_waiting; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (AMDeviceNotificationUnsubscribe && note) AMDeviceNotificationUnsubscribe(note);
    return ctx->matched;
}

static int copy_key(AMDeviceRef dev, const char *key, char *out, size_t outlen) {
    CFStringRef keyRef = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
    if (!keyRef) return -1;
    CFTypeRef val = AMDeviceCopyValue(dev, NULL, keyRef);
    CFRelease(keyRef);
    if (!val) return -1;
    cf_to_c(val, out, outlen);
    CFRelease(val);
    return 0;
}

static void print_preflight_keys(AMDeviceRef dev) {
    static const char *keys[] = {
        "ProductType", "DeviceClass", "DeviceName", "ProductVersion",
        "BuildVersion", "HardwareModel", "BoardId", "ChipID",
        "PasswordProtected", "DeviceSupportsLockdown", NULL
    };
    for (int i = 0; keys[i]; i++) {
        char buf[256] = {0};
        if (copy_key(dev, keys[i], buf, sizeof(buf)) == 0) {
            printf("LOCKDOWN_KEY\t%s\t%s\n", keys[i], buf);
        } else {
            printf("LOCKDOWN_KEY\t%s\t(fail)\n", keys[i]);
        }
    }
}

static int run_preflight(AMDeviceRef dev) {
    printf("MODE\tpreflight\n");
    int paired = AMDeviceIsPaired ? AMDeviceIsPaired(dev) : -1;
    printf("AMDeviceIsPaired\t%d\n", paired);

    int rc = AMDeviceConnect(dev);
    printf("AMDeviceConnect\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) return rc;

    rc = AMDeviceStartSession(dev);
    printf("AMDeviceStartSession\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) {
        AMDeviceDisconnect(dev);
        return rc;
    }

    print_preflight_keys(dev);

    char pt[128] = {0};
    copy_key(dev, "ProductType", pt, sizeof(pt));
    printf("PRODUCT_TYPE_CHECK\t%s\n", pt);
    if (strcmp(pt, "AudioAccessory5,1") != 0) {
        printf("WARN\tunexpected_product_type\n");
    }

    rc = AMDeviceStopSession(dev);
    printf("AMDeviceStopSession\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    rc = AMDeviceDisconnect(dev);
    printf("AMDeviceDisconnect\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("ENTER_RECOVERY_SENT\tno\n");
    return 0;
}

static int run_send_once(AMDeviceRef dev) {
    printf("MODE\tsend-once\n");
    printf("REQUEST\tEnterRecovery\n");
    printf("API\tAMDeviceEnterRecovery\n");

    int rc = AMDeviceConnect(dev);
    printf("AMDeviceConnect\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) return rc;

    rc = AMDeviceStartSession(dev);
    printf("AMDeviceStartSession\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) {
        AMDeviceDisconnect(dev);
        return rc;
    }

    print_preflight_keys(dev);

    if (!AMDeviceEnterRecovery) {
        printf("FATAL\tAMDeviceEnterRecovery_not_available\n");
        AMDeviceStopSession(dev);
        AMDeviceDisconnect(dev);
        return 127;
    }

    printf("SENDING\tAMDeviceEnterRecovery\n");
    rc = AMDeviceEnterRecovery(dev);
    printf("AMDeviceEnterRecovery\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("ENTER_RECOVERY_SENT\tyes\n");
    printf("ENTER_RECOVERY_RC\t0x%08X\n", (unsigned)rc);
    printf("ENTER_RECOVERY_NAME\t%s\n", amd_name(rc));

    /* Gerät kann rebooten — Session sauber beenden falls möglich */
    int stop_rc = AMDeviceStopSession(dev);
    printf("AMDeviceStopSession\t0x%08X\t%s\n", (unsigned)stop_rc, amd_name(stop_rc));
    int disc_rc = AMDeviceDisconnect(dev);
    printf("AMDeviceDisconnect\t0x%08X\t%s\n", (unsigned)disc_rc, amd_name(disc_rc));

    return rc;
}

static void usage(const char *argv0) {
    fprintf(stderr, "Usage: %s preflight|send-once [UDID]\n", argv0);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 2;
    }

    const char *mode = argv[1];
    bool send = (strcmp(mode, "send-once") == 0);
    bool preflight = (strcmp(mode, "preflight") == 0);
    if (!send && !preflight) {
        usage(argv[0]);
        return 2;
    }

    ProbeContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 3 && argv[2][0]) {
        strncpy(ctx.target_udid, argv[2], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\tenter_recovery_once\n");
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("TARGET_UDID\t%s\n", ctx.target_udid[0] ? ctx.target_udid : "(auto)");

    AMDeviceRef dev = wait_for_device(&ctx);
    if (!dev) {
        printf("FATAL\tno_device\n");
        printf("PROBE_END\trc=4\n");
        return 4;
    }

    char udid[128] = {0};
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(dev);
    if (idRef) {
        cfstr_to_buf(idRef, udid, sizeof(udid));
        CFRelease(idRef);
    }
    printf("SELECTED_UDID\t%s\n", udid[0] ? udid : "(none)");
    printf("INTERFACE_TYPE\t%d\n", AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(dev) : -1);

    int rc = preflight ? run_preflight(dev) : run_send_once(dev);

    if (AMDeviceRelease) AMDeviceRelease(dev);
    printf("PROBE_END\trc=0x%08X\tname=%s\n", (unsigned)rc, amd_name(rc));
    return rc != 0 ? 1 : 0;
}
