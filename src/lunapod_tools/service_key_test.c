/*
 * service_key_test.c
 * Controlled one-service-at-a-time StartService probe (receive-only).
 *
 * Flow per service:
 *   Connect → StartSession → StartService(name) → wait ≤3s for inbound data → close → StopSession → Disconnect
 *
 * Forbidden: send payloads, tunnel setup, netcat/relay, SetValue, Pair, other services in parallel.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>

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
extern int AMDeviceStartService(AMDeviceRef d, CFStringRef service, int *fd, void *unused) __attribute__((weak_import));
extern int AMDeviceStartServiceWithOptions(AMDeviceRef d, CFStringRef service, CFDictionaryRef options, int *fd) __attribute__((weak_import));
extern int AMDeviceSecureStartService(AMDeviceRef d, CFStringRef service, CFDictionaryRef options, void **conn_out) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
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

static void describe_magic(const unsigned char *buf, ssize_t n) {
    if (n <= 0) {
        printf("magic\tnone\n");
        return;
    }
    if (n >= 8 && memcmp(buf, "bplist00", 8) == 0) {
        printf("magic\tbplist00\n");
        return;
    }
    if (n >= 5 && memcmp(buf, "<?xml", 5) == 0) {
        printf("magic\txml_decl\n");
        return;
    }
    if (n >= 6 && memcmp(buf, "<?xml ", 6) == 0) {
        printf("magic\txml_decl\n");
        return;
    }
    /* printable head? */
    int printable = 1;
    for (ssize_t i = 0; i < n && i < 16; i++) {
        if (buf[i] < 9 || (buf[i] > 13 && buf[i] < 32)) printable = 0;
    }
    printf("magic_first8_hex\t");
    for (ssize_t i = 0; i < n && i < 8; i++) printf("%02x", buf[i]);
    printf("\n");
    printf("magic_printable_prefix\t%s\n", printable ? "yes" : "no");
}

/* Stop heuristics on received bytes (no private payload dump). */
static int should_abort(const unsigned char *buf, ssize_t n) {
    /* Look for obvious shell/token markers in first chunk only as ASCII */
    char tmp[512];
    ssize_t m = n < 500 ? n : 500;
    for (ssize_t i = 0; i < m; i++) {
        unsigned char c = buf[i];
        tmp[i] = (c >= 32 && c < 127) ? (char)c : ' ';
    }
    tmp[m] = 0;
    if (strstr(tmp, "bash") || strstr(tmp, "/bin/sh") || strstr(tmp, "Dropbear") ||
        strstr(tmp, "OpenSSH") || strstr(tmp, "ssh-rsa") || strstr(tmp, "PRIVATE KEY") ||
        strstr(tmp, "BEGIN CERTIFICATE") || strstr(tmp, "AuthToken") ||
        strstr(tmp, "access_token")) {
        return 1;
    }
    return 0;
}

static int wait_recv(int fd, unsigned char *buf, size_t buflen, int timeout_sec, ssize_t *out_n) {
    *out_n = 0;
    fd_set rfds;
    struct timeval tv;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;
    int sel = select(fd + 1, &rfds, NULL, NULL, &tv);
    if (sel < 0) {
        printf("select_err\t%d\n", errno);
        return -1;
    }
    if (sel == 0) {
        printf("server_sends_first\tno\n");
        printf("recv_bytes\t0\n");
        return 0;
    }
    ssize_t n = recv(fd, buf, buflen, 0);
    if (n < 0) {
        printf("recv_err\t%d\n", errno);
        printf("server_sends_first\tunknown\n");
        printf("recv_bytes\t0\n");
        return -1;
    }
    if (n == 0) {
        printf("server_sends_first\tno\n");
        printf("recv_bytes\t0\n");
        printf("recv_note\tEOF\n");
        return 0;
    }
    *out_n = n;
    printf("server_sends_first\tyes\n");
    printf("recv_bytes\t%zd\n", n);
    describe_magic(buf, n);
    return 0;
}

