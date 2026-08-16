/*
 * Live HomePod UVDM observational probe.
 * Write-authorized test object — NO entitlement spoofing.
 * Exercises: registry dump, open matrix, optional CFPlugIn.
 */
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach_error.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void print_prop(io_registry_entry_t e, CFStringRef key) {
    CFTypeRef v = IORegistryEntryCreateCFProperty(e, key, kCFAllocatorDefault, 0);
    if (!v) return;
    char kbuf[128] = {0};
    CFStringGetCString(key, kbuf, sizeof(kbuf), kCFStringEncodingUTF8);
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        char s[512] = {0};
        CFStringGetCString((CFStringRef)v, s, sizeof(s), kCFStringEncodingUTF8);
        printf("    %s = \"%s\"\n", kbuf, s);
    } else if (CFGetTypeID(v) == CFNumberGetTypeID()) {
        int64_t n = 0;
        CFNumberGetValue((CFNumberRef)v, kCFNumberSInt64Type, &n);
        printf("    %s = %lld (0x%llx)\n", kbuf, (long long)n, (unsigned long long)n);
    } else if (CFGetTypeID(v) == CFBooleanGetTypeID()) {
        printf("    %s = %s\n", kbuf, CFBooleanGetValue((CFBooleanRef)v) ? "true" : "false");
    } else if (CFGetTypeID(v) == CFDataGetTypeID()) {
        CFIndex n = CFDataGetLength((CFDataRef)v);
        const UInt8 *p = CFDataGetBytePtr((CFDataRef)v);
        printf("    %s = <data %ld bytes>", kbuf, (long)n);
        for (CFIndex i = 0; i < n && i < 32; i++) printf(" %02x", p[i]);
        if (n > 32) printf(" ...");
        printf("\n");
    } else if (CFGetTypeID(v) == CFDictionaryGetTypeID()) {
        printf("    %s = <dict %ld keys>\n", kbuf, (long)CFDictionaryGetCount((CFDictionaryRef)v));
    } else if (CFGetTypeID(v) == CFArrayGetTypeID()) {
        printf("    %s = <array %ld>\n", kbuf, (long)CFArrayGetCount((CFArrayRef)v));
    } else {
        printf("    %s = <type %lu>\n", kbuf, (unsigned long)CFGetTypeID(v));
    }
    CFRelease(v);
}

static void dump_entry(io_registry_entry_t e, const char *tag) {
    char name[128] = {0};
    IORegistryEntryGetName(e, name);
    uint64_t rid = 0;
    IORegistryEntryGetRegistryEntryID(e, &rid);
    printf("\n=== %s name=%s id=0x%llx uid=%d euid=%d ===\n",
           tag, name, (unsigned long long)rid, getuid(), geteuid());

    CFStringRef keys[] = {
        CFSTR("Product"), CFSTR("Product ID"), CFSTR("Vendor ID"),
        CFSTR("Protocol Type"), CFSTR("Protocol ID"), CFSTR("EP Length"),
        CFSTR("SOPType"), CFSTR("IOUserClientClass"), CFSTR("Number of VDOs"),
        CFSTR("Number of Data EPs"), CFSTR("Firmware Version"), CFSTR("Hardware Version"),
        CFSTR("User String"), CFSTR("Serial Number"), CFSTR("Model"),
        CFSTR("Manufacturer"), CFSTR("Vendor"), CFSTR("Description"),
        CFSTR("ProtocolName"), CFSTR("IOClass"), CFSTR("CFBundleIdentifier"),
        CFSTR("Unknown"), CFSTR("Metadata")
    };
    for (size_t i = 0; i < sizeof(keys)/sizeof(keys[0]); i++)
        print_prop(e, keys[i]);
}

