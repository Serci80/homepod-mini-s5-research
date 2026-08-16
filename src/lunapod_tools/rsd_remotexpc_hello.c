/*
 * rsd_remotexpc_hello.c
 *
 * Apple RSD device/service lookup (remotectl-equivalent APIs), then
 * RemoteXPC via xpc_remote_connection_create_with_remote_service.
 *
 * Does NOT call remote_service_create_connected_socket / netcat.
 * Does NOT send any XPC message.
 * Listen 3 seconds, cancel, release.
 *
 * Signatures from remotectl/remoted call sites and framework disassembly.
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

typedef void *remote_device_t;
typedef void *remote_service_t;
typedef void *xpc_remote_connection_t;

extern unsigned int remote_device_type_parse(const char *type_str);
extern const char *remote_device_type_get_description(unsigned int type);
extern remote_device_t remote_device_copy_unique_of_type(unsigned int type);
extern remote_device_t remote_device_copy_device_with_name(const char *name);
extern remote_device_t remote_device_copy_device_matching(xpc_object_t matching);
extern int remote_device_get_state(remote_device_t device);
extern const char *remote_device_state_get_description(int state);
extern const char *remote_device_get_name(remote_device_t device);
extern char *remote_device_copy_product_type(remote_device_t device);
extern xpc_object_t remote_device_copy_property(remote_device_t device, const char *key);
extern xpc_object_t remote_device_copy_properties(remote_device_t device);
extern remote_service_t remote_device_copy_service(remote_device_t device, const char *name);
extern void remote_device_disconnect(remote_device_t device);

extern const char *remote_service_get_name(remote_service_t service);
extern xpc_object_t remote_service_copy_property(remote_service_t service, const char *key);

/* remotectl echo: create_with_remote_service(service, queue, 0) */
extern xpc_remote_connection_t xpc_remote_connection_create_with_remote_service(
    remote_service_t service,
    dispatch_queue_t queue,
    uint64_t flags);
extern void xpc_remote_connection_set_event_handler(
    xpc_remote_connection_t connection,
    void (^handler)(xpc_object_t event));
extern void xpc_remote_connection_activate(xpc_remote_connection_t connection);
extern void xpc_remote_connection_cancel(xpc_remote_connection_t connection);

#define RSD_CONNECTED_STATE 2

static const char *kTargetProductType = "AudioAccessory5,1";
static const char *kTargetService =
    "com.apple.mobile.insecure_notification_proxy.remote";
static const char *kDeviceTypeName = "ncm-device";
static const char *kDeviceName = "ncm-1";

typedef struct {
    int event_count;
    int error_count;
    int dict_count;
    int other_count;
    size_t last_data_len;
    char last_type_desc[64];
} EventStats;

static EventStats g_events;