static int probe_one(AMDeviceRef device, const char *service_name) {
    printf("SERVICE_BEGIN\t%s\n", service_name);
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, service_name, kCFStringEncodingUTF8);
    if (!svc) {
        printf("StartService_ok\tno\n");
        printf("error\tCFStringCreateFailed\n");
        printf("SERVICE_END\t%s\n", service_name);
        return -1;
    }

    int fd = -1;
    void *secure_conn = NULL;
    int rc = -1;
    const char *api = "AMDeviceStartService";

    if (AMDeviceStartService) {
        rc = AMDeviceStartService(device, svc, &fd, NULL);
        api = "AMDeviceStartService";
    }
    printf("api\t%s\n", api);
    printf("StartService_rc\t%d\n", rc);
    printf("StartService_ok\t%s\n", (rc == 0 && fd >= 0) ? "yes" : "no");
    printf("fd\t%d\n", fd);

    if (rc != 0 || fd < 0) {
        /* Try SecureStartService as fallback documentation path — still receive-only */
        if (AMDeviceSecureStartService) {
            secure_conn = NULL;
            int src = AMDeviceSecureStartService(device, svc, NULL, &secure_conn);
            printf("SecureStartService_rc\t%d\n", src);
            if (src == 0 && secure_conn && AMDServiceConnectionGetSocket) {
                fd = AMDServiceConnectionGetSocket(secure_conn);
                printf("SecureStartService_ok\tyes\n");
                printf("fd\t%d\n", fd);
                rc = 0;
            } else {
                printf("SecureStartService_ok\tno\n");
            }
        }
    }

    if (rc != 0 || fd < 0) {
        printf("port_or_conn\tnone\n");
        printf("closed_clean\tn/a\n");
        printf("next_harmless_query\tnicht ermittelt (StartService fehlgeschlagen)\n");
        CFRelease(svc);
        printf("SERVICE_END\t%s\n", service_name);
        return rc != 0 ? rc : -1;
    }

    printf("port_or_conn\tsocket_fd=%d\n", fd);

    unsigned char buf[4096];
    ssize_t n = 0;
    wait_recv(fd, buf, sizeof(buf), 3, &n);

    int abort_flag = 0;
    if (n > 0 && should_abort(buf, n)) {
        printf("ABORT\tsuspicious_inbound_markers\n");
        abort_flag = 1;
    }

    /* Close without sending */
    int cl = close(fd);
    printf("close_rc\t%d\n", cl);
    if (secure_conn && AMDServiceConnectionInvalidate) {
        AMDServiceConnectionInvalidate(secure_conn);
    }
    printf("closed_clean\t%s\n", cl == 0 ? "yes" : "no");

    /* Suggested next harmless query — documented from local analysis only */
    if (strstr(service_name, "notification_proxy")) {
        printf("next_harmless_query\tObserveNotification API exists in MobileDevice (not sent this run)\n");
    } else if (strstr(service_name, "lockdown")) {
        printf("next_harmless_query\tLockdown GetValue already validated separately; no extra StartService query this run\n");
    } else if (strstr(service_name, "tunnelservice")) {
        printf("next_harmless_query\tnicht ausgeführt (Tunnelaufbau verboten); nur Empfangsprobe\n");
    } else if (strstr(service_name, "logTransfer")) {
        printf("next_harmless_query\tnicht ermittelt (keine dokumentierte Read-only Capabilities-Abfrage lokal gefunden)\n");
    } else {
        printf("next_harmless_query\tnicht ermittelt\n");
    }

    CFRelease(svc);
    printf("SERVICE_END\t%s\n", service_name);
    return abort_flag ? 99 : 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <UDID> <service-name>\n", argv[0]);
        return 2;
    }

    Ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    strncpy(ctx.target_udid, argv[1], sizeof(ctx.target_udid) - 1);
    const char *service = argv[2];

    printf("PROBE_START\tservice_key_test\n");
    printf("mode\treceive_only\n");
    printf("timeout_sec\t3\n");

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
    if (rc != 0) {
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 5;
    }
    rc = AMDeviceStartSession(ctx.matched);
    printf("AMDeviceStartSession\t%d\n", rc);
    if (rc != 0) {
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 6;
    }

    /* Verify HomePod */
    CFTypeRef pt = AMDeviceCopyValue(ctx.matched, NULL, CFSTR("ProductType"));
    char ptbuf[64] = {0};
    if (pt && CFGetTypeID(pt) == CFStringGetTypeID())
        CFStringGetCString((CFStringRef)pt, ptbuf, sizeof(ptbuf), kCFStringEncodingUTF8);
    if (pt) CFRelease(pt);
    printf("ProductType\t%s\n", ptbuf);
    if (strcmp(ptbuf, "AudioAccessory5,1") != 0) {
        printf("UNEXPECTED\twrong_product_type\n");
        AMDeviceStopSession(ctx.matched);
        AMDeviceDisconnect(ctx.matched);
        if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
        return 7;
    }

    int prc = probe_one(ctx.matched, service);

    printf("AMDeviceStopSession\t%d\n", AMDeviceStopSession(ctx.matched));
    printf("AMDeviceDisconnect\t%d\n", AMDeviceDisconnect(ctx.matched));
    if (AMDeviceRelease) AMDeviceRelease(ctx.matched);
    printf("PROBE_END\trc=%d\n", prc);
    return prc == 99 ? 99 : 0;
}
