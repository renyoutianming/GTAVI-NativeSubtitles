#!/usr/bin/env python3
"""Inspect a GTA VI PE image and optionally emit a verified-fields NSR profile."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import struct
import sys


def number(value: str) -> int:
    return int(value, 0)


def inspect(path: Path) -> dict:
    with path.open("rb") as stream:
        dos = stream.read(64)
        if len(dos) != 64 or dos[:2] != b"MZ":
            raise ValueError("not a DOS/PE executable")
        pe_offset = struct.unpack_from("<I", dos, 0x3C)[0]
        stream.seek(pe_offset)
        header = stream.read(24)
        if len(header) != 24 or header[:4] != b"PE\0\0":
            raise ValueError("PE header not found")
        machine, sections, timestamp, _, _, optional_size, _ = struct.unpack("<HHIIIHH", header[4:])
        optional = stream.read(optional_size)
        if len(optional) != optional_size or struct.unpack_from("<H", optional)[0] != 0x20B:
            raise ValueError("only PE32+ x64 images are supported")
        if machine != 0x8664:
            raise ValueError("image machine is not x64")
        image_size = struct.unpack_from("<I", optional, 56)[0]
        section_table = []
        for _ in range(sections):
            raw = stream.read(40)
            if len(raw) != 40:
                raise ValueError("truncated section table")
            name = raw[:8].rstrip(b"\0").decode("ascii", "replace")
            virtual_size, virtual_address, raw_size, raw_offset = struct.unpack_from("<IIII", raw, 8)
            section_table.append((name, virtual_address, virtual_size, raw_offset, raw_size))
    return {"timestamp": timestamp, "image_size": image_size, "sections": section_table}


def rva_offset(info: dict, rva: int) -> int:
    for _, address, virtual_size, raw_offset, raw_size in info["sections"]:
        if address <= rva < address + max(virtual_size, raw_size):
            offset = raw_offset + rva - address
            if rva - address >= raw_size:
                raise ValueError("RVA points into a zero-filled section tail")
            return offset
    if 0 <= rva < max((s[3] for s in info["sections"]), default=0):
        return rva  # PE headers are mapped directly.
    raise ValueError(f"RVA 0x{rva:x} is outside mapped sections")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--build", default="*")
    parser.add_argument("--kind", choices=("text_lookup", "subtitle_add"), default="text_lookup")
    parser.add_argument("--rva", type=number, help="text lookup function RVA, from disassembly")
    parser.add_argument("--arguments", type=int, choices=(1, 2, 3, 4), default=2)
    parser.add_argument("--encoding", choices=("utf8_ptr", "utf16_ptr"), default="utf8_ptr")
    parser.add_argument("--callers", help="comma-separated native subtitle caller return RVAs")
    parser.add_argument("--expected-bytes", type=int, choices=range(8, 33), default=16)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()
    try:
        info = inspect(args.image)
        result = {
            "file": str(args.image),
            "coff_timestamp": f"0x{info['timestamp']:08x}",
            "image_size": f"0x{info['image_size']:x}",
        }
        expected = None
        if args.rva is not None:
            if args.rva <= 0 or args.rva + args.expected_bytes > info["image_size"]:
                raise ValueError("hook RVA is outside the image")
            with args.image.open("rb") as stream:
                stream.seek(rva_offset(info, args.rva))
                expected = stream.read(args.expected_bytes)
            if len(expected) != args.expected_bytes:
                raise ValueError("cannot read function bytes")
            result["rva"] = f"0x{args.rva:x}"
            result["expected"] = expected.hex(" ")
        print(json.dumps(result, ensure_ascii=False, indent=2))
        if args.output:
            if args.output.exists() and not args.force:
                raise ValueError("output exists; choose another path or explicitly use --force")
            if args.rva is None or expected is None:
                raise ValueError("--output requires --rva")
            callers = [item.strip() for item in (args.callers or "").split(",") if item.strip()]
            parsed_callers = [number(item) for item in callers]
            if args.kind == "subtitle_add" and (args.arguments != 3 or args.encoding != "utf8_ptr"):
                raise ValueError("subtitle_add requires --arguments 3 --encoding utf8_ptr")
            if args.kind == "text_lookup" and not parsed_callers:
                raise ValueError("text_lookup profile output requires --callers return RVAs")
            if any(value <= 0 or value >= info["image_size"] for value in parsed_callers):
                raise ValueError("caller RVAs must be inside the image")
            args.output.parent.mkdir(parents=True, exist_ok=True)
            text = (
                "; Function identity and call sites must still be verified in disassembly.\n"
                "[identity]\n"
                f"build={args.build}\n"
                f"coff_timestamp=0x{info['timestamp']:08x}\n"
                f"image_size=0x{info['image_size']:x}\n\n"
                "[hook]\n"
                f"kind={args.kind}\n"
                f"rva=0x{args.rva:x}\n"
                f"expected={expected.hex(' ')}\n"
                f"arguments={args.arguments}\n"
                f"encoding={args.encoding}\n\n"
                "[callers]\n"
                f"rvas={', '.join(f'0x{value:x}' for value in parsed_callers)}\n"
            )
            args.output.write_text(text, encoding="utf-8", newline="\n")
            print(f"Wrote {args.output}")
    except (ValueError, OSError) as exc:
        parser.exit(1, f"error: {exc}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
