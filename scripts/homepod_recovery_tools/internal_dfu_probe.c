/*
 * internal_dfu_probe.c — Live probe of Apple-internal DFU/SWD host APIs.
 * EnterRecovery → Restorable match → CopySerialDeviceSWDName → PutIntoDFU → observe.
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
enum {
    kAMRestorableDeviceEventDiscovered = 0,
    kAMRestorableDeviceEventDisappeared = 1,
};

typedef struct {
    AMDeviceRef device;
    unsigned int msg;
    unsigned int unused[3];
} AMDeviceNotificationInfo;

typedef void (*AMDeviceNotificationCallback)(AMDeviceNotificationInfo *info, void *context);
typedef void (*AMRestorableNotificationCallback)(
    AMRestorableDeviceRef device, unsigned int event, unsigned int flags);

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
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef device) __attribute__((weak_import));
extern const char *AMDErrorString(int error) __attribute__((weak_import));

extern int AMRestorableDeviceRegisterForNotifications(
    AMRestorableNotificationCallback callback, unsigned int flags, void *user_data)
    __attribute__((weak_import));
extern int AMRestorableDeviceUnregisterForNotifications(unsigned int client_id)
    __attribute__((weak_import));
extern int AMRestorableDeviceGetState(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDeviceGetBoardID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDeviceGetChipID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFStringRef AMRestorableDeviceCopyProductString(AMRestorableDeviceRef device)
    __attribute__((weak_import));
extern unsigned long long AMRestorableDeviceGetECID(AMRestorableDeviceRef device)
    __attribute__((weak_import));
extern int AMRestorableDeviceGetProductID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDevicePutIntoDFU(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFStringRef AMRestorableDeviceCopySerialDeviceSWDName(AMRestorableDeviceRef device)
    __attribute__((weak_import));
extern void *AMRestorableDeviceCopyDFUModeDevice(AMRestorableDeviceRef device)
    __attribute__((weak_import));
extern void *AMRestorableDeviceGetDFUModeDevice(AMRestorableDeviceRef device)
    __attribute__((weak_import));
/* EnableExtraDFUDevices: ABI unklar — nicht live aufrufen (SIGBUS in Probe). */

static const char *kMRE =
    "/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib";
static const char *kTargetUDID = ""; /* set to <YOUR_UDID> or leave empty to match any */
static const unsigned long long kECID = 0ULL; /* set to <YOUR_ECID>; 0 matches AudioAccessory5,1 by product fallback */

static AMDeviceRef g_amd = NULL;
static AMRestorableDeviceRef g_rest = NULL;
static bool g_amd_done = false;
static bool g_rest_done = false;
static bool g_want_restorable = false;

static const char *nm(int rc) {
    if (AMDErrorString) {
        const char *s = AMDErrorString(rc);
        if (s && s[0]) return s;
    }
    return "unknown";
}

static void cf_to(CFStringRef s, char *buf, size_t n) {
    buf[0] = '\0';
    if (s) CFStringGetCString(s, buf, (CFIndex)n, kCFStringEncodingUTF8);
}

static void on_dev(AMDeviceNotificationInfo *info, void *ctx) {
    (void)ctx;
    if (!info || !info->device || info->msg != ADNCI_MSG_CONNECTED || g_amd_done) return;
    char udid[128] = {0};
    CFStringRef id = AMDeviceCopyDeviceIdentifier ? AMDeviceCopyDeviceIdentifier(info->device) : NULL;
    if (id) {
        cf_to(id, udid, sizeof(udid));
        CFRelease(id);
    }
    if (kTargetUDID[0] && strcmp(udid, kTargetUDID) != 0) return;
    if (AMDeviceRetain) AMDeviceRetain(info->device);
    g_amd = info->device;
    g_amd_done = true;
    printf("AMDEVICE\t%s\n", udid);
}

static void on_rest(AMRestorableDeviceRef device, unsigned int event, unsigned int flags) {
    (void)flags;
    if (!device || event != kAMRestorableDeviceEventDiscovered || g_rest_done) return;
    if (!g_want_restorable) return;
    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(device) : 0;
    char product[128] = {0};
    CFStringRef ps = AMRestorableDeviceCopyProductString ? AMRestorableDeviceCopyProductString(device) : NULL;
    if (ps) {
        cf_to(ps, product, sizeof(product));
        CFRelease(ps);
    }
    if (ecid != kECID && strcmp(product, "AudioAccessory5,1") != 0) return;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(device) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(device) : -1;
    printf("RESTORABLE\tproduct=%s\tstate=%d\tusb_pid=0x%04X\tecid=0x%llX\n",
           product, state, pid & 0xFFFF, ecid);
    CFRetain((CFTypeRef)device);
    g_rest = device;
    g_rest_done = true;
}