static void try_open(io_service_t svc, uint32_t type, const char *label) {
    io_connect_t c = IO_OBJECT_NULL;
    kern_return_t kr = IOServiceOpen(svc, mach_task_self(), type, &c);
    printf("  IOServiceOpen(type=%u) %s → 0x%08x (%s)\n",
           type, label, kr, mach_error_string(kr));
    if (kr == KERN_SUCCESS) {
        printf("    CONNECTED 0x%x — attempting sel6 getTransportParameters\n", c);
        uint8_t buf[16] = {0};
        size_t sz = 4;
        kern_return_t kr2 = IOConnectCallStructMethod(c, 6, NULL, 0, buf, &sz);
        printf("    sel6 → 0x%08x size=%zu", kr2, sz);
        if (kr2 == KERN_SUCCESS) {
            printf(" data:");
            for (size_t i = 0; i < sz; i++) printf(" %02x", buf[i]);
        }
        printf("\n");
        /* sel 0 openEndpoint */
        kern_return_t kr3 = IOConnectCallScalarMethod(c, 0, NULL, 0, NULL, NULL);
        printf("    sel0 openEndpoint → 0x%08x (%s)\n", kr3, mach_error_string(kr3));
        IOServiceClose(c);
    }
}

int main(int argc, char **argv) {
    int try_plugin = 0;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--plugin")) try_plugin = 1;

    printf("=== live_probe HomePod UVDM ===\n");

    /* Protocols */
    io_iterator_t it = IO_OBJECT_NULL;
    CFMutableDictionaryRef m = IOServiceMatching("IOPortTransportProtocolAppleUVDM");
    if (IOServiceGetMatchingServices(kIOMainPortDefault, m, &it) != KERN_SUCCESS) {
        fprintf(stderr, "no protocols\n");
        return 1;
    }
    io_service_t proto;
    int pi = 0;
    while ((proto = IOIteratorNext(it)) != IO_OBJECT_NULL) {
        char tag[64];
        snprintf(tag, sizeof(tag), "PROTOCOL[%d]", pi++);
        dump_entry(proto, tag);
        for (uint32_t t = 0; t < 4; t++)
            try_open(proto, t, "protocol");

        /* children endpoints */
        io_iterator_t cit = IO_OBJECT_NULL;
        if (IORegistryEntryGetChildIterator(proto, kIOServicePlane, &cit) == KERN_SUCCESS) {
            io_service_t ch;
            int ei = 0;
            while ((ch = IOIteratorNext(cit)) != IO_OBJECT_NULL) {
                if (IOObjectConformsTo(ch, "AppleUVDMEndpoint")) {
                    char et[64];
                    snprintf(et, sizeof(et), "ENDPOINT[%d.%d]", pi - 1, ei++);
                    dump_entry(ch, et);
                    for (uint32_t t = 0; t < 4; t++)
                        try_open(ch, t, "endpoint");

                    if (try_plugin) {
                        IOCFPlugInInterface **plug = NULL;
                        SInt32 score = 0;
                        /* Plug-in UUID from RE: <UUID_REDACTED> */
                        CFUUIDRef uuid = CFUUIDCreateFromUUIDBytes(kCFAllocatorDefault,
                            (CFUUIDBytes){0x10,0x90,0x3A,0x4F,0x57,0x90,0x45,0xD3,
                                          0xB1,0xFA,0xAB,0x3E,0x75,0x85,0xC8,0x63});
                        kern_return_t pkr = IOCreatePlugInInterfaceForService(
                            ch, uuid, kIOCFPlugInInterfaceID, &plug, &score);
                        printf("  IOCreatePlugInInterface → 0x%08x score=%d plug=%p\n",
                               pkr, score, (void *)plug);
                        CFRelease(uuid);
                        if (pkr == KERN_SUCCESS && plug) {
                            (*plug)->Release(plug);
                        }
                    }
                }
                IOObjectRelease(ch);
            }
            IOObjectRelease(cit);
        }
        IOObjectRelease(proto);
    }
    IOObjectRelease(it);
    printf("\nDone.\n");
    return 0;
}
