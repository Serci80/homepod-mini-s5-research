#!/usr/bin/env python3
"""
compare_nandinfo.py — multi-view differential analysis of NANDInfo snapshots.

Working hypotheses for each 16-byte block (not a confirmed spec):
  - 4 × uint32 little-endian
  - 2 × uint64 little-endian
  - uint32, uint32, uint64
  - 16 raw bytes

Compares two or more equal-sized blobs. Does not export raw blob files.
Redacts only UDID/MAC text patterns if they appear in printed output.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import Iterable

REC_SIZE = 16

UDID_RE = re.compile(
    r"\b[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}\b"
)
MAC_RE = re.compile(r"\b([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}\b")


def redact_text(s: str) -> str:
    s = UDID_RE.sub("[REDACTED-UDID]", s)
    s = MAC_RE.sub("[REDACTED-MAC]", s)
    return s


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_blob(path: Path) -> bytes:
    data = path.read_bytes()
    if len(data) % REC_SIZE != 0:
        raise ValueError(f"{path}: size {len(data)} not divisible by {REC_SIZE}")
    return data


def views(block: bytes) -> dict:
    u32s = struct.unpack("<IIII", block)
    u64s = struct.unpack("<QQ", block)
    u32_u32_u64 = struct.unpack("<IIQ", block)
    return {
        "u32x4": u32s,
        "u64x2": u64s,
        "u32_u32_u64": u32_u32_u64,
        "raw": block,
    }


def byte_mask(a: bytes, b: bytes) -> str:
    return "".join("1" if x != y else "0" for x, y in zip(a, b))


def hex16(b: bytes) -> str:
    return b.hex()


def analyze_change(offset: int, before: bytes, after: bytes) -> dict:
    vb = views(before)
    va = views(after)
    d_u32 = tuple(va["u32x4"][i] - vb["u32x4"][i] for i in range(4))
    # signed delta for display of wrap? keep python int subtraction (can be negative)
    d_u64 = tuple(va["u64x2"][i] - vb["u64x2"][i] for i in range(2))
    d_legacy = (
        va["u32_u32_u64"][0] - vb["u32_u32_u64"][0],
        va["u32_u32_u64"][1] - vb["u32_u32_u64"][1],
        va["u32_u32_u64"][2] - vb["u32_u32_u64"][2],
    )
    return {
        "offset": offset,
        "index": offset // REC_SIZE,
        "before": before,
        "after": after,
        "before_views": vb,
        "after_views": va,
        "delta_u32x4": d_u32,
        "delta_u64x2": d_u64,
        "delta_u32_u32_u64": d_legacy,
        "byte_mask": byte_mask(before, after),
        "zeroed": after == b"\x00" * 16 and before != b"\x00" * 16,
        "newly_set": before == b"\x00" * 16 and after != b"\x00" * 16,
    }


def compare_pair_bytes(name_a: str, data_a: bytes, name_b: str, data_b: bytes) -> dict:
    n = min(len(data_a), len(data_b))
    identical = 0
    changed = []
    for off in range(0, n, REC_SIZE):
        ba = data_a[off : off + REC_SIZE]
        bb = data_b[off : off + REC_SIZE]
        if ba == bb:
            identical += 1
            continue
        changed.append(analyze_change(off, ba, bb))
    return {
        "pair": (name_a, name_b),
        "blocks_compared": n // REC_SIZE,
        "identical": identical,
        "changed": changed,
        "len_a": len(data_a),
        "len_b": len(data_b),
    }


def group_identical_deltas(changed: list[dict]) -> dict:
    """
    Group changed blocks by several delta signatures:
      - delta_u32x4 tuple
      - delta_u64x2 tuple
      - delta of legacy value (u64 only)
      - each individual u32 delta component
    """
    groups = {
        "by_delta_u32x4": defaultdict(list),
        "by_delta_u64x2": defaultdict(list),
        "by_delta_legacy_value": defaultdict(list),
        "by_single_u32_delta": defaultdict(list),
    }
    for e in changed:
        groups["by_delta_u32x4"][e["delta_u32x4"]].append(e["offset"])
        groups["by_delta_u64x2"][e["delta_u64x2"]].append(e["offset"])
        groups["by_delta_legacy_value"][e["delta_u32_u32_u64"][2]].append(e["offset"])
        for i, d in enumerate(e["delta_u32x4"]):
            if d != 0:
                groups["by_single_u32_delta"][(i, d)].append(e["offset"])
    return groups


def print_change(e: dict) -> None:
    vb = e["before_views"]
    va = e["after_views"]
    lines = [
        f"offset=0x{e['offset']:x}\tindex={e['index']}",
        f"  u32x4_before\t{vb['u32x4']}",
        f"  u32x4_after\t{va['u32x4']}",
        f"  delta_u32x4\t{e['delta_u32x4']}",
        f"  u64x2_before\t{vb['u64x2']}",
        f"  u64x2_after\t{va['u64x2']}",
        f"  delta_u64x2\t{e['delta_u64x2']}",
        f"  u32_u32_u64_before\t{vb['u32_u32_u64']}",
        f"  u32_u32_u64_after\t{va['u32_u32_u64']}",
        f"  delta_u32_u32_u64\t{e['delta_u32_u32_u64']}",
        f"  raw_before\t{hex16(e['before'])}",
        f"  raw_after\t{hex16(e['after'])}",
        f"  byte_mask\t{e['byte_mask']}",
    ]
    if e["zeroed"]:
        lines.append("  flag\tzeroed")
    if e["newly_set"]:
        lines.append("  flag\tnewly_set")
    for line in lines:
        print(redact_text(line))


def print_delta_groups(groups: dict, highlight: set[int] | None = None) -> None:
    highlight = highlight or set()
    print("### grouped identical deltas (count>=2 or highlighted)")

    def emit(title: str, mapping: dict, key_fmt) -> None:
        print(f"#### {title}")
        items = sorted(mapping.items(), key=lambda kv: (-len(kv[1]), str(kv[0])))
        shown = 0
        for key, offs in items:
            interesting = len(offs) >= 2 or (
                isinstance(key, tuple)
                and any(isinstance(x, int) and abs(x) in highlight for x in (key if isinstance(key, tuple) else (key,)))
            ) or (isinstance(key, int) and abs(key) in highlight)
            # also highlight if any single component matches
            if isinstance(key, tuple):
                if any(isinstance(x, int) and abs(x) in highlight for x in key):
                    interesting = True
            if isinstance(key, int) and abs(key) in highlight:
                interesting = True
            if isinstance(key, tuple) and len(key) == 2 and isinstance(key[1], int) and abs(key[1]) in highlight:
                interesting = True
            if not interesting and len(offs) < 2:
                continue
            print(f"  delta={key_fmt(key)}\tcount={len(offs)}\toffsets=" + ",".join(f"0x{o:x}" for o in offs[:40]))
            if len(offs) > 40:
                print(f"    … +{len(offs) - 40} more")
            shown += 1
            if shown >= 80:
                print("  … truncated group listing")
                break
        if shown == 0:
            print("  (none)")

    emit("delta_u32x4", groups["by_delta_u32x4"], lambda k: str(k))
    emit("delta_u64x2", groups["by_delta_u64x2"], lambda k: str(k))
    emit("delta_legacy_u64_value", groups["by_delta_legacy_value"], lambda k: str(k))
    emit(
        "single_u32_component_delta (index,delta)",
        groups["by_single_u32_delta"],
        lambda k: f"u32[{k[0]}]={k[1]}",
    )


def field_histograms_u32(data: bytes) -> tuple[Counter, Counter, Counter, Counter]:
    c0, c1, c2, c3 = Counter(), Counter(), Counter(), Counter()
    for off in range(0, len(data), REC_SIZE):
        a, b, c, d = struct.unpack_from("<IIII", data, off)
        c0[a] += 1
        c1[b] += 1
        c2[c] += 1
        c3[d] += 1
    return c0, c1, c2, c3


def print_hist(counter: Counter, title: str, limit: int = 20) -> None:
    print(f"## {title}")
    print(f"unique\t{len(counter)}")
    for k, c in counter.most_common(limit):
        print(f"  {k}\t0x{k:x}\tcount={c}")


def classify_bcd(
    data_b: bytes, data_c: bytes, data_d: bytes
) -> list[dict]:
    """
    Per-block classification across B → C (idle) and C → D (music):
      - time_only: changed B→C, unchanged C→D
      - music_additional: changed C→D (whether or not B→C changed)
      - constant: unchanged B→C and C→D
      - falling_instant: any u32/u64 view decreases on a step
      - mirrored_or_duplicate_counter: same non-zero delta appears at >=2 offsets on same step
      - structure_unclear: changed but does not fit clean buckets above alone
    """
    n = min(len(data_b), len(data_c), len(data_d))
    # precompute delta groups per step for mirrored detection
    ch_bc = []
    ch_cd = []
    for off in range(0, n, REC_SIZE):
        bb = data_b[off : off + REC_SIZE]
        cc = data_c[off : off + REC_SIZE]
        dd = data_d[off : off + REC_SIZE]
        if bb != cc:
            ch_bc.append(analyze_change(off, bb, cc))
        if cc != dd:
            ch_cd.append(analyze_change(off, cc, dd))

    def mirrored_offsets(changed: list[dict]) -> set[int]:
        by = defaultdict(list)
        for e in changed:
            # use full u32x4 delta as signature
            if e["delta_u32x4"] != (0, 0, 0, 0):
                by[e["delta_u32x4"]].append(e["offset"])
            if e["delta_u64x2"] != (0, 0):
                by[("u64",) + e["delta_u64x2"]].append(e["offset"])
        offs = set()
        for _sig, ol in by.items():
            if len(ol) >= 2:
                offs.update(ol)
        return offs

    mir_bc = mirrored_offsets(ch_bc)
    mir_cd = mirrored_offsets(ch_cd)

    rows = []
    for off in range(0, n, REC_SIZE):
        bb = data_b[off : off + REC_SIZE]
        cc = data_c[off : off + REC_SIZE]
        dd = data_d[off : off + REC_SIZE]
        ch_time = bb != cc
        ch_music = cc != dd
        labels = []
        if not ch_time and not ch_music:
            labels.append("constant")
        if ch_time and not ch_music:
            labels.append("time_only")
        if ch_music:
            labels.append("music_additional")

        falling = False
        for step_before, step_after in ((bb, cc), (cc, dd)):
            if step_before == step_after:
                continue
            e = analyze_change(off, step_before, step_after)
            if any(d < 0 for d in e["delta_u32x4"]) or any(d < 0 for d in e["delta_u64x2"]):
                falling = True
        if falling:
            labels.append("falling_instant")

        if off in mir_bc or off in mir_cd:
            labels.append("mirrored_or_duplicate_counter")

        # Structure unclear: legacy field0/field1 identity changes on a step
        # (not only the u64 value slot under u32/u32/u64 view).
        structural = False
        for step_before, step_after in ((bb, cc), (cc, dd)):
            if step_before == step_after:
                continue
            e = analyze_change(off, step_before, step_after)
            if e["delta_u32_u32_u64"][0] != 0 or e["delta_u32_u32_u64"][1] != 0:
                structural = True
        if structural:
            labels.append("structure_unclear")

        if (ch_time or ch_music) and not labels:
            labels.append("structure_unclear")

        detail = {}
        if ch_time:
            detail["B_to_C"] = analyze_change(off, bb, cc)
        if ch_music:
            detail["C_to_D"] = analyze_change(off, cc, dd)

        rows.append(
            {
                "offset": off,
                "index": off // REC_SIZE,
                "labels": sorted(set(labels)),
                "changed_time": ch_time,
                "changed_music": ch_music,
                "detail": detail,
            }
        )
    return rows


def write_pair_report(
    out_path: Path,
    label_a: str,
    data_a: bytes,
    label_b: str,
    data_b: bytes,
    highlight_deltas: set[int],
    max_changed_print: int,
) -> None:
    old_stdout = sys.stdout
    with out_path.open("w", encoding="utf-8") as fh:
        sys.stdout = fh
        try:
            print(f"# pair {label_a} → {label_b}")
            print(f"sha_{label_a}\t{sha256(data_a)}")
            print(f"sha_{label_b}\t{sha256(data_b)}")
            print(f"size_{label_a}\t{len(data_a)}")
            print(f"size_{label_b}\t{len(data_b)}")
            result = compare_pair_bytes(label_a, data_a, label_b, data_b)
            print(f"blocks_compared\t{result['blocks_compared']}")
            print(f"identical\t{result['identical']}")
            print(f"changed\t{len(result['changed'])}")
            print()
            print("## changed blocks")
            for e in result["changed"][:max_changed_print]:
                print_change(e)
                print()
            if len(result["changed"]) > max_changed_print:
                print(f"… truncated, total_changed={len(result['changed'])}")
            print()
            groups = group_identical_deltas(result["changed"])
            print_delta_groups(groups, highlight=highlight_deltas)
            print()
            print("# END")
        finally:
            sys.stdout = old_stdout


def write_classification(out_path: Path, rows: list[dict], max_detail: int = 100) -> None:
    counts = Counter()
    for r in rows:
        for lab in r["labels"]:
            counts[lab] += 1
    with out_path.open("w", encoding="utf-8") as fh:
        fh.write("# B_C_D classification\n")
        fh.write("note\tlabels are observational from B→C idle and C→D music steps only\n")
        fh.write("note\tno claim of NAND wear / temperature / I/O without controlled evidence\n\n")
        fh.write("## label counts\n")
        for lab, c in sorted(counts.items()):
            fh.write(f"{lab}\t{c}\n")
        fh.write("\n## non-constant blocks\n")
        shown = 0
        for r in rows:
            if r["labels"] == ["constant"]:
                continue
            fh.write(
                redact_text(
                    f"offset=0x{r['offset']:x}\tindex={r['index']}\t"
                    f"labels={','.join(r['labels'])}\t"
                    f"time={r['changed_time']}\tmusic={r['changed_music']}\n"
                )
            )
            if shown < max_detail:
                for step, e in r["detail"].items():
                    fh.write(
                        redact_text(
                            f"  {step}\tdelta_u32x4={e['delta_u32x4']}\t"
                            f"delta_u64x2={e['delta_u64x2']}\t"
                            f"delta_u32_u32_u64={e['delta_u32_u32_u64']}\t"
                            f"mask={e['byte_mask']}\n"
                        )
                    )
            shown += 1
        fh.write(f"\nnon_constant_blocks\t{shown}\n")
        fh.write("# END\n")


def main(argv: Iterable[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Multi-view NANDInfo snapshot compare")
    ap.add_argument("blobs", nargs="+", type=Path)
    ap.add_argument("--labels", nargs="*")
    ap.add_argument("--max-changed-print", type=int, default=300)
    ap.add_argument(
        "--highlight-deltas",
        default="795,115,1503,61,11",
        help="Comma-separated absolute delta values to highlight in groups",
    )
    ap.add_argument(
        "--write-pair-report",
        type=Path,
        help="If exactly two blobs, also write full pair report to this path",
    )
    ap.add_argument(
        "--classify-bcd",
        nargs=3,
        type=Path,
        metavar=("B", "C", "D"),
        help="Write classification using snapshots B C D paths",
    )
    ap.add_argument("--classify-out", type=Path, default=None)
    args = ap.parse_args(list(argv) if argv is not None else None)

    highlight = set()
    for part in args.highlight_deltas.split(","):
        part = part.strip()
        if part:
            highlight.add(abs(int(part)))

    if args.classify_bcd:
        b, c, d = (load_blob(p) for p in args.classify_bcd)
        rows = classify_bcd(b, c, d)
        out = args.classify_out or Path("B_C_D_classification.txt")
        write_classification(out, rows)
        print(f"Wrote {out}")
        return 0

    if len(args.blobs) < 2:
        print("ERROR: need ≥2 blobs (or use --classify-bcd)", file=sys.stderr)
        return 2

    labels = args.labels if args.labels and len(args.labels) == len(args.blobs) else [
        p.name for p in args.blobs
    ]
    loaded = [(lab, p, load_blob(p)) for lab, p in zip(labels, args.blobs)]

    print("# NANDInfo multi-view differential analysis")
    print("hypotheses\t4×u32 LE | 2×u64 LE | u32+u32+u64 LE | 16 raw bytes")
    print(f"highlight_deltas\t{sorted(highlight)}")
    print()

    for lab, path, data in loaded:
        print(f"## snapshot {lab}")
        print(f"path\t{path}")
        print(f"size\t{len(data)}")
        print(f"sha256\t{sha256(data)}")
        print(f"blocks\t{len(data) // REC_SIZE}")
        h = field_histograms_u32(data)
        for i, ctr in enumerate(h):
            print_hist(ctr, f"u32[{i}] histogram ({lab})")
        print()

    # consecutive pairs
    for i in range(len(loaded) - 1):
        la, _pa, da = loaded[i]
        lb, _pb, db = loaded[i + 1]
        result = compare_pair_bytes(la, da, lb, db)
        print(f"## pair {la} → {lb}")
        print(f"identical\t{result['identical']}")
        print(f"changed\t{len(result['changed'])}")
        print()
        print("### changed blocks")
        for e in result["changed"][: args.max_changed_print]:
            print_change(e)
            print()
        if len(result["changed"]) > args.max_changed_print:
            print(f"… truncated, total_changed={len(result['changed'])}")
        print()
        print_delta_groups(group_identical_deltas(result["changed"]), highlight=highlight)
        print()

        if args.write_pair_report and len(loaded) == 2 and i == 0:
            write_pair_report(
                args.write_pair_report, la, da, lb, db, highlight, args.max_changed_print
            )
            print(f"Wrote pair report\t{args.write_pair_report}")

    print("# END")
    return 0


if __name__ == "__main__":
    sys.exit(main())
