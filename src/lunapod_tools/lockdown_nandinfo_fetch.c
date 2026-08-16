/*
 * lockdown_nandinfo_fetch.c
 * Read-only: fetch ONLY com.apple.disk_usage / NANDInfo via Lockdown GetValue
 * and write raw CFData bytes to private/nand/NANDInfo.bin
 *
 * Allowed: Connect, StartSession, CopyValue, StopSession, Disconnect
 * Forbidden: StartService, SetValue, other domains/keys
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/stat.h>

typedef struct am_device *AMDeviceRef;
typedef struct am_device_notification *AMDeviceNotificationRef;

enum {
    ADNCI_MSG_CONNECTED = 1
};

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
extern int AMDeviceConnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceDisconnect(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStartSession(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceStopSession(AMDeviceRef device) __attribute__((weak_import));
extern CFTypeRef AMDeviceCopyValue(AMDeviceRef device, CFStringRef domain, CFStringRef key) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef device) __attribute__((weak_import));
extern int AMDeviceIsPaired(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef device) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef device) __attribute__((weak_import));

typedef struct {
    char target_udid[128];
    AMDeviceRef matched;
    bool done;
} Ctx;

static void on_device(AMDeviceNotificationInfo *info, void *context) {
    Ctx *ctx = (Ctx *)context;
    if (!info || !info->device || info->msg != ADNCI_MSG_CONNECTED) return;
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(info->device);
    char udid[128] = {0};
    if (idRef) {
        CFStringGetCString(idRef, udid, sizeof(udid), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }
    if (ctx->target_udid[0] && strcmp(udid, ctx->target_udid) == 0 && !ctx->matched) {
        if (AMDeviceRetain) AMDeviceRetain(info->device);
        ctx->matched = info->device;
        ctx->done = true;
        fprintf(stderr, "MATCH\n");
    }
}

static int ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) return S_ISDIR(st.st_mode) ? 0 : -1;
    return mkdir(path, 0700);
}

int main(int argc, char **argv) {
    const char *out_path = "private/nand/NANDInfo.bin";
    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    if (argc >= 2) strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    if (argc >= 3) out_path = argv[2];

    printf("PROBE_START\tnandinfo_fetch\n");
    printf("DOMAIN\tcom.apple.disk_usage\n");
    printf("KEY\tNANDInfo\n");
    printf("OUT\t%s\n", out_path);

    if (ensure_dir("private") != 0 || ensure_dir("private/nand") != 0) {
        /* try nested create from cwd; if out_path absolute, still ok */
        fprintf(stderr, "WARN mkdir private/nand may have failed; continuing\n");
    }

    CFMutableDictionaryRef options = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(options, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);

    AMDeviceNotificationRef note = NULL;
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device, 0, 0, &ctx, &note, options);
    CFRelease(options);
    printf("SUBSCRIBE\t%d\n", sub);
    if (sub != 0) return 3;

    for (int i = 0; i < 50 && !ctx.done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (note) AMDeviceNotificationUnsubscribe(note);
    if (!ctx.matched) {
        printf("FATAL\tno_device\n");
        return 4;
    }

    printf("AMDeviceIsPaired\t%d\n", AMDeviceIsPaired ? AMDeviceIsPaired(ctx.matched) : -1);
    int rc = AMDeviceConnect(ctx.matched);
    printf("AMDeviceConnect\t%d\n", rc);
    if (rc != 0) { if (AMDeviceRelease) AMDeviceRelease(ctx.matched); return 5; }
    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 6;
    }
    printf("SESSION_BUILT\tyes\n");

    /* Verify ProductType only (same device), then ONLY NANDInfo */
    CFTypeRef pt = AMDeviceCopyValue(ctx.matched, NULL, CFSTR("ProductType"));
    char ptbuf[64] = {0};
    if (pt && CFGetTypeID(pt) == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)pt, ptbuf, sizeof(ptbuf), kCFStringEncodingUTF8);
    }
    if (pt) CFRelease(pt);
    printf("ProductType\t%s\n", ptbuf[0] ? ptbuf : "(none)");
    if (strcmp(ptbuf, "AudioAccessory5,1") != 0) {
        printf("UNEXPECTED\twrong_product_type\n");
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 7;
    }

    CFTypeRef val = AMDeviceCopyValue(ctx.matched, CFSTR("com.apple.disk_usage"), CFSTR("NANDInfo"));
    if (!val) {
        printf("RESULT\tFAIL\tNULL\n");
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 8;
    }
    if (CFGetTypeID(val) != CFDataGetTypeID()) {
        printf("RESULT\tFAIL\twrong_type\ttypeID=%lu\n", (unsigned long)CFGetTypeID(val));
        CFRelease(val);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 9;
    }

    CFDataRef data = (CFDataRef)val;
    CFIndex len = CFDataGetLength(data);
    const UInt8 *bytes = CFDataGetBytePtr(data);
    printf("RESULT\tOK\ttype=CFData\tlength=%ld\n", (long)len);

    FILE *f = fopen(out_path, "wb");
    if (!f) {
        printf("FATAL\topen_failed\t%s\n", out_path);
        CFRelease(val);
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 10;
    }
    size_t wrote = fwrite(bytes, 1, (size_t)len, f);
    fclose(f);
    printf("WROTE\t%zu\t%s\n", wrote, out_path);
    CFRelease(val);

    printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
    printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\tok\n");
    return (wrote == (size_t)len) ? 0 : 11;
}
