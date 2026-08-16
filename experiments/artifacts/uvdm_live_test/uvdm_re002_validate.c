/*
 * UVDM-RE-002 live validation — HomePod mini
 * Policy: observe only. No writes. No entitlement bypass.
 * Expected:
 *   Protocol IOServiceOpen → 0xe00002c7 unsupported
 *   Endpoint IOServiceOpen → 0xe00002c1 not privileged
 */
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach_error.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EXP_UNSUPPORTED 0xe00002c7u
#define EXP_NOTPRIV     0xe00002c1u
#define PLUGIN_TYPE_UUID CFUUIDGetConstantUUIDWithBytes(NULL, \
    0x10,0x90,0x3A,0x4F,0x57,0x90,0x45,0xD3,0xB1,0xFA,0xAB,0x3E,0x75,0x85,0xC8,0x63)

static int64_t get_num(io_service_t s, CFStringRef key) {
    CFTypeRef v = IORegistryEntryCreateCFProperty(s, key, kCFAllocatorDefault, 0);
    int64_t n = -1;
    if (v && CFGetTypeID(v) == CFNumberGetTypeID())
        CFNumberGetValue((CFNumberRef)v, kCFNumberSInt64Type, &n);
    if (v) CFRelease(v);
    return n;
}

static void get_str(io_service_t s, CFStringRef key, char *buf, size_t n) {
    buf[0] = 0;
    CFTypeRef v = IORegistryEntryCreateCFProperty(s, key, kCFAllocatorDefault, 0);
    if (v && CFGetTypeID(v) == CFStringGetTypeID())
        CFStringGetCString((CFStringRef)v, buf, n, kCFStringEncodingUTF8);
    if (v) CFRelease(v);
}

static const char *verdict(kern_return_t kr, kern_return_t expected) {
    return (kr == (kern_return_t)expected) ? "PASS" : "FAIL";
}

