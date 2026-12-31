#!/usr/bin/env python3
"""Pack the audio caption worker into the zipapp shipped with the mod.

Some mod managers (6Mods / OpenSix) only copy data files from a release and
skip every Python source file.  That leaves GtaNativeSub without
tools/native_subtitles_worker.py and gamesub/, so the audio caption bridge
cannot start even though GtaNativeSub.asi itself was installed.

This script packs the same worker and probe modules into a Python zipapp
stored as worker_assets/worker_bundle.txt.  The bundled python.exe can run a
zipapp directly, regardless of its file extension, so the bridge falls back to
this bundle when the plain .py layout is incomplete.

Usage:
    python tools/build_worker_bundle.py --root <repo> --output <worker_bundle.txt>
"""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
import sys
import zipfile

# A fixed timestamp keeps the bundle byte-identical across runs and machines.
FIXED_DATE_TIME = (2026, 1, 1, 0, 0, 0)
ENTRY_POINT = (
    '"""Zipapp entry point for the GtaNativeSub audio caption worker."""\n'
    "\n"
    "from native_subtitles_worker import main\n"
    "\n"
    "if __name__ == \"__main__\":\n"
    "    raise SystemExit(main())\n"
)
REQUIRED_ENTRIES = frozenset({
    "__main__.py",
    "native_subtitles_worker.py",
    "gamesub/__init__.py",
    "gamesub/probe_catalog.py",
    "gamesub/probe_music.py",
    "gamesub/probe_speech.py",
    "gamesub/probe_state.py",
})


def collect_entries(root: Path) -> list[tuple[str, bytes]]:
    """Returns the zip entries in a deterministic order."""
    worker = root / "tools" / "native_subtitles_worker.py"
    gamesub = root / "gamesub"
    if not worker.is_file():
        raise ValueError(f"missing worker source: {worker}")
    modules = sorted(path for path in gamesub.glob("*.py") if path.is_file())
    if not modules:
        raise ValueError(f"no probe modules found in: {gamesub}")
    entries: list[tuple[str, bytes]] = [
        ("__main__.py", ENTRY_POINT.encode("utf-8")),
        ("native_subtitles_worker.py", worker.read_bytes()),
    ]
    for module in modules:
        entries.append((f"gamesub/{module.name}", module.read_bytes()))
    return entries


def verify_bundle(path: Path, root: Path) -> tuple[int, int, str]:
    """Checks the written bundle; returns (bytes, entries, sha256)."""
    with zipfile.ZipFile(path) as archive:
        bad = archive.testzip()
        if bad:
            raise ValueError(f"corrupt worker bundle entry: {bad}")
        names = archive.namelist()
        if len(names) != len(set(names)):
            raise ValueError("worker bundle contains duplicate entries")
        missing = REQUIRED_ENTRIES.difference(names)
        if missing:
            raise ValueError("worker bundle is missing: " + ", ".join(sorted(missing)))
        for name in names:
            parts = Path(name).parts
            if name.startswith("/") or "\\" in name or ".." in parts:
                raise ValueError(f"unsafe worker bundle entry: {name}")
            if name.endswith(".pyc") or "__pycache__" in parts:
                raise ValueError(f"compiled Python leaked into the bundle: {name}")
        if archive.read("__main__.py") != ENTRY_POINT.encode("utf-8"):
            raise ValueError("worker bundle has an unexpected entry point")
        source_worker = root / "tools" / "native_subtitles_worker.py"
        if archive.read("native_subtitles_worker.py") != source_worker.read_bytes():
            raise ValueError("worker bundle does not match the worker source")
        for module in sorted((root / "gamesub").glob("*.py")):
            if archive.read(f"gamesub/{module.name}") != module.read_bytes():
                raise ValueError(f"worker bundle does not match {module.name}")
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    return path.stat().st_size, len(names), digest


def build(root: Path, output: Path) -> tuple[int, int, str]:
    entries = collect_entries(root)
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_name(output.name + ".tmp")
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED,
                             compresslevel=9) as archive:
            for name, data in entries:
                info = zipfile.ZipInfo(name, date_time=FIXED_DATE_TIME)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o644 << 16
                archive.writestr(info, data,
                                 compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        temporary.replace(output)
    finally:
        try:
            temporary.unlink()
        except FileNotFoundError:
            pass
    return verify_bundle(output, root)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.root.resolve()
    output = args.output.resolve()
    try:
        size, count, digest = build(root, output)
    except (OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"WORKER_BUNDLE_FAILED|{exc}", file=sys.stderr)
        return 1
    print(f"WORKER_BUNDLE_OK|{output}|{size}|entries={count}|sha256={digest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
