/*
 * usb_reconnect_monitor.c
 * USB-Reconnect-Szenario: notification_proxy über Kabel-Trennung hinweg.
 *
 * Ablauf:
 *   1. Observer + Observe-Registrierung
 *   2. TRANSPORT_EVENT bei Disconnect (Socket-Loss oder ADNCI DISCONNECTED)
 *   3. Warten auf Gerät via USBMux
 *   4. Lockdown-Session + notification_proxy neu
 *   5. Observe erneut registrieren, post-reconnect lauschen
 *
 * Usage:
 *   usb_reconnect_monitor [--udid UDID] [--outdir DIR]
 *       [--wait-reconnect SEC] [--listen-post SEC]
 */
#include <CoreFoundation/CoreFoundation.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

enum { kPlistXml = 100 };
enum { ADNCI_MSG_CONNECTED = 1, ADNCI_MSG_DISCONNECTED = 2 };

typedef struct am_device *AMDeviceRef;
typedef struct am_device_notification *AMDeviceNotificationRef;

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
extern int AMDeviceSecureStartService(AMDeviceRef d, CFStringRef service, CFDictionaryRef options, void **conn_out) __attribute__((weak_import));
extern int AMDServiceConnectionGetSocket(void *conn) __attribute__((weak_import));
extern void AMDServiceConnectionInvalidate(void *conn) __attribute__((weak_import));
extern int AMDServiceConnectionSendMessage(void *conn, CFDictionaryRef dict, int format) __attribute__((weak_import));
extern CFStringRef AMDeviceCopyDeviceIdentifier(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRetain(AMDeviceRef d) __attribute__((weak_import));
extern void AMDeviceRelease(AMDeviceRef d) __attribute__((weak_import));

static const char *kNotifService = "com.apple.mobile.insecure_notification_proxy";

static const char *kObserveNames[] = {
    "com.apple.mobile.lockdown.host_attached",
    "com.apple.mobile.lockdown.host_detached",
    "com.apple.mobile.lockdown.device_name_changed",
    "com.apple.mobile.lockdown.developer_mode_status",
    "com.apple.mobile.lockdown.pair",
    "com.apple.mobile.application_installed",
    "com.apple.mobile.application_uninstalled",
    "com.apple.mobile.lockdown.sync_cancelled",
    "com.apple.mobile.lockdown.sync_finished_requesting_full_sync",
    "com.apple.mobile.lockdown.sync_lock_request",
    "com.apple.mobile.lockdown.wireless_sync_failed",
    "com.apple.mobile.lockdown.backup_did_finish",
    "com.apple.mobile.lockdown.activation_state",
    "com.apple.mobile.data_sync.sync_did_start",
    "com.apple.mobile.data_sync.sync_did_finish",
    NULL
};

typedef struct {
    char target_udid[128];
    char outdir[1024];
    int wait_reconnect_sec;
    int listen_post_sec;

    AMDeviceNotificationRef subscription;
    AMDeviceRef device;
    bool initial_connected;
    bool disconnect_logged;
    bool reconnect_logged;
    bool reconnect_ready;
    bool stop_monitor;

    void *notif_conn;
    int notif_fd;
    int phase;
    int relay_events;
    int transport_events;
    char observed[32][128];
    int observed_count;
} MonitorCtx;

static void iso_timestamp_now(char *buf, size_t n) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm tm;
    gmtime_r(&tv.tv_sec, &tm);
    strftime(buf, n, "%Y-%m-%dT%H:%M:%SZ", &tm);
}

static void log_transport(MonitorCtx *ctx, const char *type, const char *detail) {
    char ts[32];
    iso_timestamp_now(ts, sizeof(ts));
    ctx->transport_events++;
    printf("TRANSPORT_EVENT\tphase=%d\ttype=%s\ttimestamp=%s\tdetail=%s\n",
           ctx->phase, type, ts, detail ? detail : "");
    fflush(stdout);
}

static bool udid_matches(AMDeviceRef dev, const char *target) {
    if (!dev) return false;
    CFStringRef idRef = AMDeviceCopyDeviceIdentifier(dev);
    char udid[128] = {0};
    if (idRef) {
        CFStringGetCString(idRef, udid, sizeof(udid), kCFStringEncodingUTF8);
        CFRelease(idRef);
    }
    if (!target[0]) return true;
    return udid[0] && !strcmp(udid, target);
}