int main(void) {
    printf("=== UVDM-RE-002 Live Validation ===\n");
    printf("uid=%d euid=%d\n\n", getuid(), geteuid());

    CFMutableDictionaryRef matching = IOServiceMatching("IOPortTransportProtocolAppleUVDM");
    io_iterator_t it = IO_OBJECT_NULL;
    kern_return_t kr = IOServiceGetMatchingServices(kIOMainPortDefault, matching, &it);
    if (kr != KERN_SUCCESS) {
        fprintf(stderr, "matching protocols failed: 0x%x\n", kr);
        return 1;
    }

    io_service_t proto;
    unsigned pidx = 0;
    int found_homepod = 0;

    while ((proto = IOIteratorNext(it)) != IO_OBJECT_NULL) {
        char product[128] = {0};
        get_str(proto, CFSTR("Product"), product, sizeof(product));
        int64_t vid = get_num(proto, CFSTR("Vendor ID"));
        int64_t pid = get_num(proto, CFSTR("Product ID"));
        int64_t ep_len = get_num(proto, CFSTR("EP Length"));
        int64_t n_eps = get_num(proto, CFSTR("Number of Data EPs"));
        int64_t n_vdos = get_num(proto, CFSTR("Number of VDOs"));

        int is_homepod = (pid == 30464 && vid == 1452) ||
                         (strcmp(product, "HomePod") == 0);

        printf("--- Protocol[%u] Product='%s' VID=%lld PID=%lld (0x%llx) ---\n",
               pidx, product, (long long)vid, (long long)pid,
               (unsigned long long)(pid >= 0 ? pid : 0));
        printf("  EP Length=%lld  DataEPs=%lld  VDOs=%lld  HomePod=%s\n",
               (long long)ep_len, (long long)n_eps, (long long)n_vdos,
               is_homepod ? "YES" : "no");

        if (is_homepod) {
            found_homepod = 1;
            printf("  [T1] Registry VID/PID HomePod 0x05AC/0x7700: %s\n",
                   (vid == 1452 && pid == 30464) ? "PASS" : "FAIL");
            printf("  [T2] Protocol EP Length==44: %s (got %lld)\n",
                   ep_len == 44 ? "PASS" : "FAIL", (long long)ep_len);
        }

        /* Protocol open — expect unsupported */
        io_connect_t c = IO_OBJECT_NULL;
        kr = IOServiceOpen(proto, mach_task_self(), 0, &c);
        printf("  [T3] IOServiceOpen(Protocol): 0x%08x (%s) expect 0xe00002c7 → %s\n",
               kr, mach_error_string(kr), verdict(kr, EXP_UNSUPPORTED));
        if (kr == KERN_SUCCESS) {
            printf("  WARNING: protocol open succeeded unexpectedly; closing\n");
            IOServiceClose(c);
        }

        /* Children endpoints */
        io_iterator_t cit = IO_OBJECT_NULL;
        if (IORegistryEntryGetChildIterator(proto, kIOServicePlane, &cit) == KERN_SUCCESS) {
            io_service_t child;
            unsigned eidx = 0;
            while ((child = IOIteratorNext(cit)) != IO_OBJECT_NULL) {
                char cname[128] = {0};
                IORegistryEntryGetName(child, cname);
                if (!IOObjectConformsTo(child, "AppleUVDMEndpoint")) {
                    IOObjectRelease(child);
                    continue;
                }

                char ptype[128] = {0};
                get_str(child, CFSTR("Protocol Type"), ptype, sizeof(ptype));
                int64_t proto_id = get_num(child, CFSTR("Protocol ID"));
                int64_t child_ep = get_num(child, CFSTR("EP Length"));
                char uc[128] = {0};
                get_str(child, CFSTR("IOUserClientClass"), uc, sizeof(uc));

                printf("  Endpoint[%u] name=%s ProtocolType='%s' ID=%lld EPLen=%lld UC=%s\n",
                       eidx, cname, ptype, (long long)proto_id,
                       (long long)child_ep, uc);

                if (is_homepod) {
                    printf("    [T4] IECS Protocol ID==4: %s\n",
                           (proto_id == 4 && strcmp(ptype, "IECS Protocol") == 0)
                               ? "PASS" : "FAIL");
                    printf("    [T5] EP Length==76: %s (got %lld)\n",
                           child_ep == 76 ? "PASS" : "FAIL", (long long)child_ep);
                    printf("    [T6] IOUserClientClass==AppleUVDMUserClient: %s\n",
                           strcmp(uc, "AppleUVDMUserClient") == 0 ? "PASS" : "FAIL");
                }

                io_connect_t ec = IO_OBJECT_NULL;
                kr = IOServiceOpen(child, mach_task_self(), 0, &ec);
                printf("    [T7] IOServiceOpen(Endpoint): 0x%08x (%s) expect 0xe00002c1 → %s\n",
                       kr, mach_error_string(kr), verdict(kr, EXP_NOTPRIV));

                if (kr == KERN_SUCCESS) {
                    printf("    Open succeeded (unexpected without entitlement).\n");
                    printf("    [T8] Read-only getTransportParameters sel6 ONLY — no writes\n");
                    uint8_t buf[16] = {0};
                    size_t sz = 4;
                    kern_return_t tr = IOConnectCallStructMethod(ec, 6, NULL, 0, buf, &sz);
                    printf("    getTransportParameters: 0x%08x (%s) outSize=%zu "
                           "bytes=%02x %02x %02x %02x\n",
                           tr, mach_error_string(tr), sz,
                           buf[0], buf[1], buf[2], buf[3]);
                    IOServiceClose(ec);
                } else {
                    /* CFPlugIn path: create plugin — Start should hit same Open */
                    IOCFPlugInInterface **plugin = NULL;
                    SInt32 score = 0;
                    kr = IOCreatePlugInInterfaceForService(
                        child, PLUGIN_TYPE_UUID, kIOCFPlugInInterfaceID,
                        &plugin, &score);
                    printf("    [T9] IOCreatePlugInInterfaceForService: 0x%08x (%s)\n",
                           kr, mach_error_string(kr));
                    if (kr == KERN_SUCCESS && plugin) {
                        HRESULT hr = (*plugin)->QueryInterface(
                            plugin,
                            CFUUIDGetUUIDBytes(kIOCFPlugInInterfaceID),
                            (LPVOID *)&plugin);
                        /* Probe/Start via IOCFPlugIn */
                        IOCFPlugInInterface **io = plugin;
                        IOReturn pr = (*io)->Probe(io, NULL, child, &score);
                        printf("    [T10] PlugIn Probe: 0x%08x expect 0 → %s\n",
                               pr, pr == 0 ? "PASS" : "FAIL");
                        IOReturn st = (*io)->Start(io, NULL, child);
                        printf("    [T11] PlugIn Start(=IOServiceOpen): 0x%08x (%s) "
                               "expect 0xe00002c1 → %s\n",
                               st, mach_error_string(st),
                               verdict(st, EXP_NOTPRIV));
                        (*io)->Stop(io);
                        IODestroyPlugInInterface(plugin);
                    }
                }

                IOObjectRelease(child);
                eidx++;
            }
            IOObjectRelease(cit);
        }

        IOObjectRelease(proto);
        pidx++;
        printf("\n");
    }
    IOObjectRelease(it);

    printf("=== Summary ===\n");
    printf("HomePod protocol found: %s\n", found_homepod ? "YES" : "NO");
    printf("No write selectors invoked. No entitlement bypass attempted.\n");
    return found_homepod ? 0 : 2;
}
