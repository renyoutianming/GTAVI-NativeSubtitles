#!/usr/bin/env python3
"""Convert LocalizationPlus Schema-v1 SQLite packs into an NSR native text map."""

from __future__ import annotations

import argparse
import json
import math
import os
from pathlib import Path
import sqlite3
import struct
import subprocess
import sys

MAGIC = b"NSRMAP1\0"
VERSION = 1
HEADER = struct.Struct("<8sIIIIQ")
RECORD = struct.Struct("<IIIIqqB7x")
RESOURCES = {"radio": 1, "music": 2, "npc": 3, "police_unified": 4}


def fail(message: str) -> None:
    raise ValueError(message)


def git_commit(path: Path) -> str:
    try:
        result = subprocess.run(
            ["git", "-C", str(path), "rev-parse", "HEAD"],
            check=True,
            capture_output=True,
            text=True,
            encoding="ascii",
        )
        return result.stdout.strip()
    except (OSError, subprocess.SubprocessError, UnicodeError):
        return ""


def sqlite_files(folder: Path) -> list[Path]:
    files = sorted(folder.glob("subtitles.*.sqlite"))
    if not files:
        files = sorted(folder.glob("*.sqlite"))
    return files


def locale_folder(path: Path, locale: str) -> Path | None:
    """Finds the v1.5.0 nested locale directory (case-insensitive)."""
    if locale and "/" not in locale and "\\" not in locale and locale not in (".", ".."):
        candidate = path / locale
        if candidate.is_dir():
            return candidate
    try:
        folders = sorted(item for item in path.iterdir() if item.is_dir())
    except OSError:
        return None
    for folder in folders:
        if folder.name.casefold() == locale.casefold():
            return folder
    return None


def discover(path: Path, locale: str) -> list[Path]:
    if path.is_file():
        return [path]
    if not path.is_dir():
        fail(f"input does not exist: {path}")
    # v1.5.0 release layout: <input>/<locale>/{radio,music,npc,police_unified}.sqlite
    nested = locale_folder(path, locale)
    if nested is not None:
        files = sqlite_files(nested)
        if files:
            return files
    # Legacy flat layout: <input>/subtitles.<resource>.<locale>.sqlite
    files = sqlite_files(path)
    if files:
        return files
    # Last resort: look one level down (for example an extra wrapper folder).
    for folder in sorted(item for item in path.iterdir() if item.is_dir()):
        files = sqlite_files(folder)
        if files:
            return files
    fail(f"no subtitle SQLite files found in {path}")


def clean_text(value: object, field: str, allow_empty: bool = False) -> str:
    if not isinstance(value, str):
        fail(f"{field} is not text")
    if "\0" in value or (not allow_empty and not value.strip()):
        fail(f"{field} is empty or contains NUL")
    return value


def read_pack(path: Path, locale: str) -> tuple[list[tuple], dict]:
    connection = sqlite3.connect(path.resolve().as_uri() + "?mode=ro", uri=True)
    try:
        integrity = connection.execute("PRAGMA quick_check").fetchone()
        if not integrity or integrity[0] != "ok":
            fail(f"SQLite quick_check failed: {path}")
        metadata = dict(connection.execute("SELECT key,value FROM meta"))
        resource = metadata.get("resource_id", "")
        if resource not in RESOURCES:
            fail(f"unsupported resource_id {resource!r} in {path}")
        installed_locale = metadata.get("language", "")
        if installed_locale.casefold() != locale.casefold():
            fail(f"locale mismatch in {path}: {installed_locale!r}")
        rows = []
        query = "SELECT audio_id,a,b,src,zh FROM subtitle_cue WHERE src<>'' AND zh<>''"
        # cue_id is present in format 1; preserve it for diagnostics when available.
        columns = {row[1] for row in connection.execute("PRAGMA table_info(subtitle_cue)")}
        if "cue_id" in columns:
            query = "SELECT audio_id,a,b,src,zh,cue_id FROM subtitle_cue WHERE src<>'' AND zh<>''"
        for row in connection.execute(query):
            audio_id, start, end, source, target = row[:5]
            cue_id = row[5] if len(row) > 5 else ""
            audio_id = clean_text(audio_id, "audio_id")
            source = clean_text(source, "source_text")
            target = clean_text(target, "translation")
            cue_id = clean_text(cue_id, "cue_id", allow_empty=True)
            if isinstance(start, bool) or isinstance(end, bool):
                fail("boolean subtitle timestamp")
            start = float(start)
            end = float(end)
            if not math.isfinite(start) or not math.isfinite(end) or not 0 <= start < end:
                fail(f"invalid subtitle timing in {path}")
            rows.append((source, target, audio_id, cue_id,
                         round(start * 1000), round(end * 1000), RESOURCES[resource]))
        info = {
            "file": path.name,
            "resource_id": resource,
            "audio_revision": metadata.get("audio_revision", ""),
            "subtitle_revision": metadata.get("subtitle_revision", ""),
            "translated_cues": len(rows),
        }
        return rows, info
    finally:
        connection.close()


