/*
 * put_into_dfu_phase2.c
 *
 * Phase 2: Listener → EnterRecovery → Restorable-Match → Prompt → PutIntoDFU (1×)
 *
 * Usage: put_into_dfu_phase2 run [UDID] [--confirm-yes]
 *
 * Kein Restore, kein CreateFromAMDevice, kein synthetischer Restorable-Ref.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <stdbool.h>
#include <ctype.h>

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
extern int AMDeviceEnterRecovery(AMDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef device, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceGetInterfaceType(AMDeviceRef device) __attribute__((weak_import));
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
extern int AMRestorableDeviceGetBoardID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDeviceGetChipID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFStringRef AMRestorableDeviceCopyProductString(AMRestorableDeviceRef device) __attribute__((weak_import));
extern unsigned long long AMRestorableDeviceGetECID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDeviceGetProductID(AMRestorableDeviceRef device) __attribute__((weak_import));
extern int AMRestorableDevicePutIntoDFU(AMRestorableDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMRestorableDeviceCopyAPIAvailability(AMRestorableDeviceRef device) __attribute__((weak_import));
extern AMDeviceRef AMRestorableDeviceCopyAMDevice(AMRestorableDeviceRef device) __attribute__((weak_import));

static const char *kMREDylib =
    "/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib";

static const unsigned long long kTargetECID = <REDACTED_DEVICE_ID>;
static const int kTargetChipID = 0x8006;
static const int kTargetBoardID = 0x22;

typedef struct {
    char target_udid[128];
    AMDeviceRef matched_amd;
    AMRestorableDeviceRef matched_restorable;
    AMRestorableDeviceRef pending_device;
    int pending_event;
    bool has_pending;
    unsigned int restorable_client_id;
    bool amd_done;
    bool restorable_done;
    bool enter_recovery_sent;
    bool skip_enter_recovery;
    bool auto_confirm;
    int callback_count;
} Ctx;

static void cfstr_to_buf(CFStringRef s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s || n == 0) return;
    CFStringGetCString(s, buf, (CFIndex)n, kCFStringEncodingUTF8);
}

static const char *amd_name(int rc) {
    if (AMDErrorString) {
        const char *s = AMDErrorString(rc);
        if (s && s[0]) return s;
    }
    return "unknown";
}

static void trim_line(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

static bool ecid_matches(unsigned long long ecid) {
    return ecid == kTargetECID || ecid == <REDACTED_DEVICE_ID>ULL;
}

static bool identity_matches(AMRestorableDeviceRef device, char *product_out, size_t product_n,
                             unsigned long long *ecid_out, int *chip_out, int *board_out) {
    char product[128] = {0};
    CFStringRef ps = AMRestorableDeviceCopyProductString ? AMRestorableDeviceCopyProductString(device) : NULL;
    if (ps) {
        cfstr_to_buf(ps, product, sizeof(product));
        CFRelease(ps);
    }
    unsigned long long ecid = AMRestorableDeviceGetECID ? AMRestorableDeviceGetECID(device) : 0;
    int chip = AMRestorableDeviceGetChipID ? AMRestorableDeviceGetChipID(device) : -1;
    int board = AMRestorableDeviceGetBoardID ? AMRestorableDeviceGetBoardID(device) : -1;

    if (product_out && product_n) strncpy(product_out, product, product_n - 1);
    if (ecid_out) *ecid_out = ecid;
    if (chip_out) *chip_out = chip;
    if (board_out) *board_out = board;

    bool product_ok = (strcmp(product, "AudioAccessory5,1") == 0);
    bool ecid_ok = ecid_matches(ecid);
    bool chip_ok = (chip == kTargetChipID || chip == 32774);
    bool board_ok = (board == kTargetBoardID || board == 34);

    return product_ok || (ecid_ok && chip_ok && board_ok);
}

static Ctx *g_restorable_ctx;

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
    if (!device) {
        printf("VALIDATE\tabort\treason=null_device_ref\n");
        return false;
    }

    char product[128] = {0};
    unsigned long long ecid = 0;
    int chip = -1, board = -1;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(device) : -1;
    identity_matches(device, product, sizeof(product), &ecid, &chip, &board);

    if (product_out && product_n) strncpy(product_out, product, product_n - 1);
    if (ecid_out) *ecid_out = ecid;
    if (state_out) *state_out = state;

    if (!identity_matches(device, NULL, 0, NULL, NULL, NULL)) {
        printf("VALIDATE\tabort\treason=identity_mismatch\tproduct=%s\tecid=0x%llX\tstate=%d\n",
               product[0] ? product : "(none)", ecid, state);
        return false;
    }

    if (state < 0) {
        printf("VALIDATE\twarn\tstate_unavailable\n");
    }

    printf("VALIDATE\tok\tproduct=%s\tstate=%d\tecid=0x%llX\tchip=0x%X\tboard=0x%X\n",
           product[0] ? product : "(none)", state, ecid, chip & 0xFFFF, board & 0xFFFF);
    return true;
}

static bool try_match_restorable(Ctx *ctx, unsigned int event, AMRestorableDeviceRef device) {
    if (!device) return false;
    if (event != kAMRestorableDeviceEventDiscovered) {
        printf("RESTORABLE_EVENT\tskip\tevent=%s\n", event_name(event));
        return false;
    }

    char product[128] = {0};
    unsigned long long ecid = 0;
    int state = -1;
    if (!validate_restorable_identity(device, product, sizeof(product), &ecid, &state)) {
        return false;
    }

    int chip = -1, board = -1;
    identity_matches(device, NULL, 0, NULL, &chip, &board);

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

    printf("RESTORABLE_EVENT\tevent=Discovered\tstate=%d\tproduct=%s\tudid=%s\tecid=0x%llX\tchip=0x%X\tboard=0x%X\n",
           state, product[0] ? product : "(none)", udid[0] ? udid : "(none)",
           ecid, chip & 0xFFFF, board & 0xFFFF);

    if (!ctx->enter_recovery_sent) {
        printf("RESTORABLE_EVENT\tskipped_before_enter_recovery\n");
        return false;
    }
    if (ctx->matched_restorable) return false;

    if (ctx->target_udid[0] && udid[0] && strcmp(udid, ctx->target_udid) != 0) {
        printf("RESTORABLE_EVENT\tudid_mismatch\n");
        return false;
    }

    CFRetain((CFTypeRef)device);
    ctx->matched_restorable = device;
    ctx->restorable_done = true;
    printf("RESTORABLE_MATCH\tyes\tproduct=%s\tecid=0x%llX\tchip=0x%X\tboard=0x%X\tstate=%d\n",
           product, ecid, chip & 0xFFFF, board & 0xFFFF, state);
    return true;
}

static void process_pending_restorable(Ctx *ctx) {
    if (!ctx->has_pending || !ctx->pending_device) return;
    try_match_restorable(ctx, (unsigned int)ctx->pending_event, ctx->pending_device);
    ctx->has_pending = false;
    ctx->pending_device = NULL;
    ctx->pending_event = -1;
}

static void on_restorable(AMRestorableDeviceRef device, unsigned int event, unsigned int flags) {
    Ctx *ctx = g_restorable_ctx;
    if (!ctx) return;

    ctx->callback_count++;
    if (!device) {
        fprintf(stderr,
                "RESTORABLE_CALLBACK_RAW\t#%d\tevent=%u(%s)\tdevice=NULL\tflags=%u\taction=abort\n",
                ctx->callback_count, event, event_name(event), flags);
        return;
    }

    fprintf(stderr,
            "RESTORABLE_CALLBACK_RAW\t#%d\tevent=%u(%s)\tdevice=%p\tflags=%u\n",
            ctx->callback_count, event, event_name(event), (void *)device, flags);

    if (event == kAMRestorableDeviceEventDisappeared) {
        if (ctx->matched_restorable == device) {
            CFRelease((CFTypeRef)device);
            ctx->matched_restorable = NULL;
            ctx->restorable_done = false;
        }
        return;
    }

    if (event != kAMRestorableDeviceEventDiscovered) return;

    ctx->pending_device = device;
    ctx->pending_event = (int)event;
    ctx->has_pending = true;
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
        ctx->amd_done = true;
        printf("AMDEVICE_MATCH\tudid=%s\n", udid);
    }
}

static void pump_ctx(Ctx *ctx, int iterations) {
    for (int i = 0; i < iterations; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        if (ctx->has_pending) process_pending_restorable(ctx);
        usleep(100000);
    }
}

static int register_restorable_listener(Ctx *ctx) {
    if (!AMRestorableDeviceRegisterForNotifications) {
        printf("FATAL\tAMRestorableDeviceRegisterForNotifications_missing\n");
        return 1;
    }
    g_restorable_ctx = ctx;
    int reg = AMRestorableDeviceRegisterForNotifications(on_restorable, 0, NULL);
    ctx->restorable_client_id = (unsigned int)reg;
    printf("AMRestorableDeviceRegisterForNotifications\t%d\n", reg);
    return (reg > 0) ? 0 : 2;
}

static AMDeviceRef wait_for_amdevice(Ctx *ctx, int max_iters) {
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
    printf("AMDeviceNotificationSubscribe\t%d\n", sub_err);
    if (sub_err != 0) return NULL;

    for (int i = 0; i < max_iters && !ctx->amd_done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        if (ctx->has_pending) process_pending_restorable(ctx);
        usleep(100000);
    }
    if (AMDeviceNotificationUnsubscribe && note) AMDeviceNotificationUnsubscribe(note);
    return ctx->matched_amd;
}

static int send_enter_recovery(AMDeviceRef amd) {
    printf("API\tAMDeviceEnterRecovery\n");
    int rc = AMDeviceConnect(amd);
    printf("AMDeviceConnect\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) return rc;

    rc = AMDeviceStartSession(amd);
    printf("AMDeviceStartSession\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    if (rc != 0) {
        AMDeviceDisconnect(amd);
        return rc;
    }

    if (!AMDeviceEnterRecovery) {
        printf("FATAL\tAMDeviceEnterRecovery_not_available\n");
        AMDeviceStopSession(amd);
        AMDeviceDisconnect(amd);
        return 127;
    }

    printf("SENDING\tAMDeviceEnterRecovery\n");
    rc = AMDeviceEnterRecovery(amd);
    printf("AMDeviceEnterRecovery\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("ENTER_RECOVERY_SENT\t%s\n", (rc == 0) ? "yes" : "no");

    int stop_rc = AMDeviceStopSession(amd);
    printf("AMDeviceStopSession\t0x%08X\t%s\n", (unsigned)stop_rc, amd_name(stop_rc));
    int disc_rc = AMDeviceDisconnect(amd);
    printf("AMDeviceDisconnect\t0x%08X\t%s\n", (unsigned)disc_rc, amd_name(disc_rc));
    return rc;
}

static void probe_mre_runtime(void) {
    int dylib_present = (access(kMREDylib, R_OK) == 0) ? 1 : 0;
    void *mre_sym = dlsym(RTLD_DEFAULT, "MREPutIntoDFU");
    const char *resolved = mre_sym ? "resolved" : "NULL";
    printf("MRE_DYLIB_PRESENT\t%s\n", dylib_present ? "yes" : "no");
    printf("MREPutIntoDFU_DLSYM\t%s\n", resolved);
    printf("PUTINTODFU_SYMBOL_SOURCE\t%s\n",
           mre_sym ? "dlsym_RTLD_DEFAULT" : "MobileDevice_only_expected_no_op");
}

static void log_snapshot(AMRestorableDeviceRef dev, const char *tag) {
    char product[128] = {0};
    unsigned long long ecid = 0;
    int chip = -1, board = -1;
    int state = AMRestorableDeviceGetState ? AMRestorableDeviceGetState(dev) : -1;
    int pid = AMRestorableDeviceGetProductID ? AMRestorableDeviceGetProductID(dev) : -1;
    identity_matches(dev, product, sizeof(product), &ecid, &chip, &board);
    printf("DEVICE_SNAPSHOT\t%s\tstate=%d\tproduct=%s\tusb_pid=0x%04X\tecid=0x%llX\tchip=0x%X\tboard=0x%X\n",
           tag, state, product, pid & 0xFFFF, ecid, chip & 0xFFFF, board & 0xFFFF);
}

static bool confirm_putintodfu(bool auto_confirm) {
    if (auto_confirm) {
        printf("PUTINTODFU_CONFIRM\tauto_yes\n");
        return true;
    }
    const char *env = getenv("PUTINTODFU_CONFIRM");
    if (env && strcmp(env, "yes") == 0) {
        printf("PUTINTODFU_CONFIRM\tenv_yes\n");
        return true;
    }

    FILE *tty = fopen("/dev/tty", "r+");
    if (!tty) tty = stdin;
    fprintf(tty, "\nSEND PUTINTODFU? [yes/NO] ");
    fflush(tty);

    const char *wait_env = getenv("PUTINTODFU_WAIT_AT_PROMPT");
    if (wait_env && strcmp(wait_env, "1") == 0) {
        if (tty != stdin) fclose(tty);
        printf("PUTINTODFU_CONFIRM\twaiting_at_prompt\n");
        fflush(stdout);
        for (;;)
            pause();
    }

    char buf[64] = {0};
    if (!fgets(buf, sizeof(buf), tty)) {
        if (tty != stdin) fclose(tty);
        printf("PUTINTODFU_CONFIRM\taborted_no_input\n");
        return false;
    }
    if (tty != stdin) fclose(tty);
    trim_line(buf);
    printf("PUTINTODFU_CONFIRM\tuser_input=%s\n", buf[0] ? buf : "(empty)");
    return (strcmp(buf, "yes") == 0);
}

static int run_phase2(Ctx *ctx) {
    printf("MODE\tphase2\n");
    printf("ACTIVE_ACTION_GATE\texplicit_user_approval_required_before_putintodfu\n");
    printf("TARGET_ECID\t0x%llX\n", kTargetECID);
    printf("TARGET_CPID\t0x%X\n", kTargetChipID);
    printf("TARGET_BDID\t0x%X\n", kTargetBoardID);

    int rc = register_restorable_listener(ctx);
    if (rc != 0) return rc;

    AMDeviceRef amd = NULL;
    if (!ctx->skip_enter_recovery) {
        amd = wait_for_amdevice(ctx, 120);
        if (!amd) {
            printf("FATAL\tno_bootedos_amdevice\n");
            return 4;
        }
        char udid[128] = {0};
        CFStringRef idRef = AMDeviceCopyDeviceIdentifier(amd);
        if (idRef) {
            cfstr_to_buf(idRef, udid, sizeof(udid));
            CFRelease(idRef);
        }
        printf("SELECTED_UDID\t%s\n", udid);

        rc = send_enter_recovery(amd);
        ctx->enter_recovery_sent = (rc == 0);
        if (rc != 0) return rc;
    } else {
        printf("ENTER_RECOVERY_SENT\tskipped_already_in_recovery\n");
        ctx->enter_recovery_sent = true;
    }

    printf("RESTORABLE_WAIT_AFTER_RECOVERY_SEC\t180\n");
    for (int i = 0; i < 1800 && !ctx->restorable_done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        if (ctx->has_pending) process_pending_restorable(ctx);
        usleep(100000);
    }

    if (!ctx->matched_restorable) {
        printf("FATAL\tno_restorable_match_after_recovery\n");
        printf("RESTORABLE_CALLBACKS_TOTAL\t%d\n", ctx->callback_count);
        return 5;
    }

    printf("RESTORABLE_REF\t%p\n", (void *)ctx->matched_restorable);
    printf("RESTORABLE_REF_VALID\treal_callback_non_null\n");
    probe_mre_runtime();
    log_snapshot(ctx->matched_restorable, "before_putintodfu");

    if (!confirm_putintodfu(ctx->auto_confirm)) {
        printf("PUT_INTO_DFU_SENT\tno\n");
        printf("ABORT\tuser_declined_putintodfu\n");
        return 0;
    }

    if (!AMRestorableDevicePutIntoDFU) {
        printf("FATAL\tAMRestorableDevicePutIntoDFU_not_available\n");
        return 127;
    }

    printf("SENDING\tAMRestorableDevicePutIntoDFU\n");
    rc = AMRestorableDevicePutIntoDFU(ctx->matched_restorable);
    printf("AMRestorableDevicePutIntoDFU\t0x%08X\t%s\n", (unsigned)rc, amd_name(rc));
    printf("PUT_INTO_DFU_SENT\tyes\n");
    printf("PUT_INTO_DFU_RC\t0x%08X\n", (unsigned)rc);
    printf("PUT_INTO_DFU_NAME\t%s\n", amd_name(rc));
    log_snapshot(ctx->matched_restorable, "after_putintodfu");
    return rc;
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    setlinebuf(stderr);

    if (argc < 2 || strcmp(argv[1], "run") != 0) {
        fprintf(stderr, "Usage: %s run [UDID] [--confirm-yes]\n", argv[0]);
        return 2;
    }

    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--confirm-yes") == 0) ctx.auto_confirm = true;
        else if (strcmp(argv[i], "--already-in-recovery") == 0) ctx.skip_enter_recovery = true;
        else if (!ctx.target_udid[0]) strncpy(ctx.target_udid, argv[i], sizeof(ctx.target_udid) - 1);
    }

    printf("PROBE_START\tput_into_dfu_phase2\n");
    printf("TARGET_UDID\t%s\n", ctx.target_udid[0] ? ctx.target_udid : "(auto)");

    int rc = run_phase2(&ctx);

    if (AMRestorableDeviceUnregisterForNotifications && ctx.restorable_client_id != 0) {
        int ur = AMRestorableDeviceUnregisterForNotifications(ctx.restorable_client_id);
        printf("AMRestorableDeviceUnregisterForNotifications\t0x%08X\n", (unsigned)ur);
    }
    if (ctx.matched_amd && AMDeviceRelease) AMDeviceRelease(ctx.matched_amd);
    if (ctx.matched_restorable) {
        CFRelease((CFTypeRef)ctx.matched_restorable);
        ctx.matched_restorable = NULL;
    }

    printf("PROBE_END\trc=0x%08X\tname=%s\n", (unsigned)rc, amd_name(rc));
    return (rc == 0) ? 0 : 1;
}