int main(void) {
    setlinebuf(stdout);
    printf("PROBE_START\tinternal_dfu_probe\n");
    printf("MRE_PRESENT\t%s\n", access(kMRE, R_OK) == 0 ? "yes" : "no");
    printf("MREPutIntoDFU\t%s\n", dlsym(RTLD_DEFAULT, "MREPutIntoDFU") ? "resolved" : "NULL");
    printf("MREAstrisCreateConnection\t%s\n",
           dlsym(RTLD_DEFAULT, "MREAstrisCreateConnection") ? "resolved" : "NULL");

    printf("EnableExtraDFUDevices\tskipped_abi_unsafe\n");

    unsigned int rid = 0;
    if (AMRestorableDeviceRegisterForNotifications) {
        rid = (unsigned int)AMRestorableDeviceRegisterForNotifications(on_rest, 0, NULL);
        printf("RestorableRegister\t%u\n", rid);
    }

    CFMutableDictionaryRef opts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(opts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions
                  ? AMDeviceNotificationSubscribeWithOptions(on_dev, 0, 0, NULL, &note, opts)
                  : -1;
    CFRelease(opts);
    printf("AMDeviceSubscribe\t%d\n", sub);

    for (int i = 0; i < 80 && !g_amd_done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (!g_amd) {
        printf("FATAL\tno_amdevice\n");
        return 2;
    }

    int rc = AMDeviceConnect(g_amd);
    printf("Connect\t0x%08X\t%s\n", (unsigned)rc, nm(rc));
    rc = AMDeviceStartSession(g_amd);
    printf("StartSession\t0x%08X\t%s\n", (unsigned)rc, nm(rc));
    printf("SENDING\tEnterRecovery\n");
    rc = AMDeviceEnterRecovery(g_amd);
    printf("EnterRecovery\t0x%08X\t%s\n", (unsigned)rc, nm(rc));
    AMDeviceStopSession(g_amd);
    AMDeviceDisconnect(g_amd);

    g_want_restorable = true;
    for (int i = 0; i < 150 && !g_rest_done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }

    if (!g_rest) {
        printf("FATAL\tno_restorable_after_recovery\n");
        return 3;
    }

    if (AMRestorableDeviceCopySerialDeviceSWDName) {
        CFStringRef swd = AMRestorableDeviceCopySerialDeviceSWDName(g_rest);
        char buf[256] = {0};
        if (swd) {
            cf_to(swd, buf, sizeof(buf));
            CFRelease(swd);
            printf("SWDName\t%s\n", buf[0] ? buf : "(empty)");
        } else {
            printf("SWDName\tNULL\n");
        }
    } else {
        printf("SWDName\tsymbol_missing\n");
    }

    void *dfu1 = AMRestorableDeviceCopyDFUModeDevice ? AMRestorableDeviceCopyDFUModeDevice(g_rest) : NULL;
    void *dfu2 = AMRestorableDeviceGetDFUModeDevice ? AMRestorableDeviceGetDFUModeDevice(g_rest) : NULL;
    printf("CopyDFUModeDevice\t%p\n", dfu1);
    printf("GetDFUModeDevice\t%p\n", dfu2);

    printf("SENDING\tPutIntoDFU\n");
    rc = AMRestorableDevicePutIntoDFU(g_rest);
    printf("PutIntoDFU\t0x%08X\t%s\n", (unsigned)rc, nm(rc));

    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(g_rest) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(g_rest) : -1;
    printf("AFTER\tstate=%d\tusb_pid=0x%04X\n", state, pid & 0xFFFF);

    dfu1 = AMRestorableDeviceCopyDFUModeDevice ? AMRestorableDeviceCopyDFUModeDevice(g_rest) : NULL;
    dfu2 = AMRestorableDeviceGetDFUModeDevice ? AMRestorableDeviceGetDFUModeDevice(g_rest) : NULL;
    printf("CopyDFUModeDevice_after\t%p\n", dfu1);
    printf("GetDFUModeDevice_after\t%p\n", dfu2);

    if (AMRestorableDeviceCopySerialDeviceSWDName) {
        CFStringRef swd = AMRestorableDeviceCopySerialDeviceSWDName(g_rest);
        char buf[256] = {0};
        if (swd) {
            cf_to(swd, buf, sizeof(buf));
            CFRelease(swd);
            printf("SWDName_after\t%s\n", buf[0] ? buf : "(empty)");
        } else {
            printf("SWDName_after\tNULL\n");
        }
    }

    if (note && AMDeviceNotificationUnsubscribe) AMDeviceNotificationUnsubscribe(note);
    if (rid && AMRestorableDeviceUnregisterForNotifications)
        AMRestorableDeviceUnregisterForNotifications(rid);
    if (g_rest) CFRelease((CFTypeRef)g_rest);
    if (g_amd && AMDeviceRelease) AMDeviceRelease(g_amd);
    printf("PROBE_END\n");
    return 0;
}