def build(input_path: Path, output: Path, locale: str, source_repository: str,
          source_commit: str) -> dict:
    records: list[tuple] = []
    resources = []
    seen_cue_ids: dict[str, str] = {}
    for pack in discover(input_path, locale):
        rows, info = read_pack(pack, locale)
        for row in rows:
            cue_id = row[3]
            if cue_id:
                previous = seen_cue_ids.setdefault(cue_id, info["resource_id"])
                if previous != info["resource_id"]:
                    fail(f"cue_id appears in multiple resources: {cue_id}")
        records.extend(rows)
        resources.append(info)
    if not records:
        fail("no translated source/target cue pairs found")
    records.sort(key=lambda row: (row[0], row[2], row[4], row[5], row[3], row[1]))
    metadata = {
        "format": "NSRMAP1",
        "locale": locale,
        "source_repository": source_repository,
        "source_commit": source_commit,
        "translation_license": "CC-BY-SA-4.0 for original community translations; game source text excluded",
        "resources": resources,
    }
    metadata_bytes = json.dumps(metadata, ensure_ascii=False, sort_keys=True,
                                separators=(",", ":")).encode("utf-8")
    if len(metadata_bytes) > 1024 * 1024:
        fail("metadata exceeds NSR limit")
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_name(output.name + ".tmp")
    try:
        with temporary.open("wb") as stream:
            stream.write(HEADER.pack(MAGIC, VERSION, len(records), len(metadata_bytes), 1, 0))
            stream.write(metadata_bytes)
            for source, target, audio_id, cue_id, start, end, resource in records:
                encoded = [value.encode("utf-8") for value in (source, target, audio_id, cue_id)]
                if len(encoded[0]) > 65536 or len(encoded[1]) > 131072:
                    fail("subtitle text exceeds NSR limit")
                if len(encoded[2]) > 512 or len(encoded[3]) > 512:
                    fail("subtitle identifier exceeds NSR limit")
                stream.write(RECORD.pack(*(len(value) for value in encoded), start, end, resource))
                for value in encoded:
                    stream.write(value)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, output)
    finally:
        if temporary.exists():
            temporary.unlink()
    sources: dict[str, set[str]] = {}
    for row in records:
        sources.setdefault(row[0], set()).add(row[1])
    return {
        "records": len(records),
        "resources": resources,
        "unique_source_texts": len(sources),
        "ambiguous_source_texts": sum(len(targets) > 1 for targets in sources.values()),
        "output_bytes": output.stat().st_size,
        "source_commit": source_commit,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True,
                        help="pack directory or one subtitles.<resource>.<locale>.sqlite")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--locale", default="zh-Hans")
    parser.add_argument("--source-repository",
                        default="https://github.com/liusihang/GTAVI-LocalizationPlus-Translations")
    parser.add_argument("--source-commit", default="")
    args = parser.parse_args()
    commit = args.source_commit or git_commit(args.input)
    try:
        result = build(args.input, args.output, args.locale, args.source_repository, commit)
    except (ValueError, OSError, sqlite3.Error) as exc:
        parser.exit(1, f"error: {exc}\n")
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