static void on_device_event(AMDeviceNotificationInfo *info, void *ctxp) {
    MonitorCtx *ctx = (MonitorCtx *)ctxp;
    if (!info || !info->device) return;
    if (!udid_matches(info->device, ctx->target_udid)) return;

    if (info->msg == ADNCI_MSG_DISCONNECTED) {
        if (!ctx->disconnect_logged) {
            log_transport(ctx, "usb_disconnected", "ADNCI_MSG_DISCONNECTED");
            ctx->disconnect_logged = true;
        }
        if (ctx->notif_conn && AMDServiceConnectionInvalidate) {
            AMDServiceConnectionInvalidate(ctx->notif_conn);
            ctx->notif_conn = NULL;
            ctx->notif_fd = -1;
        }
        if (ctx->device) {
            if (AMDeviceStopSession) AMDeviceStopSession(ctx->device);
            if (AMDeviceDisconnect) AMDeviceDisconnect(ctx->device);
            if (AMDeviceRelease) AMDeviceRelease(ctx->device);
            ctx->device = NULL;
        }
        ctx->reconnect_ready = false;
        return;
    }

    if (info->msg == ADNCI_MSG_CONNECTED) {
        if (!ctx->initial_connected) {
            if (AMDeviceRetain) AMDeviceRetain(info->device);
            ctx->device = info->device;
            ctx->initial_connected = true;
            log_transport(ctx, "usb_initial_present", "ADNCI_MSG_CONNECTED");
            return;
        }
        if (ctx->disconnect_logged && !ctx->reconnect_logged) {
            if (AMDeviceRetain) AMDeviceRetain(info->device);
            ctx->device = info->device;
            ctx->reconnect_logged = true;
            ctx->reconnect_ready = true;
            log_transport(ctx, "usb_reconnected", "ADNCI_MSG_CONNECTED");
        }
    }
}

static int send_observe(void *conn, const char *name) {
    CFStringRef n = CFStringCreateWithCString(kCFAllocatorDefault, name, kCFStringEncodingUTF8);
    CFMutableDictionaryRef req = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(req, CFSTR("Command"), CFSTR("ObserveNotification"));
    CFDictionarySetValue(req, CFSTR("Name"), n);
    int rc = AMDServiceConnectionSendMessage(conn, req, kPlistXml);
    CFRelease(req);
    CFRelease(n);
    return rc;
}

static void record_observed(MonitorCtx *ctx, const char *name) {
    if (!name || !name[0]) return;
    for (int i = 0; i < ctx->observed_count; i++) {
        if (!strcmp(ctx->observed[i], name)) return;
    }
    if (ctx->observed_count < 32)
        strncpy(ctx->observed[ctx->observed_count++], name, 127);
}

static void log_relay(CFDictionaryRef dict, MonitorCtx *ctx, long elapsed_ms) {
    char ts[32];
    iso_timestamp_now(ts, sizeof(ts));
    ctx->relay_events++;
    printf("RELAY_EVENT\tphase=%d\tevent_index=%d\ttimestamp=%s\telapsed_ms=%ld\n",
           ctx->phase, ctx->relay_events, ts, elapsed_ms);

    CFTypeRef cmd = CFDictionaryGetValue(dict, CFSTR("Command"));
    CFTypeRef name = CFDictionaryGetValue(dict, CFSTR("Name"));
    if (cmd && CFGetTypeID(cmd) == CFStringGetTypeID()) {
        char buf[64] = {0};
        CFStringGetCString((CFStringRef)cmd, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("RELAY_Command\t%s\n", buf);
    }
    if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
        char buf[128] = {0};
        CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8);
        printf("RELAY_Name\t%s\n", buf);
        record_observed(ctx, buf);
    }
    fflush(stdout);
}

static int listen_notifications(MonitorCtx *ctx, int timeout_ms, struct timeval *start) {
    if (ctx->notif_fd < 0) return 0;
    int got = 0;
    struct timeval now;
    gettimeofday(&now, NULL);
    long elapsed = (now.tv_sec - start->tv_sec) * 1000L + (now.tv_usec - start->tv_usec) / 1000L;
    if (elapsed >= timeout_ms) return 0;

    int remain = timeout_ms - (int)elapsed;
    struct timeval tv = { remain / 1000, (remain % 1000) * 1000 };
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(ctx->notif_fd, &rfds);
    int sel = select(ctx->notif_fd + 1, &rfds, NULL, NULL, &tv);
    if (sel < 0) return -1;
    if (sel == 0) return 0;

    unsigned char hdr[4];
    ssize_t hr = recv(ctx->notif_fd, hdr, 4, MSG_WAITALL);
    if (hr <= 0) {
        if (!ctx->disconnect_logged) {
            log_transport(ctx, "notification_socket_lost", hr == 0 ? "EOF" : "recv_error");
            ctx->disconnect_logged = true;
        } else {
            log_transport(ctx, "notification_socket_closed", hr == 0 ? "EOF" : "recv_error");
        }
        if (ctx->notif_conn && AMDServiceConnectionInvalidate) {
            AMDServiceConnectionInvalidate(ctx->notif_conn);
            ctx->notif_conn = NULL;
            ctx->notif_fd = -1;
        }
        return -2;
    }

    uint32_t len = ((uint32_t)hdr[0] << 24) | ((uint32_t)hdr[1] << 16) |
                   ((uint32_t)hdr[2] << 8) | (uint32_t)hdr[3];
    if (len == 0 || len > 1024 * 1024) return -3;

    unsigned char *body = malloc(len);
    if (!body) return -4;
    ssize_t br = recv(ctx->notif_fd, body, len, MSG_WAITALL);
    CFDictionaryRef dict = NULL;
    if (br > 0) {
        CFDataRef data = CFDataCreate(kCFAllocatorDefault, body, br);
        if (data) {
            CFPropertyListRef plist = CFPropertyListCreateWithData(
                kCFAllocatorDefault, data, kCFPropertyListImmutable, NULL, NULL);
            if (plist && CFGetTypeID(plist) == CFDictionaryGetTypeID())
                dict = (CFDictionaryRef)plist;
            else if (plist)
                CFRelease(plist);
            CFRelease(data);
        }
    }
    free(body);
    gettimeofday(&now, NULL);
    elapsed = (now.tv_sec - start->tv_sec) * 1000L + (now.tv_usec - start->tv_usec) / 1000L;
    log_relay(dict, ctx, elapsed);
    if (dict) CFRelease(dict);
    got = 1;
    return got;
}

