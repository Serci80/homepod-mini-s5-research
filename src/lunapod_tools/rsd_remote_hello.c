/*
 * rsd_remote_hello.c
 *
 * Open one visible HomePod RSD service via RemoteServiceDiscovery / RemoteXPC,
 * listen up to 3 seconds, send nothing, close cleanly.
 *
 * Signatures derived locally from remotectl/remoted call sites and framework
 * disassembly (not from public headers).
 *
 * Forbidden: AMDeviceStartService, any XPC/app message send, tunnel/shell/SSH/relay.
 */

#include <dispatch/dispatch.h>
#include <errno.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xpc/xpc.h>

extern void objc_release(void *obj);
extern void *objc_retain(void *obj);

/* Opaque RSD / RemoteXPC object types (OS_object subclasses). */
typedef void *remote_device_t;
typedef void *remote_service_t;
typedef void *xpc_remote_connection_t;

/* --- RemoteServiceDiscovery (call-site / disassembly derived) --- */
extern unsigned int remote_device_type_parse(const char *type_str);
extern const char *remote_device_type_get_description(unsigned int type);
extern remote_device_t remote_device_copy_unique_of_type(unsigned int type);
extern remote_device_t remote_device_copy_device_with_name(const char *name);
extern remote_device_t remote_device_copy_device_matching(xpc_object_t matching);
extern int remote_device_get_state(remote_device_t device); /* CONNECTED == 2 */
extern const char *remote_device_state_get_description(int state);
extern const char *remote_device_get_name(remote_device_t device);
extern char *remote_device_copy_product_type(remote_device_t device); /* free() */
extern xpc_object_t remote_device_copy_property(remote_device_t device, const char *key);
extern xpc_object_t remote_device_copy_properties(remote_device_t device);
extern remote_service_t remote_device_copy_service(remote_device_t device, const char *name);
extern void remote_device_disconnect(remote_device_t device);

extern const char *remote_service_get_name(remote_service_t service);
extern xpc_object_t remote_service_copy_property(remote_service_t service, const char *key);
extern int remote_service_create_connected_socket(remote_service_t service); /* fd or -1 */

/* --- RemoteXPC (call-site / disassembly derived) --- */
extern xpc_remote_connection_t xpc_remote_connection_create_with_connected_fd(
    int fd,
    dispatch_queue_t queue,
    uint64_t version_flags,
    uint64_t mode_flags);
extern xpc_remote_connection_t xpc_remote_connection_create_with_remote_service(
    remote_service_t service,
    dispatch_queue_t queue,
    uint64_t flags);
extern uint64_t xpc_remote_connection_get_failsafe_version_flags(void);
extern void xpc_remote_connection_set_event_handler(
    xpc_remote_connection_t connection,
    void (^handler)(xpc_object_t event));
extern void xpc_remote_connection_activate(xpc_remote_connection_t connection);
extern void xpc_remote_connection_cancel(xpc_remote_connection_t connection);

#ifndef RSD_CONNECTED_STATE
#define RSD_CONNECTED_STATE 2
#endif

static const char *kTargetProductType = "AudioAccessory5,1";
static const char *kTargetService =
    "com.apple.mobile.insecure_notification_proxy.remote";
static const char *kDeviceTypeName = "ncm-device";

typedef struct {
    int event_count;
    int error_count;
    int dict_count;
    int other_count;
    size_t last_data_len;
    char last_type_desc[64];
    bool saw_error_type;
} EventStats;

static EventStats g_events;
static volatile bool g_closed_clean = false;

static void describe_event(xpc_object_t event, EventStats *st) {
    st->event_count++;
    xpc_type_t t = xpc_get_type(event);
    const char *desc = "other";
    size_t len = 0;

    if (t == XPC_TYPE_ERROR) {
        desc = "xpc_type_error";
        st->error_count++;
        st->saw_error_type = true;
        /* Do not print error description contents (may include host paths). */
    } else if (t == XPC_TYPE_DICTIONARY) {
        desc = "xpc_type_dictionary";
        st->dict_count++;
        len = (size_t)xpc_dictionary_get_count(event);
        /* Report dictionary entry count as structural size, not payload bytes. */
    } else if (t == XPC_TYPE_DATA) {
        desc = "xpc_type_data";
        len = xpc_data_get_length(event);
        st->other_count++;
    } else if (t == XPC_TYPE_ARRAY) {
        desc = "xpc_type_array";
        len = xpc_array_get_count(event);
        st->other_count++;
    } else if (t == XPC_TYPE_CONNECTION) {
        desc = "xpc_type_connection";
        st->other_count++;
    } else if (t == XPC_TYPE_NULL) {
        desc = "xpc_type_null";
        st->other_count++;
    } else if (t == XPC_TYPE_BOOL) {
        desc = "xpc_type_bool";
        st->other_count++;
    } else if (t == XPC_TYPE_INT64 || t == XPC_TYPE_UINT64) {
        desc = "xpc_type_integer";
        st->other_count++;
    } else if (t == XPC_TYPE_STRING) {
        desc = "xpc_type_string";
        const char *s = xpc_string_get_string_ptr(event);
        len = s ? strlen(s) : 0;
        st->other_count++;
    } else {
        st->other_count++;
    }

    st->last_data_len = len;
    snprintf(st->last_type_desc, sizeof(st->last_type_desc), "%s", desc);
    printf("event[%d]: type=%s structural_len=%zu\n",
           st->event_count, desc, len);
    fflush(stdout);
}

