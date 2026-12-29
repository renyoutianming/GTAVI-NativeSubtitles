#!/usr/bin/env python3
"""Build the first repo's compact speech pack from approved Veyra SQLite packs."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sqlite3
import zlib


def compress(rows):
    return zlib.compress(json.dumps(rows, ensure_ascii=False, separators=(",", ":")).encode("utf-8"), 9)


def add_groups(dst, cat, src_path, columns, transform):
    src = sqlite3.connect(src_path.resolve().as_uri() + "?mode=ro", uri=True)
    if src.execute("PRAGMA quick_check").fetchone()[0] != "ok":
        raise ValueError(f"SQLite quick_check failed: {src_path}")
    query = "SELECT audio_id, %s FROM subtitle_cue ORDER BY audio_id, a, b" % ",".join(columns)
    current = None
    rows = []
    groups = cues = 0

    def flush():
        nonlocal groups, cues, rows, current
        if current is not None and rows:
            dst.execute("INSERT INTO cues(cat,audio_id,data) VALUES(?,?,?)",
                        (cat, current, compress([transform(row) for row in rows])))
            groups += 1
            cues += len(rows)
        rows = []

    for item in src.execute(query):
        if item[0] != current:
            flush()
            current = item[0]
        rows.append(item[1:])
    flush()
    src.close()
    return groups, cues


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--pack-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    temporary = args.output.with_name(args.output.name + ".tmp")
    if temporary.exists():
        temporary.unlink()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    base = sqlite3.connect(args.base.resolve().as_uri() + "?mode=ro", uri=True)
    dst = sqlite3.connect(temporary)
    dst.execute("PRAGMA journal_mode=OFF")
    dst.execute("PRAGMA synchronous=OFF")
    dst.execute("CREATE TABLE cues(cat TEXT,audio_id TEXT,data BLOB,PRIMARY KEY(cat,audio_id)) WITHOUT ROWID")
    dst.execute("CREATE TABLE radio_programs(station INTEGER,duration_ms INTEGER,addr INTEGER)")
    dst.execute("CREATE TABLE program_stem(stream INTEGER,sig INTEGER,addr INTEGER)")
    dst.execute("CREATE TABLE speech_addr(voice INTEGER,stream INTEGER,addr INTEGER,PRIMARY KEY(voice,stream)) WITHOUT ROWID")
    dst.execute("CREATE TABLE track_data(cat TEXT PRIMARY KEY,data BLOB)")
    dst.execute("CREATE TABLE meta(k TEXT PRIMARY KEY,v TEXT)")
    for table in ("radio_programs", "program_stem", "speech_addr", "track_data", "meta"):
        columns = [row[1] for row in base.execute(f"PRAGMA table_info({table})")]
        for row in base.execute(f"SELECT * FROM {table}"):
            dst.execute(f"INSERT INTO {table} VALUES({','.join('?' * len(columns))})", row)
    base.close()
    total = 0
    for resource, cat in (("npc", "speech_npc"), ("police_unified", "speech")):
        groups, cues = add_groups(dst, cat, args.pack_dir / f"subtitles.{resource}.zh-Hans.sqlite",
                                  ("a", "b", "src", "zh", "speaker"),
                                  lambda row: [row[0], row[1], row[3] or "", row[2] or ""])
        print(resource, groups, cues)
        total += cues
    groups, cues = add_groups(dst, "radio", args.pack_dir / "subtitles.radio.zh-Hans.sqlite",
                              ("a", "b", "src", "zh", "speaker"),
                              lambda row: [row[0], row[1], row[2] or "", row[3] or "", row[4] or ""])
    print("radio", groups, cues)
    total += cues
    groups, cues = add_groups(dst, "music", args.pack_dir / "subtitles.music.zh-Hans.sqlite",
                              ("a", "b", "src", "zh"),
                              lambda row: [row[0], row[1], row[2] or "", row[3] or ""])
    print("music", groups, cues)
    total += cues
    dst.execute("CREATE INDEX radio_programs_lookup ON radio_programs(station,duration_ms)")
    dst.execute("CREATE INDEX program_stem_lookup ON program_stem(stream,sig)")
    dst.commit()
    dst.execute("VACUUM")
    if dst.execute("PRAGMA quick_check").fetchone()[0] != "ok":
        raise ValueError("output quick_check failed")
    dst.close()
    os.replace(temporary, args.output)
    print("TOTAL", total, "bytes", args.output.stat().st_size)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
