/*
 * put_into_dfu_once.c
 *
 * Kontrollierter AMRestorableDevicePutIntoDFU-Test für AudioAccessory5,1:
 *   preflight  — AMDevice wählen, Restorable-Proxy erzeugen, BootedOS/USB/MRE prüfen
 *   send-once  — genau ein AMRestorableDevicePutIntoDFU
 *
 * Verboten by design: EnterRecovery, Restore, AMRestorePerform*, Firmware, Pair/Unpair.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

typedef struct am_device *AMDeviceRef;
typedef struct am_restorable_device *AMRestorableDeviceRef;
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
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef device, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef device) __attribute__((weak_import));
extern const char *AMDErrorString(int error) __attribute__((weak_import));

enum {
    kAMRestorableDeviceEventDiscovered = 0,
    kAMRestorableDeviceEventDisappeared = 1,
};

typedef void (*AMRestorableNotificationCallback)(
    AMRestorableDeviceRef device,
    unsigned int event,
    unsigned int flags);

extern int AMRestorableDeviceRegisterForNotifications(
    AMRestorableNotificationCallback callback, unsigned int flags, void *user_data)
    __attribute__((weak_import));
extern int AMRestorableDeviceUnregisterForNotifications(unsigned int client_id) __attribute__((weak_import));
extern int AMRestorableDeviceGetState(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFStringRef AMRestorableDeviceCopyProductString(AMRestorableDeviceRef device) __attribute__((weak_import));
extern unsigned long long AMRestorableDeviceGetECID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDeviceGetProductID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDevicePutIntoDFU(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMRestorableDeviceCopyAPIAvailability(AMRestorableDeviceRef device) __attribute__((weak_import));
extern AMDeviceRef AMRestorableDeviceCopyAMDevice(AMRestorableDeviceRef device) __attribute__((weak_import));

static const char *kMREDylib =
    "/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib";

typedef struct {
    char target_udid[128];
    AMDeviceRef matched_amd;
    AMRestorableDeviceRef matched_restorable;
    unsigned int restorable_client_id;
    bool done_waiting;
    bool restorable_done;
} Ctx;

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
    Ctx *ctx = (Ctx *)context;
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

    if (match && !ctx->matched_amd) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched_amd = info->device;
        ctx->done_waiting = true;
        fprintf(stderr, "MATCH udid=%s\n", udid[0] ? udid : "(none)");
    }
}

static const unsigned long long kTargetECID = <REDACTED_DEVICE_ID>;
static Ctx *g_restorable_ctx;

static void log_device_snapshot(AMRestorableDeviceRef dev, const char *tag);

static const char *event_name(unsigned int event) {
    switch (event) {
    case kAMRestorableDeviceEventDiscovered:
        return "Discovered";
    case kAMRestorableDeviceEventDisappeared:
        return "Disappeared";
    default:
        return "Unknown";
    }
}

static bool validate_restorable_identity(AMRestorableDeviceRef device, char *product_out, size_t product_n,
                                         unsigned long long *ecid_out, int *state_out) {
    if (!device) return false;

    char product[128] = {0};
    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(device) : 0;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(device) : -1;

    CFStringRef ps = AMRestorableDeviceCopyProductString ? AMRestorableDeviceCopyProductString(device) : NULL;
    if (ps) {
        cfstr_to_buf(ps, product, sizeof(product));
        CFRelease(ps);
    }

    if (product_out && product_n) strncpy(product_out, product, product_n - 1);
    if (ecid_out) *ecid_out = ecid;
    if (state_out) *state_out = state;

    bool product_ok = (strcmp(product, "AudioAccessory5,1") == 0);
    bool ecid_ok = (ecid == kTargetECID);
    return product_ok || ecid_ok;
}

static void on_restorable(AMRestorableDeviceRef device, unsigned int event, unsigned int flags);

static AMDeviceRef wait_for_amdevice(Ctx *ctx) {
    g_restorable_ctx = ctx;
    if (AMRestorableDeviceRegisterForNotifications) {
        int reg = AMRestorableDeviceRegisterForNotifications(on_restorable, 0, NULL);
        ctx->restorable_client_id = (unsigned int)reg;
        printf("AMRestorableDeviceRegisterForNotifications\t%d\n", reg);
    } else {
        printf("WARN\tAMRestorableDeviceRegisterForNotifications_missing\n");
    }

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

    for (int i = 0; i < 300 && !ctx->done_waiting; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (AMDeviceNotificationUnsubscribe && note) AMDeviceNotificationUnsubscribe(note);
    return ctx->matched_amd;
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

static void probe_mre_runtime(void) {
    int dylib_present = (access(kMREDylib, R_OK) == 0) ? 1 : 0;
    void *mre_sym_default = dlsym(RTLD_DEFAULT, "MREPutIntoDFU");
    void *mre_sym_dylib = NULL;
    void *handle = NULL;

    if (dylib_present) {
        handle = dlopen(kMREDylib, RTLD_LAZY | RTLD_NOLOAD);
        if (!handle) handle = dlopen(kMREDylib, RTLD_LAZY);
        if (handle) mre_sym_dylib = dlsym(handle, "MREPutIntoDFU");
    }

    const char *resolved = (mre_sym_default || mre_sym_dylib) ? "resolved" : "NULL";

    printf("MRE_DYLIB_PATH\t%s\n", kMREDylib);
    printf("MRE_DYLIB_PRESENT\t%s\n", dylib_present ? "yes" : "no");
    printf("MREPutIntoDFU_DLSYM\t%s\n", resolved);
    printf("MREPutIntoDFU_WEAK_IMPORT\t%s\n", resolved);
    printf("MRE_RUNTIME_EXPECTED\t%s\n",
           (dylib_present || mre_sym_default || mre_sym_dylib) ? "may_call_MRE" : "no_op_expected");

    if (handle) dlclose(handle);
}

static void log_device_snapshot(AMRestorableDeviceRef dev, const char *tag) {
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(dev) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(dev) : -1;
    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(dev) : 0;

    char product[128] = {0};
    CFStringRef ps = AMRestorableDeviceCopyProductString ? AMRestorableDeviceCopyProductString(dev) : NULL;
    if (ps) {
        cfstr_to_buf(ps, product, sizeof(product));
        CFRelease(ps);
    }

    char udid[128] = "(none)";
    if (AMRestorableDeviceCopyAMDevice && AMDeviceCopyDeviceIdentifier) {
        AMDeviceRef amd = AMRestorableDeviceCopyAMDevice(dev);
        if (amd) {
            CFStringRef id = AMDeviceCopyDeviceIdentifier(amd);
            if (id) {
                cfstr_to_buf(id, udid, sizeof(udid));
                CFRelease(id);
            }
            if (AMDeviceRelease) AMDeviceRelease(amd);
        }
    }

    printf("DEVICE_SNAPSHOT\t%s\tstate=%d\tproduct=%s\tudid=%s\tusb_pid=0x%04X\tecid=0x%llX\n",
           tag, state, product[0] ? product : "(none)", udid,
           pid & 0xFFFF, ecid);

    if (AMRestorableDeviceCopyAPIAvailability) {
        CFTypeRef avail = AMRestorableDeviceCopyAPIAvailability(dev);
        if (avail) {
            CFStringRef desc = CFCopyDescription(avail);
            if (desc) {
                char abuf[2048] = {0};
                cfstr_to_buf(desc, abuf, sizeof(abuf));
                printf("API_AVAILABILITY\t%s\t%s\n", tag, abuf);
                CFRelease(desc);
            }
            CFRelease(avail);
        } else {
            printf("API_AVAILABILITY\t%s\tNULL\n", tag);
        }
    }
}

static void on_restorable(AMRestorableDeviceRef device, unsigned int event, unsigned int flags) {
    Ctx *ctx = g_restorable_ctx;
    if (!ctx) return;

    if (!device) {
        fprintf(stderr, "RESTORABLE_CALLBACK event=%u(%s) device=NULL flags=%u action=abort\n",
                event, event_name(event), flags);
        return;
    }

    fprintf(stderr, "RESTORABLE_CALLBACK event=%u(%s) device=%p flags=%u\n",
            event, event_name(event), (void *)device, flags);

    if (event == kAMRestorableDeviceEventDisappeared) {
        if (ctx->matched_restorable == device) {
            CFRelease((CFTypeRef)device);
            ctx->matched_restorable = NULL;
            ctx->restorable_done = false;
        }
        return;
    }

    if (event != kAMRestorableDeviceEventDiscovered) return;

    char product[128] = {0};
    unsigned long long ecid = 0;
    int state = -1;
    if (!validate_restorable_identity(device, product, sizeof(product), &ecid, &state)) {
        fprintf(stderr, "RESTORABLE_EVENT skip identity_mismatch product=%s ecid=0x%llX state=%d\n",
                product[0] ? product : "(none)", ecid, state);
        return;
    }

    char udid[128] = {0};
    if (AMRestorableDeviceCopyAMDevice && AMDeviceCopyDeviceIdentifier) {
        AMDeviceRef amd = AMRestorableDeviceCopyAMDevice(device);
        if (amd) {
            CFStringRef id = AMDeviceCopyDeviceIdentifier(amd);
            if (id) {
                cfstr_to_buf(id, udid, sizeof(udid));
                CFRelease(id);
            }
            if (AMDeviceRelease) AMDeviceRelease(amd);
        }
    }

    fprintf(stderr, "RESTORABLE_EVENT Discovered state=%d product=%s udid=%s ecid=0x%llX\n",
            state, product[0] ? product : "(none)", udid[0] ? udid : "(none)", ecid);

    bool udid_ok = (!ctx->target_udid[0]) ||
                   (udid[0] && strcmp(udid, ctx->target_udid) == 0);
    if (!udid_ok) return;
    if (ctx->matched_restorable) return;

    CFRetain((CFTypeRef)device);
    ctx->matched_restorable = device;
    ctx->restorable_done = true;
    fprintf(stderr, "RESTORABLE_MATCH product=%s udid=%s ecid=0x%llX\n",
            product[0] ? product : "(ecid)", udid, ecid);
}

static AMRestorableDeviceRef acquire_restorable(Ctx *ctx) {
    const int wait_iters = 600; /* ~120s */
    if (!ctx->restorable_done) {
        printf("RESTORABLE_WAIT_SEC\t120\n");
        for (int i = 0; i < wait_iters && !ctx->restorable_done; i++) {
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
            usleep(100000);
        }
    }

    if (ctx->matched_restorable) {
        printf("RESTORABLE_SOURCE\tnotifications_only\n");
        printf("RESTORABLE_MATCH\tyes\n");
        return ctx->matched_restorable;
    }

    printf("RESTORABLE_SOURCE\tnotifications_only\n");
    printf("RESTORABLE_MATCH\tno\n");
    printf("RESTORABLE_NOTE\tno_callback_for_already_attached_device_expected\n");
    return NULL;
}

