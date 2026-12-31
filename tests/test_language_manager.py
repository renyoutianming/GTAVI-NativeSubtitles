#!/usr/bin/env python3
"""Tests for the multi-language pack builder and language manager tool.

Run with the bundled runtime:
    runtime\\python.exe tests\\test_language_manager.py

The fast tests use small synthetic packs.  The last test uses a real official
v1.5.0 ko pack when it is present on this machine and skips otherwise.
"""

from __future__ import annotations

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import importlib.util
import json
import os
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys
import tempfile
import threading
import unittest
import zipfile

REPO = Path(__file__).resolve().parents[1]
TOOLS = REPO / "tools"
INSTALL_TOOL = TOOLS / "install_language.py"
BUILD_PACK_TOOL = TOOLS / "build_full_pack.py"
REPO_CATALOG = REPO / "installer" / "languages.json"
REPO_ACTIVE_PACK = REPO / "worker_assets" / "gtasub_subs.pack.sqlite"
REPO_ZH_NSR = REPO / "data" / "zh-Hans.nsr"

SPEC = importlib.util.spec_from_file_location("build_translation_map", TOOLS / "build_translation_map.py")
BUILD_MAP = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BUILD_MAP)
SPEC = importlib.util.spec_from_file_location("build_full_pack", BUILD_PACK_TOOL)
BUILD_PACK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BUILD_PACK)


# ------------------------------------------------------------------ fixtures

def cue(audio_id, a, b, src, zh, speaker=""):
    return {"audio_id": audio_id, "a": a, "b": b, "src": src, "zh": zh, "speaker": speaker}


def zh_resources():
    """Small zh-Hans fixture: 4 usable NSR rows, 5 audio cues.

    music_2 has a translation but no source, so it is present in the audio
    pack but excluded from the NSR (the same 52-row situation as the real
    official music pack).  Untranslated rows are excluded from both.
    """
    return {
        "radio": [
            cue("radio_1", 1.0, 2.0, "Good evening.", "晚上好。", "电台"),
            cue("radio_1", 3.0, 4.0, "Untranslated line.", "", ""),
        ],
        "music": [
            cue("music_1", 1.5, 2.5, "La la", "啦啦", ""),
            cue("music_2", 3.0, 4.0, "", "纯音乐", ""),
        ],
        "npc": [
            cue("npc_1", 1.0, 2.0, "Hey.", "嘿。", ""),
            cue("npc_1", 2.5, 3.0, "Untranslated line.", "", ""),
        ],
        "police_unified": [
            cue("police_1", 1.0, 2.0, "Suspect is armed.", "嫌犯持有武器。", ""),
        ],
    }


def ko_resources():
    """Small ko fixture: no music, one untranslated NPC row."""
    return {
        "radio": [cue("radio_k", 1.0, 2.0, "Hello.", "안녕하세요.", "电台")],
        "npc": [
            cue("npc_k", 1.0, 2.0, "Hi.", "안녕.", ""),
            cue("npc_k", 2.5, 3.0, "Untranslated line.", "", ""),
        ],
        "police_unified": [cue("police_k", 1.0, 2.0, "Dispatch.", "지령.", "")],
    }


def hant_resources():
    return {
        "radio": [cue("radio_h", 1.0, 2.0, "Good evening.", "晚安。", "電台")],
        "npc": [cue("npc_h", 1.0, 2.0, "Hi.", "嗨。", "")],
        "police_unified": [cue("police_h", 1.0, 2.0, "Dispatch.", "調度。", "")],
    }


def write_resource(path: Path, locale: str, resource: str, rows) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(path)
    try:
        db.execute("CREATE TABLE meta(key TEXT PRIMARY KEY,value TEXT)")
        db.execute("CREATE TABLE subtitle_cue(audio_id TEXT,a REAL,b REAL,src TEXT,zh TEXT,"
                   "speaker TEXT,cue_id TEXT,source_rev INTEGER)")
        db.executemany("INSERT INTO meta VALUES(?,?)", [
            ("resource_id", resource), ("language", locale),
            ("audio_revision", "audio-" + resource), ("subtitle_revision", "test-v1"),
        ])
        for index, row in enumerate(rows):
            audio_id = row["audio_id"]
            db.execute("INSERT INTO subtitle_cue VALUES(?,?,?,?,?,?,?,?)", (
                audio_id, row["a"], row["b"], row["src"], row["zh"], row["speaker"],
                f"{audio_id}_cue_{index}", 1))
        db.commit()
    finally:
        db.close()