static bool product_type_matches(remote_device_t device) {
    char *pt = remote_device_copy_product_type(device);
    bool ok = false;
    if (pt) {
        ok = (strcmp(pt, kTargetProductType) == 0);
        printf("product_type=%s match=%s\n", pt, ok ? "ja" : "nein");
        free(pt);
    } else {
        printf("product_type=(null) match=nein\n");
    }
    return ok;
}

static void copy_interface_name(remote_device_t device, char *buf, size_t buflen) {
    buf[0] = '\0';
    xpc_object_t prop = remote_device_copy_property(device, "InterfaceName");
    if (prop && xpc_get_type(prop) == XPC_TYPE_STRING) {
        const char *s = xpc_string_get_string_ptr(prop);
        snprintf(buf, buflen, "%s", s ? s : "(leer)");
        xpc_release(prop);
        return;
    }
    if (prop) {
        xpc_release(prop);
    }

    xpc_object_t props = remote_device_copy_properties(device);
    if (props && xpc_get_type(props) == XPC_TYPE_DICTIONARY) {
        const char *s = xpc_dictionary_get_string(props, "InterfaceName");
        if (s) {
            snprintf(buf, buflen, "%s", s);
            xpc_release(props);
            return;
        }
    }
    if (props) {
        xpc_release(props);
    }
    snprintf(buf, buflen, "(nicht gesetzt)");
}

static bool read_uses_remotexpc(remote_service_t service, bool *out_val) {
    *out_val = false;
    xpc_object_t prop = remote_service_copy_property(service, "UsesRemoteXPC");
    if (!prop) {
        printf("UsesRemoteXPC: Property fehlt\n");
        return false;
    }
    bool present = false;
    if (xpc_get_type(prop) == XPC_TYPE_BOOL) {
        *out_val = xpc_bool_get_value(prop);
        present = true;
        printf("UsesRemoteXPC: %s\n", *out_val ? "true" : "false");
    } else {
        printf("UsesRemoteXPC: unerwarteter Typ\n");
    }
    xpc_release(prop);
    return present;
}

static remote_device_t find_audiaccessory_device(void) {
    unsigned int dtype = remote_device_type_parse(kDeviceTypeName);
    printf("device_type_parse(%s)=%u (%s)\n",
           kDeviceTypeName, dtype, remote_device_type_get_description(dtype));

    /*
     * remotectl resolver (0x100005244): matching dict with DeviceType /
     * DeviceName / AvailableService, then remote_device_copy_device_matching.
     */
    xpc_object_t matching = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_string(
        matching, "DeviceType", remote_device_type_get_description(dtype));
    xpc_dictionary_set_string(matching, "DeviceName", "ncm-1");
    xpc_dictionary_set_string(matching, "AvailableService", kTargetService);

    remote_device_t device = remote_device_copy_device_matching(matching);
    xpc_release(matching);
    if (device) {
        printf("copy_device_matching(AvailableService): Objekt erhalten\n");
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
        device = NULL;
        printf("matching device ProductType passt nicht\n");
    } else {
        printf("copy_device_matching(AvailableService): null\n");
    }

    device = remote_device_copy_unique_of_type(dtype);
    if (device) {
        printf("copy_unique_of_type: Objekt erhalten\n");
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
        device = NULL;
        printf("unique device ProductType passt nicht\n");
    } else {
        printf("copy_unique_of_type: null\n");
    }

    device = remote_device_copy_device_with_name("ncm-1");
    if (device) {
        printf("copy_device_with_name(ncm-1): Objekt erhalten\n");
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
        device = NULL;
    } else {
        printf("copy_device_with_name(ncm-1): null\n");
    }
    return NULL;
}