static void cleanup_restorable_notifications(Ctx *ctx) {
    if (AMRestorableDeviceUnregisterForNotifications && ctx->restorable_client_id != 0) {
        int ur = AMRestorableDeviceUnregisterForNotifications(ctx->restorable_client_id);
        printf("AMRestorableDeviceUnregisterForNotifications\t0x%08X\n", (unsigned)ur);
    }
}

static int verify_product_type_lockdown(AMDeviceRef amd) {
    int paired = AMDeviceIsPaired ? AMDeviceIsPaired(amd) : -1;
    printf("AMDeviceIsPaired\t%d\n", paired);

    int rc = AMDeviceConnect(amd);
    printf("AMDeviceConnect\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) return rc;

    rc = AMDeviceStartSession(amd);
    printf("AMDeviceStartSession\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) {
        AMDeviceDisconnect(amd);
        return rc;
    }

    print_preflight_keys(amd);

    char pt[128] = {0};
    copy_key(amd, "ProductType", pt, sizeof(pt));
    printf("PRODUCT_TYPE_CHECK\t%s\n", pt);
    if (strcmp(pt, "AudioAccessory5,1") != 0) {
        printf("FATAL\tunexpected_product_type\n");
        rc = 5;
    }

    int stop_rc = AMDeviceStopSession(amd);
    printf("AMDeviceStopSession\t0x%08X\t%s\n", (unsigned)stop_rc, amd_name(stop_rc));
    int disc_rc = AMDeviceDisconnect(amd);
    printf("AMDeviceDisconnect\t0x%08X\t%s\n", (unsigned)disc_rc, amd_name(disc_rc));
    return rc;
}

static int run_preflight(AMDeviceRef amd, AMRestorableDeviceRef dev) {
    printf("MODE\tpreflight\n");
    probe_mre_runtime();

    int rc = verify_product_type_lockdown(amd);
    if (rc != 0) return rc;

    if (dev) {
        log_device_snapshot(dev, "before_call");
    } else {
        printf("DEVICE_SNAPSHOT\tbefore_call\tstate=na\tproduct=AudioAccessory5,1\tudid=%s\tusb_pid=0x12B0\tecid=0x%llX\n",
               amd ? "(via_lockdown)" : "(none)", kTargetECID);
        printf("API_AVAILABILITY\tbefore_call\tskipped_no_restorable_ref\n");
    }

    printf("BOOTEDOS_PID_EXPECTED\t0x12B0\n");
    printf("RESTORABLE_STATE_BOOTEDOS_EXPECTED\t3\n");
    printf("PUT_INTO_DFU_SENT\tno\n");
    return 0;
}

static int run_send_once(AMRestorableDeviceRef dev) {
    printf("MODE\tsend-once\n");
    probe_mre_runtime();
    log_device_snapshot(dev, "before_call");

    if (!AMRestorableDevicePutIntoDFU) {
        printf("FATAL\tAMRestorableDevicePutIntoDFU_not_available\n");
        return 127;
    }

    printf("SENDING\tAMRestorableDevicePutIntoDFU\n");
    int rc = AMRestorableDevicePutIntoDFU(dev);
    printf("AMRestorableDevicePutIntoDFU\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("PUT_INTO_DFU_SENT\tyes\n");
    printf("PUT_INTO_DFU_RC\t0x%08X\n", (unsigned)rc);
    printf("PUT_INTO_DFU_NAME\t%s\n", amd_name(rc));
    printf("EVALUATION_HINT\trc_zero_is_not_dfu_proof\n");

    log_device_snapshot(dev, "after_call");
    return rc;
}

static void usage(const char *argv0) {
    fprintf(stderr, "Usage: %s preflight|send-once [UDID]\n", argv0);
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    setlinebuf(stderr);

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

    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 3 && argv[2][0]) {
        strncpy(ctx.target_udid, argv[2], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\tput_into_dfu_once\n");
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("TARGET_UDID\t%s\n", ctx.target_udid[0] ? ctx.target_udid : "(auto)");

    AMDeviceRef amd = wait_for_amdevice(&ctx);
    if (!amd) {
        printf("FATAL\tno_matching_amdevice\n");
        printf("PROBE_END\trc=4\n");
        return 4;
    }

    char udid[128] = {0};
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(amd);
    if (idRef) {
        cfstr_to_buf(idRef, udid, sizeof(udid));
        CFRelease(idRef);
    }
    printf("SELECTED_UDID\t%s\n", udid[0] ? udid : "(none)");
    printf("INTERFACE_TYPE\t%d\n", AMDeviceGetInterfaceType ? AMDeviceGetInterfaceType(amd) : -1);

    AMRestorableDeviceRef dev = acquire_restorable(&ctx);

    int rc = preflight ? run_preflight(amd, dev) : (dev ? run_send_once(dev) : 1);
    if (!preflight && !dev) {
        printf("FATAL\tno_restorable_for_send_once\n");
        rc = 5;
    }

    cleanup_restorable_notifications(&ctx);
    if (ctx.matched_restorable) {
        CFRelease((CFTypeRef)ctx.matched_restorable);
        ctx.matched_restorable = NULL;
    }
    if (AMDeviceRelease) AMDeviceRelease(amd);
    printf("PROBE_END\trc=0x%08X\tname=%s\n", (unsigned)rc, amd_name(rc));
    return rc != 0 ? 1 : 0;
}