def make_flat_dir(base: Path, locale: str, resources) -> Path:
    base.mkdir(parents=True, exist_ok=True)
    for resource, rows in resources.items():
        write_resource(base / f"subtitles.{resource}.{locale}.sqlite", locale, resource, rows)
    return base


def make_locale_dir(base: Path, locale: str, resources) -> Path:
    locale_dir = base / locale
    for resource, rows in resources.items():
        write_resource(locale_dir / f"{resource}.sqlite", locale, resource, rows)
    (locale_dir / "pack.json").write_text(
        json.dumps({"schema_version": 1, "locale": locale, "pack_tier": "approved"}, ensure_ascii=False),
        encoding="utf-8")
    return base


def zip_directory(source: Path, zip_path: Path, prefix: str = "") -> Path:
    zip_path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(source.rglob("*")):
            if path.is_file():
                relative = path.relative_to(source).as_posix()
                archive.write(path, (prefix + "/" + relative) if prefix else relative)
    return zip_path


def make_base_pack(path: Path, locale_meta: str = "") -> Path:
    """Tiny stand-in for the language-independent base pack."""
    path.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(path)
    try:
        db.execute("CREATE TABLE cues(cat TEXT,audio_id TEXT,data BLOB,PRIMARY KEY(cat,audio_id)) WITHOUT ROWID")
        db.execute("CREATE TABLE radio_programs(station INTEGER,duration_ms INTEGER,addr INTEGER)")
        db.execute("CREATE TABLE program_stem(stream INTEGER,sig INTEGER,addr INTEGER)")
        db.execute("CREATE TABLE speech_addr(voice INTEGER,stream INTEGER,addr INTEGER,PRIMARY KEY(voice,stream)) WITHOUT ROWID")
        db.execute("CREATE TABLE track_data(cat TEXT PRIMARY KEY,data BLOB)")
        db.execute("CREATE TABLE meta(k TEXT PRIMARY KEY,v TEXT)")
        db.execute("INSERT INTO cues VALUES('radio','base_dummy',?)", (b"dummy",))
        db.execute("INSERT INTO radio_programs VALUES(1,60000,4096)")
        db.execute("INSERT INTO program_stem VALUES(2,3,4096)")
        db.execute("INSERT INTO speech_addr VALUES(4,5,4096)")
        db.execute("INSERT INTO track_data VALUES('music',?)", (b'{"title":"Fixture track"}',))
        db.execute("INSERT INTO meta VALUES('format','gtasub-subs-pack-v1')")
        if locale_meta:
            db.execute("INSERT INTO meta VALUES('locale',?)", (locale_meta,))
        db.commit()
    finally:
        db.close()
    return path


def config_text(locale: str = "zh-Hans", with_settings_keys: bool = True, newline: str = "\r\n",
                bom: bool = False) -> bytes:
    lines = [
        "; fixture config",
        "; keep this comment",
        "[settings]",
        "enabled=1",
    ]
    if with_settings_keys:
        lines += [f"locale={locale}", f"database=data\\{locale}.nsr"]
    lines += [
        "custom_key=keep-me",
        "; trailing comment",
        "",
        "[update]",
        "proxy=",
    ]
    text = newline.join(lines) + newline
    return (b"\xef\xbb\xbf" if bom else b"") + text.encode("utf-8")


def make_root(temp: Path, *, config: bytes | None = None) -> Path:
    root = temp / "GtaNativeSub"
    (root / "data").mkdir(parents=True, exist_ok=True)
    (root / "worker_assets").mkdir(parents=True, exist_ok=True)
    (root / "config.ini").write_bytes(config if config is not None else config_text())
    make_base_pack(root / "worker_assets" / "gtasub_subs.pack.sqlite")
    flat = make_flat_dir(temp / "zh-flat", "zh-Hans", zh_resources())
    BUILD_MAP.build(flat, root / "data" / "zh-Hans.nsr", "zh-Hans", "fixture", "fixture-commit")
    return root


