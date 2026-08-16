/*
 * exit_recovery_once.c — Recovery → BootedOS via MobileDevice (SetAutoBoot + Reboot)
 *
 * For AudioAccessory in USB Recovery (PID 0x1281). Uses existing USB connection only.
 */

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/usb/IOUSBLib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct AMRecoveryModeDevice *AMRecoveryModeDeviceRef;

extern AMRecoveryModeDeviceRef AMRecoveryModeDeviceCreateWithIOService(io_service_t service)
    __attribute__((weak_import));
extern int AMRecoveryModeDeviceSetAutoBoot(AMRecoveryModeDeviceRef device, int auto_boot)
    __attribute__((weak_import));
extern int AMRecoveryModeDeviceReboot(AMRecoveryModeDeviceRef device) __attribute__((weak_import));

static const char *err_str(int rc) {
    return rc == 0 ? "ok" : "error";
}

static io_service_t find_recovery_usb(uint16_t want_pid) {
    io_iterator_t iter = 0;
    kern_return_t kr = IOServiceGetMatchingServices(
        kIOMainPortDefault,
        IOServiceMatching(kIOUSBDeviceClassName),
        &iter);
    if (kr != KERN_SUCCESS) return 0;

    io_service_t service = 0;
    io_service_t found = 0;
    while ((service = IOIteratorNext(iter)) != 0) {
        CFNumberRef pid_num = IORegistryEntryCreateCFProperty(
            service, CFSTR(kUSBProductID), kCFAllocatorDefault, 0);
        if (!pid_num) {
            IOObjectRelease(service);
            continue;
        }
        int pid = 0;
        CFNumberGetValue(pid_num, kCFNumberIntType, &pid);
        CFRelease(pid_num);
        if ((uint16_t)pid == want_pid) {
            found = service;
            break;
        }
        IOObjectRelease(service);
    }
    IOObjectRelease(iter);
    return found;
}

int main(void) {
    if (!AMRecoveryModeDeviceCreateWithIOService ||
        !AMRecoveryModeDeviceSetAutoBoot ||
        !AMRecoveryModeDeviceReboot) {
        fprintf(stderr, "MobileDevice recovery symbols missing\n");
        return 1;
    }

    io_service_t usb = find_recovery_usb(0x1281);
    if (!usb) {
        fprintf(stderr, "No USB device with PID 0x1281 found\n");
        return 2;
    }

    printf("FOUND_USB\tpid=0x1281\n");

    AMRecoveryModeDeviceRef recovery = AMRecoveryModeDeviceCreateWithIOService(usb);
    IOObjectRelease(usb);
    if (!recovery) {
        fprintf(stderr, "AMRecoveryModeDeviceCreateWithIOService failed\n");
        return 3;
    }

    int rc = AMRecoveryModeDeviceSetAutoBoot(recovery, 1);
    printf("SetAutoBoot(true)\trc=0x%08x\t%s\n", rc, err_str(rc));
    if (rc != 0) {
        return 4;
    }

    rc = AMRecoveryModeDeviceReboot(recovery);
    printf("Reboot\t\trc=0x%08x\t%s\n", rc, err_str(rc));

    return rc == 0 ? 0 : 5;
}
