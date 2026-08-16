#!/usr/bin/env python3
"""Decode raw_descriptors bins from t8006_dfu_descriptor_capture. Read-only."""
from __future__ import annotations

import struct
import sys
from pathlib import Path


def hexdump(b: bytes) -> str:
    lines = []
    for i in range(0, len(b), 16):
        chunk = b[i : i + 16]
        hexs = " ".join(f"{x:02x}" for x in chunk)
        lines.append(f"{i:04x}: {hexs}")
    return "\n".join(lines)


def decode_device(b: bytes) -> list[str]:
    if len(b) < 18:
        return [f"too short ({len(b)})"]
    (
        bLength,
        bDescriptorType,
        bcdUSB,
        bDeviceClass,
        bDeviceSubClass,
        bDeviceProtocol,
        bMaxPacketSize0,
        idVendor,
        idProduct,
        bcdDevice,
        iManufacturer,
        iProduct,
        iSerialNumber,
        bNumConfigurations,
    ) = struct.unpack_from("<BBHBBBBHHHBBB B".replace(" ", ""), b, 0)
    return [
        f"bLength={bLength}",
        f"bDescriptorType=0x{bDescriptorType:02x} (DEVICE)",
        f"bcdUSB=0x{bcdUSB:04x}",
        f"bDeviceClass=0x{bDeviceClass:02x}",
        f"bDeviceSubClass=0x{bDeviceSubClass:02x}",
        f"bDeviceProtocol=0x{bDeviceProtocol:02x}",
        f"bMaxPacketSize0={bMaxPacketSize0}",
        f"idVendor=0x{idVendor:04x}",
        f"idProduct=0x{idProduct:04x}",
        f"bcdDevice=0x{bcdDevice:04x}",
        f"iManufacturer={iManufacturer}",
        f"iProduct={iProduct}",
        f"iSerialNumber={iSerialNumber}",
        f"bNumConfigurations={bNumConfigurations}",
    ]


def decode_config_tree(b: bytes) -> list[str]:
    out: list[str] = []
    if len(b) < 9:
        return [f"config too short ({len(b)})"]
    bLength, bDescriptorType, wTotalLength, bNumInterfaces, bConfigurationValue, iConfiguration, bmAttributes, bMaxPower = struct.unpack_from(
        "<BBHBBBBB", b, 0
    )
    out += [
        f"bLength={bLength}",
        f"bDescriptorType=0x{bDescriptorType:02x} (CONFIGURATION)",
        f"wTotalLength={wTotalLength}",
        f"bNumInterfaces={bNumInterfaces}",
        f"bConfigurationValue={bConfigurationValue}",
        f"iConfiguration={iConfiguration}",
        f"bmAttributes=0x{bmAttributes:02x}",
        f"bMaxPower={bMaxPower} (units of 2mA → {bMaxPower * 2} mA)",
    ]
    off = bLength
    while off + 2 <= len(b):
        bl = b[off]
        bt = b[off + 1]
        if bl < 2:
            out.append(f"@0x{off:x}: invalid bLength={bl}")
            break
        chunk = b[off : off + bl]
        if bt == 0x04 and bl >= 9:  # interface
            out.append(
                "INTERFACE: "
                f"bInterfaceNumber={chunk[2]} bAlternateSetting={chunk[3]} "
                f"bNumEndpoints={chunk[4]} "
                f"bInterfaceClass=0x{chunk[5]:02x} "
                f"bInterfaceSubClass=0x{chunk[6]:02x} "
                f"bInterfaceProtocol=0x{chunk[7]:02x} "
                f"iInterface={chunk[8]}"
            )
        elif bt == 0x05 and bl >= 7:  # endpoint
            out.append(
                "ENDPOINT: "
                f"bEndpointAddress=0x{chunk[2]:02x} "
                f"bmAttributes=0x{chunk[3]:02x} "
                f"wMaxPacketSize={chunk[4] | (chunk[5] << 8)} "
                f"bInterval={chunk[6]}"
            )
        elif bt == 0x21 and bl >= 7:  # DFU functional
            bmAttr, detach, xfer = struct.unpack_from("<BHH", chunk, 2)
            out.append(
                "DFU_FUNCTIONAL: "
                f"bmAttributes=0x{bmAttr:02x} "
                f"wDetachTimeOut={detach} "
                f"wTransferSize={xfer} (0x{xfer:x})"
            )
            if bl >= 9:
                out.append(f"  bcdDFUVersion=0x{chunk[7] | (chunk[8] << 8):04x}")
        else:
            out.append(f"DESC type=0x{bt:02x} len={bl} raw={chunk.hex()}")
        off += bl
    return out


def main() -> int:
    d = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    lines: list[str] = [
        "# Decoded USB descriptors — T8006_SECUREROM_DESCRIPTOR_CAPTURE_001",
        "",
        f"Source dir: `{d}`",
        "",
    ]
    dev = d / "device_descriptor.bin"
    if not dev.exists():
        lines += [
            "## Status",
            "",
            "**BLOCKED / UNBEKANNT:** `device_descriptor.bin` fehlt — kein erfolgreicher Capture.",
            "",
        ]
        (d / "decoded_descriptors.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
        print("no device_descriptor.bin")
        return 1

    db = dev.read_bytes()
    lines += ["## Device descriptor", "", "```", hexdump(db), "```", ""]
    for row in decode_device(db):
        lines.append(f"- {row}")
    lines.append("")

    for cfg in sorted(d.glob("config_descriptor_*.bin")):
        cb = cfg.read_bytes()
        lines += [f"## {cfg.name}", "", "```", hexdump(cb), "```", ""]
        for row in decode_config_tree(cb):
            lines.append(f"- {row}")
        lines.append("")

    for name in ("manufacturer", "product", "serial"):
        sb = d / f"string_{name}.bin"
        st = d / f"string_{name}.txt"
        if sb.exists():
            lines += [f"## String {name}", "", "```", hexdump(sb.read_bytes()), "```", ""]
        if st.exists():
            lines.append(f"ASCII: `{st.read_text(encoding='utf-8', errors='replace').strip()}`")
            lines.append("")

    raw = d / "raw_descriptors.bin"
    if raw.exists():
        lines += [
            "## Concatenated raw_descriptors.bin",
            "",
            f"Size: {raw.stat().st_size} bytes",
            "",
            "```",
            hexdump(raw.read_bytes()),
            "```",
            "",
        ]

    (d / "decoded_descriptors.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {d / 'decoded_descriptors.md'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
