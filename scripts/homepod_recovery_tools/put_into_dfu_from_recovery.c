/*
 * put_into_dfu_from_recovery.c
 * Match AMRestorableDevice already in Recovery and call PutIntoDFU once.
 * No BootedOS AMDevice required. Without MRE this is expected No-Op.
 *
 * Usage: put_into_dfu_from_recovery [--confirm-yes]
 */
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

typedef struct am_restorable_device *AMRestorableDeviceRef;
typedef struct am_device *AMDeviceRef;

enum {
    kAMRestorableDeviceEventDiscovered = 0,
    kAMRestorableDeviceEventDisappeared = 1,
};

typedef void (*AMRestorableNotificationCallback)(
    AMRestorableDeviceRef device, unsigned int event, unsigned int flags);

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
extern const char *AMDErrorString(int error) __attribute__((weak_import));

static const char *kMREDylib =
    "/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib";
static const unsigned long long kTargetECID = <REDACTED_DEVICE_ID>;
static const int kTargetChipID = 0x8006;
static const int kTargetBoardID = 0x22;

static AMRestorableDeviceRef g_match = NULL;
static int g_callbacks = 0;

static const char *amd_name(int rc) {
    if (AMDErrorString) {
        const char *s = AMDErrorString(rc);
        if (s && s[0]) return s;
    }
    return "unknown";
}

static void cfstr_to_buf(CFStringRef s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s || n == 0) return;
    CFStringGetCString(s, buf, (CFIndex)n, kCFStringEncodingUTF8);
}

static bool identity_ok(AMRestorableDeviceRef device, char *product, size_t n,
                        unsigned long long *ecid_out, int *chip_out, int *board_out) {
    char prod[128] = {0};
    CFStringRef ps = AMRestorableDeviceCopyProductString ? AMRestorableDeviceCopyProductString(device) : NULL;
    if (ps) {
        cfstr_to_buf(ps, prod, sizeof(prod));
        CFRelease(ps);
    }
    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(device) : 0;
    int chip = AMRestorableDeviceGetChipID ? AMRestorableDeviceGetChipID(device) : -1;
    int board = AMRestorableDeviceGetBoardID ? AMRestorableDeviceGetBoardID(device) : -1;
    if (product && n) {
        strncpy(product, prod, n - 1);
        product[n - 1] = '\0';
    }
    if (ecid_out) *ecid_out = ecid;
    if (chip_out) *chip_out = chip;
    if (board_out) *board_out = board;
    bool product_ok = (strcmp(prod, "AudioAccessory5,1") == 0);
    bool ids_ok = (ecid == kTargetECID || ecid == <REDACTED_DEVICE_ID>) &&
                  (chip == kTargetChipID || chip == 32774) &&
                  (board == kTargetBoardID || board == 34);
    return product_ok || ids_ok;
}

static void on_restorable(AMRestorableDeviceRef device, unsigned int event, unsigned int flags) {
    (void)flags;
    g_callbacks++;
    if (!device || event != kAMRestorableDeviceEventDiscovered || g_match) return;

    char product[128] = {0};
    unsigned long long ecid = 0;
    int chip = -1, board = -1;
    if (!identity_ok(device, product, sizeof(product), &ecid, &chip, &board)) {
        printf("SKIP\tidentity_mismatch\tproduct=%s\tecid=0x%llX\n", product, ecid);
        return;
    }
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(device) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(device) : -1;
    printf("MATCH\tproduct=%s\tstate=%d\tusb_pid=0x%04X\tecid=0x%llX\tchip=0x%X\tboard=0x%X\n",
           product, state, pid & 0xFFFF, ecid, chip & 0xFFFF, board & 0xFFFF);
    CFRetain((CFTypeRef)device);
    g_match = device;
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    bool auto_yes = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--confirm-yes") == 0) auto_yes = true;
    }

    printf("PROBE_START\tput_into_dfu_from_recovery\n");
    printf("MRE_DYLIB_PRESENT\t%s\n", access(kMREDylib, R_OK) == 0 ? "yes" : "no");
    void *mre = dlsym(RTLD_DEFAULT, "MREPutIntoDFU");
    printf("MREPutIntoDFU_DLSYM\t%s\n", mre ? "resolved" : "NULL");

    if (!AMRestorableDeviceRegisterForNotifications || !AMRestorableDevicePutIntoDFU) {
        printf("FATAL\tMobileDevice_symbols_missing\n");
        return 2;
    }

    unsigned int client = (unsigned int)AMRestorableDeviceRegisterForNotifications(on_restorable, 0, NULL);
    printf("RegisterForNotifications\t%u\n", client);

    for (int i = 0; i < 100 && !g_match; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }

    if (!g_match) {
        printf("FATAL\tno_restorable_match\tcallbacks=%d\n", g_callbacks);
        if (AMRestorableDeviceUnregisterForNotifications)
            AMRestorableDeviceUnregisterForNotifications(client);
        return 3;
    }

    if (!auto_yes) {
        printf("ABORT\tneed_--confirm-yes\n");
        CFRelease((CFTypeRef)g_match);
        return 4;
    }

    printf("SENDING\tAMRestorableDevicePutIntoDFU\n");
    int rc = AMRestorableDevicePutIntoDFU(g_match);
    printf("AMRestorableDevicePutIntoDFU\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("PUT_INTO_DFU_SENT\tyes\n");
    printf("PUT_INTO_DFU_RC\t0x%08X\n", (unsigned)rc);

    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(g_match) : -1;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(g_match) : -1;
    printf("AFTER\tstate=%d\tusb_pid=0x%04X\n", state, pid & 0xFFFF);

    if (AMRestorableDeviceUnregisterForNotifications)
        AMRestorableDeviceUnregisterForNotifications(client);
    CFRelease((CFTypeRef)g_match);
    printf("PROBE_END\trc=0x%08X\n", (unsigned)rc);
    return rc == 0 ? 0 : 1;
}