static void describe_event(xpc_object_t event, EventStats *st) {
    st->event_count++;
    xpc_type_t t = xpc_get_type(event);
    const char *desc = "other";
    size_t len = 0;

    if (t == XPC_TYPE_ERROR) {
        desc = "xpc_type_error";
        st->error_count++;
    } else if (t == XPC_TYPE_DICTIONARY) {
        desc = "xpc_type_dictionary";
        st->dict_count++;
        len = (size_t)xpc_dictionary_get_count(event);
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

/*
 * remotectl netcat/echo resolver (0x100005244):
 * matching dict DeviceType / DeviceName|UUID / AvailableService
 * -> remote_device_copy_device_matching
 */
static remote_device_t apple_lookup_device(void) {
    unsigned int dtype = remote_device_type_parse(kDeviceTypeName);
    const char *dtype_str = remote_device_type_get_description(dtype);
    printf("device_type_parse(%s)=%u (%s)\n", kDeviceTypeName, dtype, dtype_str);

    xpc_object_t matching = xpc_dictionary_create(NULL, NULL, 0);
    xpc_dictionary_set_string(matching, "DeviceType", dtype_str);
    xpc_dictionary_set_string(matching, "DeviceName", kDeviceName);
    xpc_dictionary_set_string(matching, "AvailableService", kTargetService);
    printf("lookup: copy_device_matching(DeviceType=%s, DeviceName=%s, AvailableService=%s)\n",
           dtype_str, kDeviceName, kTargetService);

    remote_device_t device = remote_device_copy_device_matching(matching);
    xpc_release(matching);

    if (device) {
        printf("copy_device_matching: Objekt erhalten\n");
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
        printf("matching ProductType passt nicht\n");
    } else {
        printf("copy_device_matching: null\n");
    }

    /* Same APIs remotectl uses as fallbacks for name / unique type. */
    device = remote_device_copy_device_with_name(kDeviceName);
    if (device) {
        printf("copy_device_with_name(%s): Objekt erhalten\n", kDeviceName);
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
    } else {
        printf("copy_device_with_name(%s): null\n", kDeviceName);
    }

    device = remote_device_copy_unique_of_type(dtype);
    if (device) {
        printf("copy_unique_of_type: Objekt erhalten\n");
        if (product_type_matches(device)) {
            return device;
        }
        objc_release(device);
    } else {
        printf("copy_unique_of_type: null\n");
    }
    return NULL;
}

int main(void) {
    memset(&g_events, 0, sizeof(g_events));
    printf("=== rsd_remotexpc_hello ===\n");
    printf("Pfad: lookup -> copy_service -> create_with_remote_service\n");
    printf("Kein create_connected_socket, kein netcat, kein send_message\n");
    printf("Zielservice: %s\n", kTargetService);
    fflush(stdout);

    remote_device_t device = apple_lookup_device();
    printf("Gerät gefunden: %s\n", device ? "ja" : "nein");
    if (!device) {
        return 1;
    }

    printf("device_name=%s\n", remote_device_get_name(device) ? remote_device_get_name(device) : "(null)");

    char iface[64];
    copy_interface_name(device, iface, sizeof(iface));
    printf("Interface: %s\n", iface);

    int state = remote_device_get_state(device);
    printf("device_state=%d (%s)\n", state, remote_device_state_get_description(state));
    if (state != RSD_CONNECTED_STATE) {
        printf("Gerät nicht CONNECTED — Abbruch\n");
        objc_release(device);
        return 2;
    }

    /* remotectl helper 0x1000059b0: copy_service after CONNECTED check */
    errno = 0;
    remote_service_t service = remote_device_copy_service(device, kTargetService);
    int copy_errno = errno;
    printf("Dienst gefunden: %s\n", service ? "ja" : "nein");
    if (!service) {
        printf("copy_service=null errno=%d (%s)\n", copy_errno, strerror(copy_errno));
        objc_release(device);
        return 3;
    }
    printf("service_name=%s\n", remote_service_get_name(service));
    printf("remote_service_t behalten: ja\n");

    bool uses_rxpc = false;
    read_uses_remotexpc(service, &uses_rxpc);

    dispatch_queue_t q =
        dispatch_queue_create("rsd.remotexpc.hello", DISPATCH_QUEUE_SERIAL);

    /* remotectl echo @0x100001cb4: flags = 0 */
    xpc_remote_connection_t conn =
        xpc_remote_connection_create_with_remote_service(service, q, 0);
    printf("RemoteXPC-Verbindung erstellt: %s\n", conn ? "ja" : "nein");
    printf("API: xpc_remote_connection_create_with_remote_service(service, queue, 0)\n");

    if (!conn) {
        printf("Aktivierungsstatus: nicht aktiviert\n");
        printf("spontane Events innerhalb von 3 Sekunden: 0\n");
        printf("sauberes Schließen: ja\n");
        objc_release(service);
        remote_device_disconnect(device);
        objc_release(device);
        return 4;
    }

    xpc_remote_connection_set_event_handler(conn, ^(xpc_object_t event) {
        describe_event(event, &g_events);
    });
    printf("Event-Handler: gesetzt\n");

    xpc_remote_connection_activate(conn);
    printf("Aktivierungsstatus: activate() aufgerufen\n");

    /* Listen only — no xpc_remote_connection_send_message* */
    sleep(3);

    xpc_remote_connection_cancel(conn);
    objc_release(conn);
    printf("cancel(): aufgerufen\n");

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
        printf("kein spontanes Event ohne gesendete Nachricht — gültiges Ergebnis\n");
    }

    objc_release(service);
    remote_device_disconnect(device);
    objc_release(device);

    printf("sauberes Schließen: ja\n");
    printf("=== ende ===\n");
    return 0;
}