int main(void) {
    memset(&g_events, 0, sizeof(g_events));
    printf("=== rsd_remote_hello ===\n");
    printf("Zielservice: %s\n", kTargetService);
    printf("Ziel-ProductType: %s\n", kTargetProductType);
    fflush(stdout);

    remote_device_t device = find_audiaccessory_device();
    printf("Gerät gefunden: %s\n", device ? "ja" : "nein");
    if (!device) {
        return 1;
    }

    const char *dname = remote_device_get_name(device);
    printf("device_name=%s\n", dname ? dname : "(null)");

    char iface[64];
    copy_interface_name(device, iface, sizeof(iface));
    printf("Interface: %s\n", iface);

    int state = remote_device_get_state(device);
    printf("device_state=%d (%s)\n", state,
           remote_device_state_get_description(state));
    if (state != RSD_CONNECTED_STATE) {
        printf("Gerät nicht CONNECTED — Abbruch ohne Service-Öffnung\n");
        objc_release(device);
        return 2;
    }

    errno = 0;
    remote_service_t service = remote_device_copy_service(device, kTargetService);
    int copy_errno = errno;
    printf("Dienst gefunden: %s\n", service ? "ja" : "nein");
    if (!service) {
        printf("copy_service Rückgabe=null errno=%d (%s)\n",
               copy_errno, strerror(copy_errno));
        objc_release(device);
        return 3;
    }
    printf("service_name=%s\n", remote_service_get_name(service));

    bool uses_rxpc = false;
    read_uses_remotexpc(service, &uses_rxpc);

    errno = 0;
    int sock = remote_service_create_connected_socket(service);
    int sock_errno = errno;
    printf("Transport geöffnet: %s\n", (sock >= 0) ? "ja" : "nein");
    printf("Rückgabecode(socket)=%d errno=%d (%s)\n",
           sock, sock_errno, sock < 0 ? strerror(sock_errno) : "n/a");
    if (sock >= 0) {
        printf("Socket-Dateideskriptor: %d\n", sock);
    } else {
        printf("Socket-Dateideskriptor: (keiner)\n");
        objc_release(service);
        objc_release(device);
        return 4;
    }

    xpc_remote_connection_t conn = NULL;
    const char *rxpc_path = "none";

    if (uses_rxpc) {
        dispatch_queue_t q =
            dispatch_queue_create("rsd.remote.hello.rxpc", DISPATCH_QUEUE_SERIAL);
        uint64_t vflags = xpc_remote_connection_get_failsafe_version_flags();
        /* remoted call site: (fd, queue, failsafe_version_flags, 0) */
        conn = xpc_remote_connection_create_with_connected_fd(sock, q, vflags, 0);
        rxpc_path = "create_with_connected_fd";
        /*
         * After create_with_connected_fd, remoted stores -1 over the fd slot
         * (ownership transferred). Do not close(sock) here.
         */
        sock = -1;

        printf("RemoteXPC-Verbindung erstellt: %s (Pfad=%s)\n",
               conn ? "ja" : "nein", rxpc_path);
        if (!conn) {
            printf("Aktivierungsstatus: nicht aktiviert (create fehlgeschlagen)\n");
            printf("spontane Events innerhalb von 3 Sekunden: 0\n");
            printf("sauberes Schließen: ja\n");
            if (sock >= 0) {
                close(sock);
            }
            objc_release(service);
            remote_device_disconnect(device);
            objc_release(device);
            return 5;
        }

        xpc_remote_connection_set_event_handler(conn, ^(xpc_object_t event) {
            describe_event(event, &g_events);
        });

        xpc_remote_connection_activate(conn);
        printf("Aktivierungsstatus: activate() aufgerufen\n");

        /* Listen only — no send_message / dictionary create for the service. */
        sleep(3);

        xpc_remote_connection_cancel(conn);
        objc_release(conn);
        g_closed_clean = true;
    } else {
        printf("UsesRemoteXPC=false — kein RemoteXPC-Pfad in diesem Lauf\n");
        printf("RemoteXPC-Verbindung erstellt: nein\n");
        printf("Aktivierungsstatus: n/a\n");
        sleep(3);
        if (sock >= 0) {
            close(sock);
            sock = -1;
        }
        g_closed_clean = true;
    }

    printf("spontane Events innerhalb von 3 Sekunden: %d\n", g_events.event_count);
    if (g_events.event_count > 0) {
        printf("Event-Typen: error=%d dictionary=%d other=%d last=%s\n",
               g_events.error_count, g_events.dict_count, g_events.other_count,
               g_events.last_type_desc);
        printf("empfangene Datenlänge (strukturell, letzter Event): %zu\n",
               g_events.last_data_len);
    } else {
        printf("Event-Typen: (keine)\n");
        printf("empfangene Datenlänge: 0\n");
        printf("Hinweis: kein spontanes Event ohne gesendete Nachricht — gültiges Ergebnis\n");
    }

    objc_release(service);
    remote_device_disconnect(device);
    objc_release(device);

    printf("sauberes Schließen: %s\n", g_closed_clean ? "ja" : "nein");
    printf("=== ende ===\n");
    return 0;
}
