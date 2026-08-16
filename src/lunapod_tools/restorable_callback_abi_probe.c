/*
 * restorable_callback_abi_probe.c
 *
 * Diagnose AMRestorableDeviceRegisterForNotifications callback ABI on arm64.
 * - Naked trampoline captures x0-x7 raw per callback
 * - Safe pointer/readability checks only; CFGetTypeID only if readable
 * - NO EnterRecovery, NO PutIntoDFU, NO CreateFromAMDevice
 */

#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <inttypes.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct am_restorable_device *AMRestorableDeviceRef;

extern int AMRestorableDeviceRegisterForNotifications(
    void (*callback)(void), unsigned int, void *) __attribute__((weak_import));
extern int AMRestorableDeviceUnregisterForNotifications(unsigned int) __attribute__((weak_import));

typedef struct {
    uint64_t x[8];
} RegSnap;

static int g_cb_count = 0;
static unsigned int g_client_id = 0;
static void *g_user_data = (void *)0xDEADBEEFCAFEBABEULL;

static int ptr_readable(uint64_t addr, size_t *avail) {
    if (addr == 0) {
        if (avail) *avail = 0;
        return 0;
    }
    if (addr < 0x1000UL) {
        if (avail) *avail = 0;
        return 0;
    }
    mach_vm_address_t region = (mach_vm_address_t)addr;
    mach_vm_size_t size = 0;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t obj = MACH_PORT_NULL;
    kern_return_t kr = mach_vm_region(mach_task_self(), &region, &size,
                                      VM_REGION_BASIC_INFO_64,
                                      (vm_region_info_t)&info, &count, &obj);
    if (kr != KERN_SUCCESS) {
        if (avail) *avail = 0;
        return 0;
    }
    if (addr < region || region + size <= addr) {
        if (avail) *avail = 0;
        return 0;
    }
    if (!(info.protection & VM_PROT_READ)) {
        if (avail) *avail = 0;
        return 0;
    }
    if (avail) *avail = (size_t)(region + size - addr);
    return 1;
}

static void log_cf_typeid(uint64_t addr, char *out, size_t outn) {
    out[0] = '\0';
    size_t avail = 0;
    if (!ptr_readable(addr, &avail) || avail < 16) {
        snprintf(out, outn, "cf=skip_not_readable");
        return;
    }
    /* First qword should be isa/type pointer for CF/ObjC objects */
    uint64_t first = 0;
    memcpy(&first, (const void *)(uintptr_t)addr, sizeof(first));
    if (!ptr_readable(first, &avail)) {
        snprintf(out, outn, "cf=skip_bad_isa");
        return;
    }
    CFTypeID tid = CFGetTypeID((CFTypeRef)(uintptr_t)addr);
    snprintf(out, outn, "CFGetTypeID=%lu", (unsigned long)tid);
}

void probe_handler(RegSnap *regs) {
    g_cb_count++;
    printf("ABI_CALLBACK\t#%d\n", g_cb_count);
    for (int i = 0; i < 8; i++) {
        uint64_t v = regs->x[i];
        size_t avail = 0;
        int readable = ptr_readable(v, &avail);
        char cfbuf[64] = {0};
        if (readable) log_cf_typeid(v, cfbuf, sizeof(cfbuf));

        int is_userdata = (g_user_data && v == (uint64_t)(uintptr_t)g_user_data);
        printf("ABI_REG\tx%d\t0x%016" PRIx64 "\tnull=%s\treadable=%s\tavail=0x%zx\tuserdata=%s\t%s\n",
               i, v,
               v == 0 ? "yes" : "no",
               readable ? "yes" : "no",
               avail,
               is_userdata ? "yes" : "no",
               cfbuf[0] ? cfbuf : "cf=not_checked");
    }
    fflush(stdout);
}

/* Naked trampoline: preserve all argument registers at entry */
__attribute__((naked))
void restorable_abi_trampoline(void) {
    __asm__(
        "stp x29, x30, [sp, #-16]!\n"
        "mov x29, sp\n"
        "sub sp, sp, #64\n"
        "stp x0, x1, [sp, #0]\n"
        "stp x2, x3, [sp, #16]\n"
        "stp x4, x5, [sp, #32]\n"
        "stp x6, x7, [sp, #48]\n"
        "mov x0, sp\n"
        "bl _probe_handler\n"
        "add sp, sp, #64\n"
        "ldp x29, x30, [sp], #16\n"
        "ret\n"
    );
}

static void print_framework_info(void) {
    const char *md = "/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice";
    printf("FRAMEWORK_PATH\t%s\n", md);
    void *h = dlopen(md, RTLD_LAZY | RTLD_NOLOAD);
    if (!h) h = dlopen(md, RTLD_LAZY);
    if (h) {
        Dl_info info;
        if (dladdr(dlsym(h, "AMRestorableDeviceRegisterForNotifications"), &info)) {
            printf("FRAMEWORK_LOAD_BASE\t%p\n", info.dli_fbase);
            printf("FRAMEWORK_SYM\t%s\n", info.dli_sname ? info.dli_sname : "?");
        }
        dlclose(h);
    }
    printf("PROBE_USER_DATA\t%p\n", g_user_data);
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    setlinebuf(stderr);

    int wait_sec = 20;
    if (argc >= 2) wait_sec = atoi(argv[1]);
    if (wait_sec < 5) wait_sec = 5;
    if (wait_sec > 60) wait_sec = 60;

    printf("PROBE_START\trestorable_callback_abi_probe\n");
    print_framework_info();

    if (!AMRestorableDeviceRegisterForNotifications) {
        printf("FATAL\tAMRestorableDeviceRegisterForNotifications_missing\n");
        return 2;
    }

    int reg = AMRestorableDeviceRegisterForNotifications(restorable_abi_trampoline, 0, g_user_data);
    g_client_id = (unsigned int)reg;
    printf("AMRestorableDeviceRegisterForNotifications\t%d\n", reg);
    printf("WAIT_SEC\t%d\n", wait_sec);

    for (int i = 0; i < wait_sec * 10; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, true);
        usleep(100000);
    }

    if (AMRestorableDeviceUnregisterForNotifications && g_client_id) {
        int ur = AMRestorableDeviceUnregisterForNotifications(g_client_id);
        printf("AMRestorableDeviceUnregisterForNotifications\t0x%08X\n", (unsigned)ur);
    }

    printf("CALLBACKS_TOTAL\t%d\n", g_cb_count);
    printf("PROBE_END\trc=0\n");
    return 0;
}
