/*
 * HomePod mini UVDM live exercise — test object authorized for writes.
 * Still: no entitlement spoofing / AMFI bypass.
 */
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach.h>
#include <mach/mach_error.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void dump_hex(const char *tag, const void *p, size_t n) {
    const unsigned char *b = p;
    printf("  %s (%zu):", tag, n);
    for (size_t i = 0; i < n && i < 64; i++) printf(" %02x", b[i]);
    if (n > 64) printf(" ...");
    printf("\n");
}

static io_service_t find_homepod_endpoint(void) {
    CFMutableDictionaryRef m = IOServiceMatching("IOPortTransportProtocolAppleUVDM");
    io_iterator_t it = IO_OBJECT_NULL;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, m, &it) != KERN_SUCCESS)
        return IO_OBJECT_NULL;

    io_service_t proto, ep = IO_OBJECT_NULL;
    while ((proto = IOIteratorNext(it)) != IO_OBJECT_NULL) {
        CFTypeRef prod = IORegistryEntryCreateCFProperty(
            proto, CFSTR("Product"), kCFAllocatorDefault, 0);
        CFTypeRef pid = IORegistryEntryCreateCFProperty(
            proto, CFSTR("Product ID"), kCFAllocatorDefault, 0);
        int is_hp = 0;
        int64_t pidv = -1;
        if (pid && CFGetTypeID(pid) == CFNumberGetTypeID())
            CFNumberGetValue((CFNumberRef)pid, kCFNumberSInt64Type, &pidv);
        if (pidv == 30464) is_hp = 1;
        if (prod && CFGetTypeID(prod) == CFStringGetTypeID() &&
            CFStringCompare((CFStringRef)prod, CFSTR("HomePod"), 0) == kCFCompareEqualTo)
            is_hp = 1;
        if (prod) CFRelease(prod);
        if (pid) CFRelease(pid);

        if (is_hp) {
            io_iterator_t cit = IO_OBJECT_NULL;
            if (IORegistryEntryGetChildIterator(proto, kIOServicePlane, &cit) == KERN_SUCCESS) {
                io_service_t ch;
                while ((ch = IOIteratorNext(cit)) != IO_OBJECT_NULL) {
                    if (IOObjectConformsTo(ch, "AppleUVDMEndpoint")) {
                        ep = ch; /* keep */
                        break;
                    }
                    IOObjectRelease(ch);
                }
                IOObjectRelease(cit);
            }
            IOObjectRelease(proto);
            break;
        }
        IOObjectRelease(proto);
    }
    IOObjectRelease(it);
    return ep;
}

static void try_scalar(io_connect_t c, uint32_t sel, const char *name,
                       const uint64_t *in, uint32_t inCnt,
                       uint32_t outCntMax) {
    uint64_t out[8] = {0};
    uint32_t outCnt = outCntMax;
    kern_return_t kr = IOConnectCallScalarMethod(c, sel, in, inCnt, out, &outCnt);
    printf("[sel %u %s] inCnt=%u → 0x%08x (%s) outCnt=%u",
           sel, name, inCnt, kr, mach_error_string(kr), outCnt);
    for (uint32_t i = 0; i < outCnt && i < 4; i++)
        printf(" out[%u]=0x%llx", i, (unsigned long long)out[i]);
    printf("\n");
}

int main(int argc, char **argv) {
    int do_write = 0;
    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--write") == 0) do_write = 1;

    printf("=== UVDM HomePod live exercise ===\n");
    printf("uid=%d euid=%d write=%s\n\n", getuid(), geteuid(),
           do_write ? "YES" : "no (pass --write)");

    io_service_t ep = find_homepod_endpoint();
    if (!ep) {
        fprintf(stderr, "HomePod AppleUVDMEndpoint not found\n");
        return 1;
    }
    printf("Found HomePod DataEP endpoint\n");

    io_connect_t conn = IO_OBJECT_NULL;
    kern_return_t kr = IOServiceOpen(ep, mach_task_self(), 0, &conn);
    printf("IOServiceOpen: 0x%08x (%s)\n", kr, mach_error_string(kr));
    if (kr != KERN_SUCCESS) {
        IOObjectRelease(ep);
        printf("Cannot proceed without UserClient connection.\n");
        return 2;
    }
    printf("Connection OK: 0x%x\n\n", conn);

    /* sel 6: getTransportParameters — read-only struct */
    uint8_t tp[16] = {0};
    size_t tpsz = 4;
    kr = IOConnectCallStructMethod(conn, 6, NULL, 0, tp, &tpsz);
    printf("[sel 6 getTransportParameters] 0x%08x (%s) size=%zu\n",
           kr, mach_error_string(kr), tpsz);
    if (kr == KERN_SUCCESS) dump_hex("TransportParameters", tp, tpsz);

    /* sel 0 openEndpoint */
    try_scalar(conn, 0, "openEndpoint", NULL, 0, 0);

    /* sel 2 readAccess — need 3 input scalars: addr, len, offset-ish
     * Lib packs vm addr + length + offset. Without exact ABI we try
     * conservative small read: allocate page, pass addr/len/0.
     */
    vm_address_t page = 0;
    kr = vm_allocate(mach_task_self(), &page, 0x1000, VM_FLAGS_ANYWHERE);
    if (kr == KERN_SUCCESS) {
        memset((void *)page, 0, 0x1000);
        uint64_t rin[3] = { (uint64_t)page, 4, 0 };
        uint64_t rout[2] = {0};
        uint32_t roc = 2;
        kr = IOConnectCallScalarMethod(conn, 2, rin, 3, rout, &roc);
        printf("[sel 2 readAccess] 0x%08x (%s) outCnt=%u o0=%llu o1=%llu\n",
               kr, mach_error_string(kr), roc,
               (unsigned long long)rout[0], (unsigned long long)rout[1]);
        if (kr == KERN_SUCCESS) dump_hex("readAccess buf", (void *)page, 16);

        if (do_write) {
            /* Controlled write: 4 zero bytes at offset 0 — document result */
            uint8_t pattern[4] = { 0x00, 0x00, 0x00, 0x00 };
            memcpy((void *)page, pattern, 4);
            uint64_t win[3] = { (uint64_t)page, 4, 0 };
            uint64_t wout[1] = {0};
            uint32_t woc = 1;
            kr = IOConnectCallScalarMethod(conn, 4, win, 3, wout, &woc);
            printf("[sel 4 writeAccess ZERO@0 len4] 0x%08x (%s) outCnt=%u o0=%llu\n",
                   kr, mach_error_string(kr), woc, (unsigned long long)wout[0]);

            /* Re-read same window */
            memset((void *)page, 0xee, 16);
            roc = 2; rout[0]=rout[1]=0;
            kr = IOConnectCallScalarMethod(conn, 2, rin, 3, rout, &roc);
            printf("[sel 2 readAccess after write] 0x%08x outCnt=%u\n", kr, roc);
            if (kr == KERN_SUCCESS) dump_hex("buf after write", (void *)page, 16);
        }
        vm_deallocate(mach_task_self(), page, 0x1000);
    }

    /* sel 7 lockBus — expected invalid (not in dispatch) */
    uint64_t lock_in[1] = { 1000 };
    try_scalar(conn, 7, "lockBus?", lock_in, 1, 0);
    try_scalar(conn, 8, "sel8?", NULL, 0, 0);

    /* sel 1 closeEndpoint */
    try_scalar(conn, 1, "closeEndpoint", NULL, 0, 0);

    IOServiceClose(conn);
    IOObjectRelease(ep);
    printf("\nDone.\n");
    return 0;
}
