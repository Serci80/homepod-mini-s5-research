/*
 * restorable_listen_only.c
 *
 * Listen-only: AMRestorableDeviceRegisterForNotifications mit korrekter arm64-ABI.
 * Kein EnterRecovery, kein PutIntoDFU, kein CreateFromAMDevice.
 *
 * Usage: restorable_listen_only [wait_sec]
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct am_restorable_device *AMRestorableDeviceRef;

enum {
    kAMRestorableDeviceEventDiscovered = 0,
    kAMRestorableDeviceEventDisappeared = 1,
};

typedef void (*AMRestorableNotificationCallback)(
    AMRestorableDeviceRef device,
    unsigned int event,
    unsigned int flags);

extern int AMRestorableDeviceRegisterForNotifications(
    AMRestorableNotificationCallback callback,
    unsigned int flags,
    void *user_data) __attribute__((weak_import));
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

static const unsigned long long kTargetECID = <REDACTED_DEVICE_ID>;
static const int kTargetChipID = 0x8006;
static const int kTargetBoardID = 0x22;

typedef struct {
    int callback_count;
    unsigned int client_id;
    AMRestorableDeviceRef retained_recovery;
    bool recovery_logged;
} ListenCtx;

static ListenCtx g_ctx;

static void cfstr_to_buf(CFStringRef s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s || n == 0) return;
    CFStringGetCString(s, buf, (CFIndex)n, kCFStringEncodingUTF8);
}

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

static bool ecid_matches(unsigned long long ecid) {
    return ecid == kTargetECID || ecid == <REDACTED_DEVICE_ID>ULL;
}

static bool read_identity(AMRestorableDeviceRef device, char *product, size_t product_n,
                          unsigned long long *ecid_out, int *state_out, int *chip_out,
                          int *board_out, int *pid_out) {
    if (!device) return false;

    char product_buf[128] = {0};
    CFStringRef ps = AMRestorableDeviceCopyProductString
                         ? AMRestorableDeviceCopyProductString(device)
                         : NULL;
    if (ps) {
        cfstr_to_buf(ps, product_buf, sizeof(product_buf));
        CFRelease(ps);
    }

    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(device) : 0;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(device) : -1;
    int chip = AMRestorableDeviceGetChipID ? AMRestorableDeviceGetChipID(device) : -1;
    int board = AMRestorableDeviceGetBoardID ? AMRestorableDeviceGetBoardID(device) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(device) : -1;

    if (product && product_n) strncpy(product, product_buf, product_n - 1);
    if (ecid_out) *ecid_out = ecid;
    if (state_out) *state_out = state;
    if (chip_out) *chip_out = chip;
    if (board_out) *board_out = board;
    if (pid_out) *pid_out = pid;

    bool product_ok = (strcmp(product_buf, "AudioAccessory5,1") == 0);
    bool ecid_ok = ecid_matches(ecid);
    bool chip_ok = (chip == kTargetChipID || chip == 32774);
    bool board_ok = (board == kTargetBoardID || board == 34);

    return product_ok || (ecid_ok && chip_ok && board_ok);
}

static bool validate_before_action(AMRestorableDeviceRef device, char *product, size_t product_n,
                                   unsigned long long *ecid_out, int *state_out) {
    if (!device) {
        printf("VALIDATE\tabort\treason=null_device_ref\n");
        return false;
    }

    int chip = -1, board = -1, pid = -1;
    if (!read_identity(device, product, product_n, ecid_out, state_out, &chip, &board, &pid)) {
        printf("VALIDATE\tabort\treason=identity_mismatch\tproduct=%s\tecid=0x%llX\tstate=%d\n",
               product[0] ? product : "(none)", ecid_out ? *ecid_out : 0ULL,
               state_out ? *state_out : -1);
        return false;
    }

    if (*state_out < 0) {
        printf("VALIDATE\twarn\tstate_unavailable\n");
    }

    printf("VALIDATE\tok\tproduct=%s\tusb_pid=0x%04X\tstate=%d\tecid=0x%llX\tchip=0x%X\tboard=0x%X\n",
           product[0] ? product : "(none)", pid & 0xFFFF, *state_out,
           *ecid_out, chip & 0xFFFF, board & 0xFFFF);
    return true;
}

static void on_restorable(AMRestorableDeviceRef device, unsigned int event, unsigned int flags) {
    g_ctx.callback_count++;

    if (!device) {
        fprintf(stderr, "RESTORABLE_CALLBACK\t#%d\tevent=%u(%s)\tdevice=NULL\tflags=%u\taction=abort\n",
                g_ctx.callback_count, event, event_name(event), flags);
        printf("RESTORABLE_CALLBACK\t#%d\tFATAL\tnull_device_ref\n", g_ctx.callback_count);
        return;
    }

    char product[128] = {0};
    unsigned long long ecid = 0;
    int state = -1;

    fprintf(stderr,
            "RESTORABLE_CALLBACK\t#%d\tevent=%u(%s)\tdevice=%p\tflags=%u\n",
            g_ctx.callback_count, event, event_name(event), (void *)device, flags);

    if (event == kAMRestorableDeviceEventDisappeared) {
        printf("RESTORABLE_EVENT\t#%d\tDisappeared\tdevice=%p\n",
               g_ctx.callback_count, (void *)device);
        if (g_ctx.retained_recovery == device) {
            CFRelease((CFTypeRef)device);
            g_ctx.retained_recovery = NULL;
            printf("RESTORABLE_REF\treleased\tdisappeared\n");
        }
        return;
    }

    if (event != kAMRestorableDeviceEventDiscovered) {
        printf("RESTORABLE_EVENT\t#%d\tskip\tunknown_event=%u\n", g_ctx.callback_count, event);
        return;
    }

    if (!validate_before_action(device, product, sizeof(product), &ecid, &state)) {
        return;
    }

    CFRetain((CFTypeRef)device);
    if (g_ctx.retained_recovery && g_ctx.retained_recovery != device) {
        CFRelease((CFTypeRef)g_ctx.retained_recovery);
    }
    g_ctx.retained_recovery = device;

    printf("RESTORABLE_EVENT\t#%d\tDiscovered\tdevice=%p\tproduct=%s\tstate=%d\tecid=0x%llX\n",
           g_ctx.callback_count, (void *)device, product, state, ecid);
    printf("RESTORABLE_RECOVERY_REF\t%p\tretained=yes\n", (void *)device);
    g_ctx.recovery_logged = true;
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    setlinebuf(stderr);

    int wait_sec = 60;
    if (argc >= 2) wait_sec = atoi(argv[1]);
    if (wait_sec < 10) wait_sec = 10;
    if (wait_sec > 180) wait_sec = 180;

    printf("PROBE_START\trestorable_listen_only\n");
    printf("MODE\tlisten_only\n");
    printf("TARGET_PRODUCT_TYPE\tAudioAccessory5,1\n");
    printf("TARGET_ECID\t0x%llX\n", kTargetECID);
    printf("PUT_INTO_DFU\tno\n");
    printf("ENTER_RECOVERY\tno\n");
    printf("ACTIVE_ACTION_GATE\texplicit_user_approval_required_before_enter_recovery_or_putintodfu\n");

    if (!AMRestorableDeviceRegisterForNotifications) {
        printf("FATAL\tAMRestorableDeviceRegisterForNotifications_missing\n");
        return 2;
    }

    int reg = AMRestorableDeviceRegisterForNotifications(on_restorable, 0, NULL);
    g_ctx.client_id = (unsigned int)reg;
    printf("AMRestorableDeviceRegisterForNotifications\t%d\n", reg);
    printf("WAIT_SEC\t%d\n", wait_sec);

    for (int i = 0; i < wait_sec * 10; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }

    if (AMRestorableDeviceUnregisterForNotifications && g_ctx.client_id) {
        int ur = AMRestorableDeviceUnregisterForNotifications(g_ctx.client_id);
        printf("AMRestorableDeviceUnregisterForNotifications\t0x%08X\n", (unsigned)ur);
    }

    printf("CALLBACKS_TOTAL\t%d\n", g_ctx.callback_count);
    if (g_ctx.retained_recovery) {
        printf("RESTORABLE_RECOVERY_REF_FINAL\t%p\n", (void *)g_ctx.retained_recovery);
        CFRelease((CFTypeRef)g_ctx.retained_recovery);
        g_ctx.retained_recovery = NULL;
    } else {
        printf("RESTORABLE_RECOVERY_REF_FINAL\tnone\n");
    }

    printf("PROBE_END\trc=%d\n", g_ctx.recovery_logged ? 0 : 1);
    return g_ctx.recovery_logged ? 0 : 1;
}
