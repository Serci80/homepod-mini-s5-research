#!/usr/bin/env python3
"""
analyze_nandinfo.py — local-only structural analysis of private/nand/NANDInfo.bin
Does not print full binary, full strings, or private identifiers to stdout by default.
Writes redacted analysis artifacts under logs/raw/ (caller redacts further for export).
"""
from __future__ import annotations

import argparse
import hashlib
import math
import plistlib
import re
import struct
import sys
from collections import Counter
from pathlib import Path


SENSITIVE_PATTERNS = [
    re.compile(rb"\b[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}\b"),
    re.compile(rb"\b([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}\b"),
    re.compile(rb"\b[A-Z0-9]{10,14}\b"),  # coarse serial-like; applied only to string list with care
]


def shannon_entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = Counter(data)
    n = len(data)
    return -sum((c / n) * math.log2(c / n) for c in counts.values())


def hexdump(data: bytes, width: int = 16) -> str:
    lines = []
    for i in range(0, len(data), width):
        chunk = data[i : i + width]
        hexpart = " ".join(f"{b:02x}" for b in chunk)
        asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        lines.append(f"{i:08x}  {hexpart:<{width * 3}}  {asc}")
    return "\n".join(lines)


def printable_strings(data: bytes, min_len: int = 4) -> list[str]:
    out = []
    cur = bytearray()
    for b in data:
        if 32 <= b < 127:
            cur.append(b)
        else:
            if len(cur) >= min_len:
                out.append(cur.decode("ascii", errors="ignore"))
            cur.clear()
    if len(cur) >= min_len:
        out.append(cur.decode("ascii", errors="ignore"))
    return out


def redact_string(s: str) -> str:
    s = re.sub(
        r"[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}",
        "[REDACTED-UDID]",
        s,
    )
    s = re.sub(r"([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}", "[REDACTED-MAC]", s)
    return s


def magic_report(data: bytes) -> list[str]:
    findings = []
    if data[:8] == b"bplist00":
        findings.append("magic: bplist00 (binary property list)")
    elif data[:5] == b"<?xml":
        findings.append("magic: <?xml (possible XML plist)")
    elif data[:6] == b"bplist":
        findings.append(f"magic: bplist variant {data[:8]!r}")
    elif data[:2] == b"\x1f\x8b":
        findings.append("magic: gzip")
    elif data[:2] == b"PK":
        findings.append("magic: ZIP/PK")
    elif data[:4] == b"\x28\xb5\x2f\xfd":
        findings.append("magic: zstd")
    elif data[:4] == b"\x04\x22\x4d\x18":
        findings.append("magic: LZ4 frame")
    elif len(data) >= 2 and data[0] == 0x30 and data[1] in (0x80, 0x81, 0x82, 0x83):
        findings.append("hint: possible ASN.1 DER SEQUENCE (0x30 …)")
    else:
        findings.append(f"magic: first8={data[:8].hex()} ascii={data[:8]!r}")
    return findings