static int start_notification(MonitorCtx *ctx) {
    if (!ctx->device) return -1;
    CFStringRef svc = CFStringCreateWithCString(kCFAllocatorDefault, kNotifService, kCFStringEncodingUTF8);
    void *conn = NULL;
    int src = AMDeviceSecureStartService(ctx->device, svc, NULL, &conn);
    CFRelease(svc);
    printf("NOTIF_SERVICE_START\tphase=%d\tSecureStart=%d\n", ctx->phase, src);
    if (src != 0 || !conn) return src;

    ctx->notif_conn = conn;
    ctx->notif_fd = AMDServiceConnectionGetSocket ? AMDServiceConnectionGetSocket(conn) : -1;
    printf("NOTIF_SOCKET_FD\tphase=%d\tfd=%d\n", ctx->phase, ctx->notif_fd);

    for (int i = 0; kObserveNames[i]; i++) {
        int orc = send_observe(conn, kObserveNames[i]);
        printf("observe_send\tphase=%d\tname=%s\trc=%d\n", ctx->phase, kObserveNames[i], orc);
    }
    return 0;
}

static int connect_session(MonitorCtx *ctx) {
    if (!ctx->device) return -1;
    int cr = AMDeviceConnect(ctx->device);
    printf("AMDeviceConnect\tphase=%d\trc=%d\n", ctx->phase, cr);
    if (cr != 0) return cr;
    int sr = AMDeviceStartSession(ctx->device);
    printf("AMDeviceStartSession\tphase=%d\trc=%d\n", ctx->phase, sr);
    if (sr != 0) {
        AMDeviceDisconnect(ctx->device);
        return sr;
    }
    return 0;
}

static void teardown_session(MonitorCtx *ctx) {
    if (ctx->notif_conn && AMDServiceConnectionInvalidate) {
        AMDServiceConnectionInvalidate(ctx->notif_conn);
        ctx->notif_conn = NULL;
        ctx->notif_fd = -1;
    }
    if (ctx->device) {
        AMDeviceStopSession(ctx->device);
        AMDeviceDisconnect(ctx->device);
    }
}

static void usage(const char *argv0) {
    fprintf(stderr, "Usage: %s [--udid UDID] [--outdir DIR] [--wait-reconnect SEC] [--listen-post SEC]\n", argv0);
}

