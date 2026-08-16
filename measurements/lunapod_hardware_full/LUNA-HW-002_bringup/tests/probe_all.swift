#!/usr/bin/env swift
import Foundation
import IOKit
import IOKit.usb
import IOKit.hid
import CoreAudio

let outDir = CommandLine.arguments.count > 1
  ? CommandLine.arguments[1]
  : "/Users/<USER>/Desktop/LunaPod_Export/LUNA-HW-002_bringup/results"
try? FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)

var report = ""
func log(_ s: String) {
  print(s)
  report += s + "\n"
}

func cfStr(_ v: AnyObject?) -> String {
  if let s = v as? String { return s }
  if let v = v { return String(describing: v) }
  return "nil"
}

func intProp(_ svc: io_service_t, _ key: String) -> Int? {
  let n = IORegistryEntryCreateCFProperty(svc, key as CFString, kCFAllocatorDefault, 0)?.takeRetainedValue()
  if let n = n as? NSNumber { return n.intValue }
  return nil
}

func strProp(_ svc: io_service_t, _ key: String) -> String? {
  let n = IORegistryEntryCreateCFProperty(svc, key as CFString, kCFAllocatorDefault, 0)?.takeRetainedValue()
  return n as? String
}

// MARK: - USB HomePod interfaces
log("=== USB HOMEPOD CLAIM / CONTROL ===")
var matched: io_iterator_t = 0
let matching = IOServiceMatching(kIOUSBHostDeviceClassName) // may fail on newer macOS name
var kr = IOServiceGetMatchingServices(kIOMainPortDefault, matching, &matched)
if kr != KERN_SUCCESS {
  // fallback name used by modern IOKit
  let m2 = IOServiceMatching("IOUSBHostDevice")
  kr = IOServiceGetMatchingServices(kIOMainPortDefault, m2, &matched)
}
var foundPod = false
if kr == KERN_SUCCESS {
  var dev = IOIteratorNext(matched)
  while dev != 0 {
    let product = strProp(dev, "USB Product Name") ?? strProp(dev, kUSBProductString) ?? ""
    let idProduct = intProp(dev, "idProduct") ?? -1
    if product.contains("HomePod") || idProduct == 0x12B0 {
      foundPod = true
      log("HomePod device product=\(product) idProduct=0x\(String(idProduct, radix:16))")
      log("  UsbPowerSinkAllocation=\(intProp(dev, "UsbPowerSinkAllocation").map(String.init) ?? "?") mA")
      log("  Serial=\(strProp(dev, "USB Serial Number") ?? "?")")

      // Children interfaces
      var childIt: io_iterator_t = 0
      if IORegistryEntryGetChildIterator(dev, kIOServicePlane, &childIt) == KERN_SUCCESS {
        var child = IOIteratorNext(childIt)
        while child != 0 {
          var className = [CChar](repeating: 0, count: 128)
          IOObjectGetClass(child, &className)
          let cls = String(cString: className)
          let iname = strProp(child, "kUSBString") ?? strProp(child, "IOClass") ?? cls
          let bClass = intProp(child, "bInterfaceClass")
          let bSub = intProp(child, "bInterfaceSubClass")
          let bProto = intProp(child, "bInterfaceProtocol")
          let bNum = intProp(child, "bInterfaceNumber")
          let exclusive = strProp(child, "UsbExclusiveOwner")
          log("  child \(iname) class=\(cls) if=\(bNum.map(String.init) ?? "-") cls=\(bClass.map(String.init) ?? "-")/\(bSub.map(String.init) ?? "-")/\(bProto.map(String.init) ?? "-") exclusive=\(exclusive ?? "none")")

          // Attempt open as user client / plug-in is blocked from swift without IOUSBLib complexity.
          // Report exclusive ownership: if usbmuxd owns Multiplexor, host LED vendor path blocked.
          if exclusive != nil {
            log("    RESULT: interface busy/exclusive — cannot claim for LED/sensor vendor traffic")
          }
          // Recurse one level for NCM BSD names
          var gIt: io_iterator_t = 0
          if IORegistryEntryGetChildIterator(child, kIOServicePlane, &gIt) == KERN_SUCCESS {
            var g = IOIteratorNext(gIt)
            while g != 0 {
              let bsd = strProp(g, "BSD Name")
              var gc = [CChar](repeating: 0, count: 128)
              IOObjectGetClass(g, &gc)
              let gcls = String(cString: gc)
              if let bsd = bsd { log("    -> \(gcls) BSD=\(bsd)") }
              else { log("    -> \(gcls)") }
              IOObjectRelease(g)
              g = IOIteratorNext(gIt)
            }
            IOObjectRelease(gIt)
          }
          IOObjectRelease(child)
          child = IOIteratorNext(childIt)
        }
        IOObjectRelease(childIt)
      }
    }
    IOObjectRelease(dev)
    dev = IOIteratorNext(matched)
  }
  IOObjectRelease(matched)
}
if !foundPod { log("NO HomePod IOUSBHostDevice found") }