def walk_plist(obj, path="$", keys=None, types=None, depth=0, max_depth=12):
    if keys is None:
        keys = set()
    if types is None:
        types = Counter()
    if depth > max_depth:
        return keys, types
    tname = type(obj).__name__
    types[tname] += 1
    if isinstance(obj, dict):
        for k, v in obj.items():
            keys.add(str(k))
            walk_plist(v, f"{path}.{k}", keys, types, depth + 1, max_depth)
    elif isinstance(obj, list):
        types["list_len_samples"] += 0
        for i, v in enumerate(obj[:50]):
            walk_plist(v, f"{path}[{i}]", keys, types, depth + 1, max_depth)
        if len(obj) > 50:
            types["list_truncated"] += 1
    return keys, types


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("binpath", type=Path, default=Path("private/nand/NANDInfo.bin"), nargs="?")
    ap.add_argument("--out-dir", type=Path, required=True)
    args = ap.parse_args()

    data = args.binpath.read_bytes()
    out = args.out_dir
    out.mkdir(parents=True, exist_ok=True)

    sha = hashlib.sha256(data).hexdigest()
    ent = shannon_entropy(data)
    first = data[:256]
    last = data[-256:] if len(data) >= 256 else data

    summary = []
    summary.append(f"size_bytes\t{len(data)}")
    summary.append(f"sha256\t{sha}")
    summary.append(f"entropy_bits_per_byte\t{ent:.6f}")
    summary.append(f"entropy_max\t8.0")
    for line in magic_report(data):
        summary.append(f"magic\t{line}")

    # compression heuristic: high entropy near 8 and no bplist magic
    if data[:8] == b"bplist00":
        summary.append("compressed_heuristic\tno (bplist00)")
        summary.append("format_candidate\tbinary_plist")
    elif ent > 7.5:
        summary.append("compressed_heuristic\tpossibly_high_entropy")
        summary.append("format_candidate\tunknown_high_entropy")
    else:
        summary.append("compressed_heuristic\tlow/medium_entropy_not_proof")
        summary.append("format_candidate\tsee_magic")

    (out / "summary.txt").write_text("\n".join(summary) + "\n", encoding="utf-8")
    (out / "hexdump_first256.txt").write_text(hexdump(first) + "\n", encoding="utf-8")
    (out / "hexdump_last256.txt").write_text(hexdump(last) + "\n", encoding="utf-8")

    strings = printable_strings(data, 4)
    # redacted sample only (first 40 unique)
    red_strings = []
    seen = set()
    for s in strings:
        rs = redact_string(s)
        if rs in seen:
            continue
        seen.add(rs)
        red_strings.append(rs)
        if len(red_strings) >= 40:
            break
    (out / "strings_sample_redacted.txt").write_text(
        f"total_strings_ge4\t{len(strings)}\n" + "\n".join(red_strings) + "\n",
        encoding="utf-8",
    )

    # plist attempt
    plist_report = []
    try:
        obj = plistlib.loads(data)
        plist_report.append("plistlib\tOK")
        keys, types = walk_plist(obj)
        plist_report.append(f"root_type\t{type(obj).__name__}")
        if isinstance(obj, dict):
            plist_report.append(f"root_key_count\t{len(obj)}")
        elif isinstance(obj, list):
            plist_report.append(f"root_list_count\t{len(obj)}")
        plist_report.append("keys_sorted\t" + ",".join(sorted(keys)))
        for t, c in sorted(types.items()):
            plist_report.append(f"type_count\t{t}\t{c}")

        # shallow root overview without dumping sensitive leaf values
        if isinstance(obj, dict):
            for k in sorted(obj.keys(), key=str):
                v = obj[k]
                if isinstance(v, (bytes, bytearray)):
                    plist_report.append(f"root.{k}\ttype=bytes\tlen={len(v)}")
                elif isinstance(v, dict):
                    plist_report.append(f"root.{k}\ttype=dict\tcount={len(v)}")
                elif isinstance(v, list):
                    plist_report.append(f"root.{k}\ttype=list\tcount={len(v)}")
                elif isinstance(v, (int, float, bool)):
                    plist_report.append(f"root.{k}\ttype={type(v).__name__}\tvalue={v}")
                elif isinstance(v, str):
                    plist_report.append(f"root.{k}\ttype=str\tvalue={redact_string(v)}")
                else:
                    plist_report.append(f"root.{k}\ttype={type(v).__name__}")
        elif isinstance(obj, list):
            plist_report.append(f"root_list_len\t{len(obj)}")
            if obj:
                plist_report.append(f"root_list_elem0_type\t{type(obj[0]).__name__}")
    except Exception as e:
        plist_report.append(f"plistlib\tFAIL\t{type(e).__name__}: {e}")

    (out / "plist_analysis.txt").write_text("\n".join(plist_report) + "\n", encoding="utf-8")

    # ASN.1 note only if magic hint
    asn = []
    if len(data) >= 2 and data[0] == 0x30:
        asn.append("asn1_hint\tleading_0x30_present")
        asn.append("asn1_parse\tnot_run_without_stronger_evidence")
    else:
        asn.append("asn1_hint\tnone")
    (out / "asn1_notes.txt").write_text("\n".join(asn) + "\n", encoding="utf-8")

    # Fixed-size LE record hypothesis (u32,u32,u64) — structural only
    rec_lines = []
    if len(data) % 16 == 0:
        import struct
        from collections import Counter as C2

        nrec = len(data) // 16
        tags = C2()
        f1 = C2()
        zero_recs = 0
        for i in range(nrec):
            a, b, val = struct.unpack_from("<IIQ", data, i * 16)
            tags[a] += 1
            f1[b] += 1
            if a == 0 and b == 0 and val == 0:
                zero_recs += 1
        rec_lines.append(f"divisible_by_16\tyes")
        rec_lines.append(f"assumed_record_size\t16")
        rec_lines.append(f"assumed_record_count\t{nrec}")
        rec_lines.append(f"all_zero_records\t{zero_recs}")
        rec_lines.append(f"non_zero_records\t{nrec - zero_recs}")
        rec_lines.append(f"unique_field0_values\t{len(tags)}")
        rec_lines.append(f"field1_histogram\t{dict(sorted(f1.items()))}")
        rec_lines.append("layout_hypothesis\tlittle_endian_u32_u32_u64_per_16_bytes")
        rec_lines.append("layout_status\tinterpretation_not_confirmed_by_spec")
    else:
        rec_lines.append("divisible_by_16\tno")
    (out / "record_layout.txt").write_text("\n".join(rec_lines) + "\n", encoding="utf-8")

    print("OK", args.binpath, "size", len(data), "sha256", sha, "entropy", f"{ent:.4f}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