int main(int argc, char **argv) {
    MonitorCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.wait_reconnect_sec = 120;
    ctx.listen_post_sec = 45;
    ctx.notif_fd = -1;
    ctx.phase = 1;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--udid") && i + 1 < argc)
            strncpy(ctx.target_udid, argv[++i], sizeof(ctx.target_udid) - 1);
        else if (!strcmp(argv[i], "--outdir") && i + 1 < argc)
            strncpy(ctx.outdir, argv[++i], sizeof(ctx.outdir) - 1);
        else if (!strcmp(argv[i], "--wait-reconnect") && i + 1 < argc)
            ctx.wait_reconnect_sec = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--listen-post") && i + 1 < argc)
            ctx.listen_post_sec = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--help")) { usage(argv[0]); return 0; }
    }

    printf("PROBE_START\tusb_reconnect_monitor\n");
    printf("scenario\tusb_reconnect\n");
    printf("wait_reconnect_sec\t%d\n", ctx.wait_reconnect_sec);
    printf("listen_post_sec\t%d\n", ctx.listen_post_sec);
    printf("observe_count\t%d\n", (int)(sizeof(kObserveNames) / sizeof(kObserveNames[0])) - 1);
    printf("ACTION_REQUIRED\tUSB-Kabel jetzt trennen, warten, wieder verbinden\n");
    fflush(stdout);

    CFMutableDictionaryRef subopts = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableRemoteXPC"), kCFBooleanTrue);
    CFDictionarySetValue(subopts, CFSTR("NotificationOptionEnableUSBMux"), kCFBooleanTrue);
    int sub = AMDeviceNotificationSubscribeWithOptions(on_device_event, 0, 0, &ctx, &ctx.subscription, subopts);
    CFRelease(subopts);
    if (sub != 0) {
        printf("FATAL\tsubscribe_failed\t%d\n", sub);
        return 3;
    }

    /* Wait for initial device */
    for (int i = 0; i < 100 && !ctx.initial_connected; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }
    if (!ctx.device) {
        printf("FATAL\tno_initial_device\n");
        if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
        return 4;
    }

    if (connect_session(&ctx) != 0) {
        printf("FATAL\tinitial_session_failed\n");
        if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
        return 5;
    }
    if (start_notification(&ctx) != 0) {
        printf("FATAL\tinitial_notification_failed\n");
        teardown_session(&ctx);
        if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
        return 6;
    }

    /* Phase 1: wait for disconnect */
    struct timeval phase_start;
    gettimeofday(&phase_start, NULL);
    printf("PHASE_BEGIN\t1\tpre_disconnect\n");

    while (!ctx.disconnect_logged) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, true);
        listen_notifications(&ctx, ctx.wait_reconnect_sec * 1000, &phase_start);
        struct timeval now;
        gettimeofday(&now, NULL);
        long elapsed = (now.tv_sec - phase_start.tv_sec);
        if (elapsed > ctx.wait_reconnect_sec) {
            printf("FATAL\tdisconnect_timeout\tno_usb_disconnect_in_%d_sec\n", ctx.wait_reconnect_sec);
            teardown_session(&ctx);
            if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
            return 7;
        }
    }
    printf("PHASE_END\t1\n");
    teardown_session(&ctx);

    /* Phase 2: wait for reconnect */
    printf("PHASE_BEGIN\t2\twait_reconnect\n");
    struct timeval reconnect_start;
    gettimeofday(&reconnect_start, NULL);
    while (!ctx.reconnect_ready) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        struct timeval now;
        gettimeofday(&now, NULL);
        long elapsed = (now.tv_sec - reconnect_start.tv_sec);
        if (elapsed > ctx.wait_reconnect_sec) {
            printf("FATAL\treconnect_timeout\t%d_sec\n", ctx.wait_reconnect_sec);
            if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
            return 8;
        }
    }
    printf("PHASE_END\t2\n");

    /* Phase 3: post-reconnect notification listen */
    ctx.phase = 2;
    if (connect_session(&ctx) != 0) {
        printf("FATAL\tpost_session_failed\n");
        if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
        return 9;
    }
    if (start_notification(&ctx) != 0) {
        printf("FATAL\tpost_notification_failed\n");
        teardown_session(&ctx);
        if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
        return 10;
    }

    printf("PHASE_BEGIN\t3\tpost_reconnect_listen\n");
    struct timeval post_start;
    gettimeofday(&post_start, NULL);
    while (1) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, true);
        int lr = listen_notifications(&ctx, ctx.listen_post_sec * 1000, &post_start);
        struct timeval now;
        gettimeofday(&now, NULL);
        long elapsed = (now.tv_sec - post_start.tv_sec);
        if (elapsed >= ctx.listen_post_sec) break;
        if (lr == -2) break;
    }
    printf("PHASE_END\t3\n");

    teardown_session(&ctx);

    printf("SUMMARY_transport_events\t%d\n", ctx.transport_events);
    printf("SUMMARY_relay_events\t%d\n", ctx.relay_events);
    printf("SUMMARY_disconnect_logged\t%s\n", ctx.disconnect_logged ? "yes" : "no");
    printf("SUMMARY_reconnect_logged\t%s\n", ctx.reconnect_logged ? "yes" : "no");
    printf("SUMMARY_observed_count\t%d\n", ctx.observed_count);
    for (int i = 0; i < ctx.observed_count; i++)
        printf("SUMMARY_observed\t%s\n", ctx.observed[i]);
    for (int i = 0; kObserveNames[i]; i++) {
        bool seen = false;
        for (int j = 0; j < ctx.observed_count; j++) {
            if (!strcmp(kObserveNames[i], ctx.observed[j])) { seen = true; break; }
        }
        if (!seen)
            printf("SUMMARY_not_observed\t%s\n", kObserveNames[i]);
    }

    if (ctx.subscription) AMDeviceNotificationUnsubscribe(ctx.subscription);
    if (ctx.device && AMDeviceRelease) AMDeviceRelease(ctx.device);

    printf("PROBE_END\trc=0\n");
    return 0;
}
