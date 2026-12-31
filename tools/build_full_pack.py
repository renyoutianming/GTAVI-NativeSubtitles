#!/usr/bin/env python3
"""Build the compact audio caption pack for a LocalizationPlus language.

Two input layouts are accepted:

* upstream release layout: ``<pack-dir>/<locale>/{radio,music,npc,police_unified}.sqlite``
* legacy flat layout:      ``<pack-dir>/subtitles.<resource>.<locale>.sqlite``

``--base`` supplies the language-independent metadata tables
(``radio_programs``, ``program_stem``, ``speech_addr``, ``track_data``,
``meta``).  Every cue comes from the selected locale's pack; a missing
resource (for example ``music`` for ko / pt-BR) is skipped, and untranslated
cues (empty translation) are omitted so cue counts match the language
completion figures in ``installer/languages.json``.

The output schema is unchanged from previous releases and is read directly by
``gamesub`` / ``native_subtitles_worker.py``.  An extra ``locale`` row is
written to ``meta`` so the language manager can identify a pack; existing
readers ignore unknown meta rows.
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sqlite3
import time
import zlib

DEFAULT_LOCALE = "zh-Hans"
# (resource id in the upstream pack, category used by the cue table)
RESOURCES = (
    ("npc", "speech_npc"),
    ("police_unified", "speech"),
    ("radio", "radio"),
    ("music", "music"),
)
BASE_TABLES = ("radio_programs", "program_stem", "speech_addr", "track_data", "meta")


def compress(rows):
    return zlib.compress(json.dumps(rows, ensure_ascii=False, separators=(",", ":")).encode("utf-8"), 9)


def find_resource(pack_dir: Path, locale: str, resource: str) -> Path | None:
    """Finds one resource in the upstream or legacy flat pack layout."""
    candidates = (
        pack_dir / locale / f"{resource}.sqlite",
        pack_dir / f"subtitles.{resource}.{locale}.sqlite",
        pack_dir / f"{resource}.sqlite",
        pack_dir / locale / f"subtitles.{resource}.{locale}.sqlite",
    )
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def _validate_source(source: sqlite3.Connection, path: Path, locale: str, resource: str) -> dict:
    try:
        meta = dict(source.execute("SELECT key,value FROM meta"))
    except sqlite3.Error:
        meta = {}
    language = str(meta.get("language") or "")
    if language and language.casefold() != locale.casefold():
        raise ValueError(f"locale mismatch in {path}: {language!r} != {locale!r}")
    resource_id = str(meta.get("resource_id") or "")
    if resource_id and resource_id != resource:
        raise ValueError(f"resource mismatch in {path}: {resource_id!r} != {resource!r}")
    return meta


def add_groups(dst, cat, src_path, columns, transform, locale, resource, log):
    source = sqlite3.connect(src_path.resolve().as_uri() + "?mode=ro", uri=True)
    try:
        if source.execute("PRAGMA quick_check").fetchone()[0] != "ok":
            raise ValueError(f"SQLite quick_check failed: {src_path}")
        _validate_source(source, src_path, locale, resource)
        query = "SELECT audio_id, %s FROM subtitle_cue ORDER BY audio_id, a, b" % ",".join(columns)
        current = None
        rows = []
        groups = cues = skipped = 0

        def flush():
            nonlocal groups, cues, rows, current
            if current is not None and rows:
                dst.execute("INSERT INTO cues(cat,audio_id,data) VALUES(?,?,?)",
                            (cat, current, compress([transform(row) for row in rows])))
                groups += 1
                cues += len(rows)
            rows = []

        for item in source.execute(query):
            payload = item[1:]
            # Translation is the fourth selected column for every resource
            # (a, b, src, zh, ...).  Upstream packs keep untranslated cues with
            # an empty translation; they must not enter the audio pack.
            if not str(payload[3] or "").strip():
                skipped += 1
                continue
            if item[0] != current:
                flush()
                current = item[0]
            rows.append(payload)
        flush()
        return groups, cues, skipped
    finally:
        source.close()


def copy_base_tables(base: sqlite3.Connection, dst: sqlite3.Connection) -> None:
    for table in BASE_TABLES:
        columns = [row[1] for row in base.execute(f"PRAGMA table_info({table})")]
        if not columns:
            raise ValueError(f"base pack is missing table: {table}")
        for row in base.execute(f"SELECT * FROM {table}"):
            dst.execute(f"INSERT INTO {table} VALUES({','.join('?' * len(columns))})", row)


def build(base_path: Path, pack_dir: Path, output: Path, locale: str = DEFAULT_LOCALE, log=None) -> dict:
    """Builds one audio caption pack and returns build statistics."""
    if log is None:
        log = print
    locale = (locale or "").strip()
    if not locale:
        raise ValueError("locale must not be empty")
    if "/" in locale or "\\" in locale or locale in (".", ".."):
        raise ValueError(f"unsafe locale tag: {locale!r}")
    base_path = Path(base_path).resolve()
    pack_dir = Path(pack_dir).resolve()
    output = Path(output)
    if not base_path.is_file():
        raise ValueError(f"base pack does not exist: {base_path}")
    if not pack_dir.is_dir():
        raise ValueError(f"pack directory does not exist: {pack_dir}")

    started = time.time()
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_name(output.name + f".tmp-{os.getpid()}")
    if temporary.exists():
        temporary.unlink()
    base = sqlite3.connect(base_path.as_uri() + "?mode=ro", uri=True)
    dst = sqlite3.connect(temporary)
    try:
        if base.execute("PRAGMA quick_check").fetchone()[0] != "ok":
            raise ValueError(f"base pack quick_check failed: {base_path}")
        dst.execute("PRAGMA journal_mode=OFF")
        dst.execute("PRAGMA synchronous=OFF")
        dst.execute("CREATE TABLE cues(cat TEXT,audio_id TEXT,data BLOB,PRIMARY KEY(cat,audio_id)) WITHOUT ROWID")
        dst.execute("CREATE TABLE radio_programs(station INTEGER,duration_ms INTEGER,addr INTEGER)")
        dst.execute("CREATE TABLE program_stem(stream INTEGER,sig INTEGER,addr INTEGER)")
        dst.execute("CREATE TABLE speech_addr(voice INTEGER,stream INTEGER,addr INTEGER,PRIMARY KEY(voice,stream)) WITHOUT ROWID")
        dst.execute("CREATE TABLE track_data(cat TEXT PRIMARY KEY,data BLOB)")
        dst.execute("CREATE TABLE meta(k TEXT PRIMARY KEY,v TEXT)")
        copy_base_tables(base, dst)

        stats = []
        missing = []
        total_cues = 0
        for resource, cat in RESOURCES:
            path = find_resource(pack_dir, locale, resource)
            if path is None:
                missing.append(resource)
                log(f"{resource} skipped (no {resource}.sqlite for {locale})")
                continue
            if resource in ("npc", "police_unified"):
                columns = ("a", "b", "src", "zh", "speaker")
                transform = lambda row: [row[0], row[1], row[3] or "", row[2] or ""]
            elif resource == "radio":
                columns = ("a", "b", "src", "zh", "speaker")
                transform = lambda row: [row[0], row[1], row[2] or "", row[3] or "", row[4] or ""]
            else:  # music
                columns = ("a", "b", "src", "zh")
                transform = lambda row: [row[0], row[1], row[2] or "", row[3] or ""]
            groups, cues, skipped = add_groups(
                dst, cat, path, columns, transform, locale, resource, log)
            stats.append({
                "resource": resource,
                "category": cat,
                "file": path.name,
                "groups": groups,
                "cues": cues,
                "skipped_untranslated": skipped,
            })
            total_cues += cues
            log(f"{resource} groups={groups} cues={cues} skipped_untranslated={skipped}")
        if total_cues == 0:
            raise ValueError(f"no translated cues found for {locale} in {pack_dir}")
        dst.execute("INSERT OR REPLACE INTO meta(k,v) VALUES('locale',?)", (locale,))
        dst.execute("INSERT OR REPLACE INTO meta(k,v) VALUES('cues_total',?)", (str(total_cues),))
        dst.execute("CREATE INDEX radio_programs_lookup ON radio_programs(station,duration_ms)")
        dst.execute("CREATE INDEX program_stem_lookup ON program_stem(stream,sig)")
        dst.commit()
        dst.execute("VACUUM")
        if dst.execute("PRAGMA quick_check").fetchone()[0] != "ok":
            raise ValueError("output quick_check failed")
        dst.close()
        dst = None
        base.close()
        base = None
        os.replace(temporary, output)
    except BaseException:
        if dst is not None:
            dst.close()
        if base is not None:
            base.close()
        if temporary.exists():
            try:
                temporary.unlink()
            except OSError:
                pass
        raise
    return {
        "locale": locale,
        "base": str(base_path),
        "output": str(output),
        "bytes": output.stat().st_size,
        "total_cues": total_cues,
        "resources": stats,
        "missing_resources": missing,
        "elapsed": round(time.time() - started, 2),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--pack-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--locale", default=DEFAULT_LOCALE,
                        help="locale tag, e.g. zh-Hans / zh-Hant / ko / pt-BR / ru")
    args = parser.parse_args()
    try:
        result = build(args.base, args.pack_dir, args.output, args.locale)
    except (ValueError, OSError, sqlite3.Error) as exc:
        parser.exit(1, f"error: {exc}\n")
    print(f"TOTAL {result['total_cues']} bytes {result['bytes']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