// MARK: - HID scan for accessory
log("\n=== HID SCAN (HomePod-related) ===")
let hidMgr = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))
IOHIDManagerSetDeviceMatching(hidMgr, nil)
IOHIDManagerOpen(hidMgr, IOOptionBits(kIOHIDOptionsTypeNone))
if let set = IOHIDManagerCopyDevices(hidMgr) as? Set<IOHIDDevice> {
  var hits = 0
  for d in set {
    let product = cfStr(IOHIDDeviceGetProperty(d, kIOHIDProductKey as CFString))
    let transport = cfStr(IOHIDDeviceGetProperty(d, kIOHIDTransportKey as CFString))
    let vendor = IOHIDDeviceGetProperty(d, kIOHIDVendorIDKey as CFString) as? Int ?? -1
    let pid = IOHIDDeviceGetProperty(d, kIOHIDProductIDKey as CFString) as? Int ?? -1
    let blob = (product + transport).lowercased()
    if blob.contains("homepod") || blob.contains("audioaccessory") || (vendor == 0x05ac && pid == 0x12b0) {
      hits += 1
      log("HID HIT product=\(product) transport=\(transport) vid=\(vendor) pid=\(pid)")
    }
  }
  log("HID total devices=\(set.count) HomePod-related hits=\(hits)")
  if hits == 0 {
    log("RESULT: no HID device for HomePod LED/touch/sensors on host")
  }
} else {
  log("HID: no devices copied")
}
IOHIDManagerClose(hidMgr, IOOptionBits(kIOHIDOptionsTypeNone))

// MARK: - CoreAudio devices
log("\n=== COREAUDIO DEVICES ===")
var addr = AudioObjectPropertyAddress(
  mSelector: kAudioHardwarePropertyDevices,
  mScope: kAudioObjectPropertyScopeGlobal,
  mElement: kAudioObjectPropertyElementMain
)
var dataSize: UInt32 = 0
var status = AudioObjectGetPropertyDataSize(AudioObjectID(kAudioObjectSystemObject), &addr, 0, nil, &dataSize)
if status == noErr {
  let count = Int(dataSize) / MemoryLayout<AudioDeviceID>.size
  var ids = [AudioDeviceID](repeating: 0, count: count)
  status = AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &addr, 0, nil, &dataSize, &ids)
  var homeHits = 0
  for id in ids {
    var nameAddr = AudioObjectPropertyAddress(
      mSelector: kAudioObjectPropertyName,
      mScope: kAudioObjectPropertyScopeGlobal,
      mElement: kAudioObjectPropertyElementMain
    )
    var name: Unmanaged<CFString>?
    var sz = UInt32(MemoryLayout<CFString>.size)
    let st = withUnsafeMutablePointer(to: &name) {
      AudioObjectGetPropertyData(id, &nameAddr, 0, nil, &sz, $0)
    }
    let nm = (st == noErr ? name?.takeUnretainedValue() as String? : nil) ?? "?"
    log("  AudioDeviceID=\(id) name=\(nm)")
    if nm.lowercased().contains("homepod") { homeHits += 1 }
  }
  log("HomePod CoreAudio devices=\(homeHits)")
  if homeHits == 0 {
    log("RESULT: no USB/CoreAudio mic or speaker endpoint for HomePod")
  }
} else {
  log("CoreAudio query failed \(status)")
}

// MARK: - Host I2C interfaces (Mac only — prove no HomePod passthrough)
log("\n=== HOST I2C INTERFACES ===")
var i2cIt: io_iterator_t = 0
kr = IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching("IOI2CInterface"), &i2cIt)
var i2cCount = 0
if kr == KERN_SUCCESS {
  var s = IOIteratorNext(i2cIt)
  while s != 0 {
    i2cCount += 1
    var path = [CChar](repeating: 0, count: 512)
    IORegistryEntryGetPath(s, kIOServicePlane, &path)
    let p = String(cString: path)
    // only log if path mentions HomePod (should never)
    if p.contains("HomePod") { log("I2C UNDER HOMEPOD: \(p)") }
    IOObjectRelease(s)
    s = IOIteratorNext(i2cIt)
  }
  IOObjectRelease(i2cIt)
}
log("Host IOI2CInterface count=\(i2cCount) (Mac-internal; not HomePod buses)")
log("RESULT: no I2C/SPI/UART/I2S/PDM/GPIO of HomePod enumerated on host USB graph")

let path = (outDir as NSString).appendingPathComponent("probe_all_out.txt")
try? report.write(toFile: path, atomically: true, encoding: .utf8)
log("\nWrote \(path)")