def make_catalog(path: Path, entries, source_commit: str = "test-commit") -> Path:
    locales = []
    for entry in entries:
        locale = entry["locale"]
        locales.append({
            "locale": locale,
            "native_name": entry.get("native_name", locale),
            "english_name": entry.get("english_name", locale),
            "completion": entry.get("completion", 100.0),
            "approved": entry.get("approved", 100),
            "total": entry.get("total", 100),
            "music_available": entry.get("music_available", True),
            "available": True,
            "pack": {
                "filename": entry.get("filename", f"pack.{locale}.zip"),
                "url": entry.get("url", ""),
                "sha256": entry.get("sha256", ""),
                "bytes": entry.get("bytes", 0),
            },
        })
    path.write_text(json.dumps({
        "schema": 1,
        "upstream_release": "vtest",
        "upstream_source_commit": source_commit,
        "locales": locales,
    }, ensure_ascii=False, indent=2), encoding="utf-8")
    return path


def sha256(path: Path) -> str:
    import hashlib
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 256), b""):
            digest.update(chunk)
    return digest.hexdigest()


def run_tool(arguments, timeout: float = 900.0):
    env = os.environ.copy()
    for name in ("HTTP_PROXY", "HTTPS_PROXY", "ALL_PROXY", "http_proxy", "https_proxy", "all_proxy",
                 "NSR_LANGUAGES_JSON"):
        env.pop(name, None)
    env["NO_PROXY"] = "127.0.0.1,localhost"
    env["no_proxy"] = "127.0.0.1,localhost"
    return subprocess.run(
        [sys.executable, "-X", "utf8", str(INSTALL_TOOL), *arguments],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
        env=env, timeout=timeout)


def last_json(proc) -> dict:
    lines = [line for line in proc.stdout.splitlines() if line.strip()]
    if not lines:
        raise AssertionError(f"no JSON output\nstdout={proc.stdout!r}\nstderr={proc.stderr!r}")
    try:
        return json.loads(lines[-1])
    except ValueError as exc:
        raise AssertionError(f"last stdout line is not JSON: {lines[-1]!r}\nstderr={proc.stderr!r}") from exc


def read_nsr(path: Path) -> tuple[int, dict]:
    raw = path.read_bytes()
    import struct
    magic, version, count, meta_size, flags, reserved = struct.unpack_from("<8sIIIIQ", raw)
    if magic != b"NSRMAP1\0":
        raise AssertionError(f"bad NSR magic: {magic!r}")
    return count, json.loads(raw[32:32 + meta_size].decode("utf-8"))


def cue_counts(path: Path) -> tuple[dict, dict]:
    """Decompresses a fixture pack; returns (cues per category, groups per category)."""
    import zlib
    cues: dict[str, int] = {}
    groups: dict[str, int] = {}
    db = sqlite3.connect(path)
    try:
        for cat, _audio_id, data in db.execute("SELECT cat,audio_id,data FROM cues"):
            rows = json.loads(zlib.decompress(data).decode("utf-8"))
            groups[cat] = groups.get(cat, 0) + 1
            cues[cat] = cues.get(cat, 0) + len(rows)
    finally:
        db.close()
    return cues, groups


def table_counts(path: Path) -> dict:
    db = sqlite3.connect(path)
    try:
        return {table: db.execute(f"SELECT count(*) FROM {table}").fetchone()[0]
                for table in ("radio_programs", "program_stem", "speech_addr", "track_data")}
    finally:
        db.close()


def find_official_pack(locale: str) -> Path | None:
    name = f"pack.{locale}.zip"
    bases = []
    env_dir = os.environ.get("NSR_UPSTREAM_RELEASE")
    if env_dir:
        bases.append(Path(env_dir))
    bases += [
        REPO / ".temp" / "upstream-release",
        REPO.parent.parent / "GTAVI-NativeSubtitles-repo" / ".temp" / "upstream-release",
        REPO.parent / "GTAVI-NativeSubtitles-repo" / ".temp" / "upstream-release",
        Path.home() / "Downloads" / "GTAVI-NativeSubtitles-repo" / ".temp" / "upstream-release",
    ]
    for base in bases:
        candidate = base / name
        if candidate.is_file():
            return candidate
    return None


# --------------------------------------------------------------------- tests

class BuildFullPackTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.temp = Path(self._tmp.name)

    def test_legacy_flat_layout_default_locale(self):
        base = make_base_pack(self.temp / "base.sqlite")
        flat = make_flat_dir(self.temp / "flat", "zh-Hans", zh_resources())
        output = self.temp / "out.pack.sqlite"
        result = BUILD_PACK.build(base, flat, output, "zh-Hans")
        self.assertEqual(result["total_cues"], 5)
        self.assertEqual(result["missing_resources"], [])
        self.assertEqual(table_counts(output),
                         {"radio_programs": 1, "program_stem": 1, "speech_addr": 1, "track_data": 1})
        cues, groups = cue_counts(output)
        self.assertEqual(cues, {"radio": 1, "music": 2, "speech_npc": 1, "speech": 1})
        self.assertEqual(groups["radio"], 1)
        db = sqlite3.connect(output)
        try:
            self.assertEqual(db.execute("PRAGMA quick_check").fetchone()[0], "ok")
            meta = dict(db.execute("SELECT k,v FROM meta"))
            self.assertEqual(meta["format"], "gtasub-subs-pack-v1")
            self.assertEqual(meta["locale"], "zh-Hans")
            self.assertEqual(meta["cues_total"], "5")
            self.assertEqual(db.execute("SELECT count(*) FROM cues WHERE audio_id='base_dummy'").fetchone()[0], 0)
            row = db.execute("SELECT data FROM cues WHERE cat='radio' AND audio_id='radio_1'").fetchone()[0]
            import zlib
            self.assertEqual(json.loads(zlib.decompress(row).decode("utf-8")),
                             [[1.0, 2.0, "Good evening.", "晚上好。", "电台"]])
        finally:
            db.close()

        # update_checker still invokes the builder without --locale.
        cli_output = self.temp / "cli.pack.sqlite"
        proc = subprocess.run(
            [sys.executable, "-X", "utf8", str(BUILD_PACK_TOOL), "--base", str(base),
             "--pack-dir", str(flat), "--output", str(cli_output)],
            capture_output=True, text=True, encoding="utf-8", errors="replace")
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertIn("TOTAL 5 bytes", proc.stdout)
        self.assertTrue(cli_output.is_file())

    def test_upstream_locale_dir_missing_music(self):
        base = make_base_pack(self.temp / "base.sqlite")
        upstream = make_locale_dir(self.temp / "upstream", "ko", ko_resources())
        output = self.temp / "ko.pack.sqlite"
        result = BUILD_PACK.build(base, upstream, output, "ko")
        self.assertEqual(result["missing_resources"], ["music"])
        self.assertEqual(result["total_cues"], 3)
        cues, _ = cue_counts(output)
        self.assertEqual(cues, {"radio": 1, "speech_npc": 1, "speech": 1})
        db = sqlite3.connect(output)
        try:
            self.assertEqual(dict(db.execute("SELECT k,v FROM meta"))["locale"], "ko")
            self.assertEqual(dict(db.execute("SELECT k,v FROM meta"))["cues_total"], "3")
            self.assertEqual(db.execute("SELECT count(*) FROM cues WHERE cat='music'").fetchone()[0], 0)
        finally:
            db.close()

    def test_locale_mismatch_is_rejected(self):
        base = make_base_pack(self.temp / "base.sqlite")
        # The resource files sit under the requested locale directory but their
        # meta.language says ko: the builder must refuse to mix languages.
        locale_dir = self.temp / "upstream" / "zh-Hant"
        for resource, rows in ko_resources().items():
            write_resource(locale_dir / f"{resource}.sqlite", "ko", resource, rows)
        with self.assertRaisesRegex(ValueError, "locale mismatch"):
            BUILD_PACK.build(base, self.temp / "upstream", self.temp / "bad.pack.sqlite", "zh-Hant")


class InstallLanguageTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.temp = Path(self._tmp.name)

    def test_install_upstream_dir_activate_status_and_switch_back(self):
        root = make_root(self.temp)
        original_active = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        # A stale pack for the current language must not survive a switch: the
        # pack actually in use is preserved under its locale.
        packs_dir = root / "worker_assets" / "packs"
        packs_dir.mkdir(parents=True, exist_ok=True)
        (packs_dir / "gtasub_subs.zh-Hans.pack.sqlite").write_bytes(b"stale-pack")
        upstream = make_locale_dir(self.temp / "upstream", "ko", ko_resources())
        catalog = make_catalog(self.temp / "catalog.json", [
            {"locale": "zh-Hans", "filename": "pack.zh-Hans.zip"},
            {"locale": "ko", "filename": "pack.ko.zip", "music_available": False},
        ], source_commit="commit-xyz")

        proc = run_tool(["--root", str(root), "--locale", "ko", "--pack", str(upstream),
                         "--catalog", str(catalog), "--activate", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        data = last_json(proc)
        self.assertTrue(data["ok"])
        self.assertTrue(data["built"])
        self.assertTrue(data["activated"])
        self.assertEqual(data["current"], "ko")
        self.assertEqual(data["nsr"]["records"], 3)
        self.assertEqual(data["nsr"]["source_commit"], "commit-xyz")
        self.assertEqual(data["pack"]["cues"], 3)
        self.assertEqual(data["pack"]["missing_resources"], ["music"])
        self.assertEqual(data["installed"], ["zh-Hans", "ko"])
        self.assertEqual(data["audio_packs"], ["zh-Hans", "ko"])

        self.assertEqual(read_nsr(root / "data" / "ko.nsr")[0], 3)
        meta = read_nsr(root / "data" / "ko.nsr")[1]
        self.assertEqual(meta["locale"], "ko")
        self.assertEqual(meta["source_commit"], "commit-xyz")
        cues, _ = cue_counts(root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite")
        self.assertEqual(cues, {"radio": 1, "speech_npc": 1, "speech": 1})

        # The previously active zh-Hans pack is preserved, and ko is active.
        preserved = root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite"
        self.assertTrue(preserved.is_file())
        self.assertEqual(sha256(preserved), original_active)
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"),
                         sha256(root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite"))

        # config.ini keeps comments, unknown keys and CRLF.
        raw = (root / "config.ini").read_bytes()
        self.assertNotIn(b"\xef\xbb\xbf", raw)
        text = raw.decode("utf-8")
        self.assertIn("; fixture config\r\n", text)
        self.assertIn("custom_key=keep-me\r\n", text)
        self.assertIn("locale=ko\r\n", text)
        self.assertIn("database=data\\ko.nsr\r\n", text)
        self.assertIn("[update]\r\nproxy=\r\n", text)
        self.assertNotIn("\n", text.replace("\r\n", ""))

        status = last_json(run_tool(["--root", str(root), "--catalog", str(catalog), "--status"]))
        self.assertTrue(status["ok"])
        self.assertEqual(status["current"], "ko")
        self.assertEqual(status["installed"], ["zh-Hans", "ko"])
        self.assertEqual(status["audio_packs"], ["zh-Hans", "ko"])
        self.assertTrue(status["active_pack"])
        self.assertEqual(status["active_pack_locale"], "ko")
        self.assertEqual(status["languages"][1]["installed"], True)

        # Activating zh-Hans needs no rebuild and restores the original pack.
        proc = run_tool(["--root", str(root), "--locale", "zh-Hans", "--catalog", str(catalog),
                         "--activate-only", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        restored = last_json(proc)
        self.assertTrue(restored["activated"])
        self.assertFalse(restored["built"])
        self.assertEqual(restored["current"], "zh-Hans")
        self.assertEqual(restored["previous_locale"], "ko")
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), original_active)
        text = (root / "config.ini").read_bytes().decode("utf-8")
        self.assertIn("locale=zh-Hans\r\n", text)
        self.assertIn("database=data\\zh-Hans.nsr\r\n", text)
        self.assertTrue((root / "data" / "ko.nsr").is_file())

        # A second install without --force reuses what is already installed.
        # (An explicit --pack is an import and rebuilds; omit it here.)
        proc = run_tool(["--root", str(root), "--locale", "ko", "--catalog", str(catalog), "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        again = last_json(proc)
        self.assertFalse(again["built"])
        self.assertFalse(again["activated"])
        self.assertEqual(again["current"], "zh-Hans")

    def test_zip_import_inserts_missing_config_keys_and_preserves_unknown_active(self):
        root = make_root(self.temp, config=config_text(with_settings_keys=False, bom=True))
        original_active = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        flat = make_flat_dir(self.temp / "flat-hant", "zh-Hant", hant_resources())
        (flat / "pack.json").write_text(json.dumps({"locale": "zh-Hant"}), encoding="utf-8")
        zip_path = zip_directory(flat, self.temp / "pack.zh-Hant.zip")
        catalog = make_catalog(self.temp / "catalog.json", [
            {"locale": "zh-Hans", "filename": "pack.zh-Hans.zip"},
            {"locale": "zh-Hant", "filename": "pack.zh-Hant.zip"},
        ], source_commit="hant-commit")

        proc = run_tool(["--root", str(root), "--locale", "zh-Hant", "--pack", str(zip_path),
                         "--catalog", str(catalog), "--activate", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        data = last_json(proc)
        self.assertTrue(data["ok"])
        self.assertTrue(data["built"])
        self.assertEqual(data["current"], "zh-Hant")
        self.assertEqual(data["nsr"]["records"], 3)
        self.assertEqual(data["pack"]["cues"], 3)
        self.assertEqual(data["nsr"]["source_commit"], "hant-commit")

        # No locale was known before: the old active pack is still preserved
        # byte-for-byte, but under a neutral backup name.
        backup = root / "worker_assets" / "packs" / "active-backup.pack.sqlite"
        self.assertTrue(backup.is_file())
        self.assertEqual(sha256(backup), original_active)
        self.assertFalse((root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite").is_file())

        # Missing locale=/database= are inserted inside [settings], BOM and
        # comments are preserved, and [update] stays after the settings block.
        raw = (root / "config.ini").read_bytes()
        self.assertTrue(raw.startswith(b"\xef\xbb\xbf"))
        text = raw.decode("utf-8-sig")
        self.assertIn("; fixture config\r\n", text)
        self.assertIn("custom_key=keep-me\r\n", text)
        self.assertIn("locale=zh-Hant\r\n", text)
        self.assertIn("database=data\\zh-Hant.nsr\r\n", text)
        self.assertLess(text.index("locale=zh-Hant"), text.index("[update]"))
        self.assertNotIn("\n", text.replace("\r\n", ""))

        status = last_json(run_tool(["--root", str(root), "--catalog", str(catalog), "--status"]))
        self.assertEqual(status["current"], "zh-Hant")
        self.assertEqual(status["installed"], ["zh-Hans", "zh-Hant"])
        self.assertEqual(status["audio_packs"], ["zh-Hant"])
        self.assertTrue(status["active_pack"])
        self.assertEqual(status["active_pack_locale"], "zh-Hant")

    def test_missing_pack_fallback_and_failure_safety(self):
        root = make_root(self.temp)
        catalog = make_catalog(self.temp / "catalog.json", [
            {"locale": "zh-Hans", "filename": "pack.zh-Hans.zip"},
            {"locale": "ko", "filename": "pack.ko.zip", "music_available": False},
        ], source_commit="fallback-commit")
        upstream = make_locale_dir(self.temp / "upstream", "ko", ko_resources())
        proc = run_tool(["--root", str(root), "--locale", "ko", "--pack", str(upstream),
                         "--catalog", str(catalog), "--activate", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        zh_store = root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite"
        self.assertTrue(zh_store.is_file())
        zh_store.unlink()

        # Cache a local zh-Hans pack so --activate-only can rebuild without network.
        zh_zip = zip_directory(make_flat_dir(self.temp / "flat-zh", "zh-Hans", zh_resources()),
                               self.temp / "cache-src" / "pack.zh-Hans.zip")
        cache_dir = root / "worker_assets" / "cache"
        cache_dir.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(zh_zip, cache_dir / "pack.zh-Hans.zip")
        proc = run_tool(["--root", str(root), "--locale", "zh-Hans", "--catalog", str(catalog),
                         "--activate-only", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        fallback = last_json(proc)
        self.assertTrue(fallback["activated"])
        self.assertTrue(fallback["rebuilt"])
        self.assertEqual(fallback["current"], "zh-Hans")
        self.assertTrue(zh_store.is_file())
        self.assertEqual(read_nsr(root / "data" / "zh-Hans.nsr")[0], 4)
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), sha256(zh_store))

        # Switch back to ko, then remove zh-Hans artifacts and the cache: the
        # activation must fail without changing ko or config.ini.
        proc = run_tool(["--root", str(root), "--locale", "ko", "--catalog", str(catalog),
                         "--activate-only", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertEqual(last_json(proc)["current"], "ko")
        ko_active = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        zh_store.unlink()
        (cache_dir / "pack.zh-Hans.zip").unlink()
        config_before = (root / "config.ini").read_bytes()
        proc = run_tool(["--root", str(root), "--locale", "zh-Hans", "--catalog", str(catalog),
                         "--activate-only", "--json"])
        self.assertNotEqual(proc.returncode, 0)
        failed = last_json(proc)
        self.assertFalse(failed["ok"])
        self.assertIn("not installed", failed["error"])
        self.assertEqual((root / "config.ini").read_bytes(), config_before)
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), ko_active)

    def test_download_verifies_sha_and_failure_keeps_previous_install(self):
        root = make_root(self.temp)
        original_active = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        ko_zip = zip_directory(make_locale_dir(self.temp / "dl", "ko", ko_resources()),
                               self.temp / "dl-src" / "pack.ko.zip", prefix="ko")
        ko_bytes = ko_zip.read_bytes()
        bad_bytes = bytearray(ko_bytes)
        bad_bytes[len(bad_bytes) // 2] ^= 0xFF
        payloads = {"/pack.ko.zip": ko_bytes, "/bad.zip": bytes(bad_bytes)}

        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                data = payloads.get(self.path.split("?", 1)[0])
                if data is None:
                    self.send_response(404)
                    self.end_headers()
                    return
                self.send_response(200)
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)

            def log_message(self, *args):
                pass

        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(server.server_close)
        self.addCleanup(thread.join, 5)
        self.addCleanup(server.shutdown)
        base = f"http://127.0.0.1:{server.server_port}"
        catalog = make_catalog(self.temp / "catalog.json", [
            {"locale": "zh-Hans", "filename": "pack.zh-Hans.zip"},
            {"locale": "ko", "filename": "pack.ko.zip", "url": base + "/pack.ko.zip",
             "sha256": sha256(ko_zip), "bytes": len(ko_bytes), "music_available": False},
            {"locale": "ru", "filename": "pack.ru.zip", "url": base + "/bad.zip",
             "sha256": sha256(ko_zip), "bytes": len(bad_bytes)},
        ], source_commit="download-commit")

        proc = run_tool(["--root", str(root), "--locale", "ko", "--download", "--catalog", str(catalog),
                         "--activate", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        data = last_json(proc)
        self.assertTrue(data["ok"])
        self.assertEqual(data["current"], "ko")
        cached = root / "worker_assets" / "cache" / "pack.ko.zip"
        self.assertTrue(cached.is_file())
        self.assertEqual(sha256(cached), sha256(ko_zip))
        self.assertTrue((root / "data" / "ko.nsr").is_file())

        # Corrupted download: same length, wrong SHA.  Must fail and leave the
        # ko install and active pack untouched.
        active_before = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        config_before = (root / "config.ini").read_bytes()
        proc = run_tool(["--root", str(root), "--locale", "ru", "--download", "--catalog", str(catalog),
                         "--activate", "--json"])
        self.assertNotEqual(proc.returncode, 0)
        failed = last_json(proc)
        self.assertFalse(failed["ok"])
        self.assertIn("SHA256 mismatch", failed["error"])
        self.assertFalse((root / "data" / "ru.nsr").exists())
        self.assertFalse((root / "worker_assets" / "packs" / "gtasub_subs.ru.pack.sqlite").exists())
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), active_before)
        self.assertEqual((root / "config.ini").read_bytes(), config_before)

        # A bad proxy URL is rejected before any work.
        proc = run_tool(["--root", str(root), "--locale", "ko", "--pack", str(ko_zip),
                         "--proxy", "socks5://127.0.0.1:1080", "--catalog", str(catalog), "--json"])
        self.assertNotEqual(proc.returncode, 0)
        self.assertIn("unsupported proxy", last_json(proc)["error"])

    def test_real_official_ko_pack_install_and_switch_back(self):
        ko_zip = find_official_pack("ko")
        if not ko_zip or not REPO_ACTIVE_PACK.is_file():
            self.skipTest("official ko pack or workspace active pack is not available")
        root = self.temp / "real-root"
        (root / "data").mkdir(parents=True)
        (root / "worker_assets").mkdir(parents=True)
        (root / "config.ini").write_bytes(config_text())
        # Copy rather than hard-link: the workspace pack may be replaced by
        # another process while this test runs.
        shutil.copyfile(REPO_ACTIVE_PACK, root / "worker_assets" / "gtasub_subs.pack.sqlite")
        if REPO_ZH_NSR.is_file():
            shutil.copyfile(REPO_ZH_NSR, root / "data" / "zh-Hans.nsr")
        else:
            flat = make_flat_dir(self.temp / "zh-flat", "zh-Hans", zh_resources())
            BUILD_MAP.build(flat, root / "data" / "zh-Hans.nsr", "zh-Hans", "fixture", "fixture-commit")
        catalog = json.loads(REPO_CATALOG.read_text(encoding="utf-8"))
        entry = next(item for item in catalog["locales"] if item["locale"] == "ko")
        original_active = sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite")
        base_counts = table_counts(REPO_ACTIVE_PACK)

        proc = run_tool(["--root", str(root), "--locale", "ko", "--pack", str(ko_zip),
                         "--catalog", str(REPO_CATALOG), "--activate", "--json"], timeout=1200)
        self.assertEqual(proc.returncode, 0, proc.stderr[-3000:])
        data = last_json(proc)
        self.assertTrue(data["ok"])
        self.assertTrue(data["built"])
        self.assertTrue(data["activated"])
        self.assertEqual(data["current"], "ko")
        self.assertEqual(data["nsr"]["records"], entry["approved"])
        self.assertEqual(data["nsr"]["records"], 1230510)
        self.assertEqual(data["pack"]["cues"], 1230510)
        self.assertEqual(data["pack"]["missing_resources"], ["music"])
        self.assertEqual(data["nsr"]["source_commit"], catalog["upstream_source_commit"])

        count, meta = read_nsr(root / "data" / "ko.nsr")
        self.assertEqual(count, 1230510)
        self.assertEqual(meta["locale"], "ko")
        self.assertEqual(meta["source_commit"], catalog["upstream_source_commit"])
        pack_path = root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite"
        self.assertTrue(pack_path.is_file())
        db = sqlite3.connect(pack_path)
        try:
            self.assertEqual(db.execute("PRAGMA quick_check").fetchone()[0], "ok")
            meta = dict(db.execute("SELECT k,v FROM meta"))
            self.assertEqual(meta["locale"], "ko")
            self.assertEqual(meta["cues_total"], "1230510")
            groups = {cat: count for cat, count in
                      db.execute("SELECT cat,count(*) FROM cues GROUP BY cat")}
            self.assertEqual(groups, {"radio": 5109, "speech_npc": 34552, "speech": 1114648})
            self.assertEqual(table_counts(pack_path), base_counts)
            import zlib
            row = db.execute("SELECT data FROM cues WHERE cat='radio' LIMIT 1").fetchone()[0]
            rows = json.loads(zlib.decompress(row).decode("utf-8"))
            self.assertTrue(rows and len(rows[0]) >= 4)
        finally:
            db.close()
        preserved = root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite"
        self.assertTrue(preserved.is_file())
        self.assertEqual(sha256(preserved), original_active)
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), sha256(pack_path))

        status = last_json(run_tool(["--root", str(root), "--catalog", str(REPO_CATALOG), "--status"]))
        self.assertEqual(status["current"], "ko")
        self.assertEqual(status["installed"], ["zh-Hans", "ko"])
        self.assertEqual(status["audio_packs"], ["zh-Hans", "ko"])
        self.assertEqual(status["active_pack_locale"], "ko")

        proc = run_tool(["--root", str(root), "--locale", "zh-Hans", "--catalog", str(REPO_CATALOG),
                         "--activate-only", "--json"])
        self.assertEqual(proc.returncode, 0, proc.stderr[-2000:])
        restored = last_json(proc)
        self.assertEqual(restored["current"], "zh-Hans")
        self.assertEqual(sha256(root / "worker_assets" / "gtasub_subs.pack.sqlite"), original_active)


if __name__ == "__main__":
    unittest.main(verbosity=2)
