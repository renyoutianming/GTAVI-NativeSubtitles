#!/usr/bin/env python3
"""Offline unit tests for tools/update_checker.py."""

from __future__ import annotations

import hashlib
import io
import json
from pathlib import Path
import sqlite3
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import urllib.error
import zipfile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import update_checker as uc  # noqa: E402


def make_fixture(base: Path, mod_version: str = "0.4.8",
                 translation_date: str = "2026.12.27",
                 commit: str = "f202392936c87b61f980f1346de8f85219060a0e") -> Path:
    root = base / "GtaNativeSub"
    (root / "data").mkdir(parents=True)
    (root / "tools").mkdir(parents=True)
    (root / "runtime").mkdir(parents=True)
    (root / "worker_assets").mkdir(parents=True)
    (root / "NOTICE.txt").write_text(f"GtaNativeSub {mod_version}\n", encoding="utf-8")
    (root / "config.ini").write_text("menu_hotkey=F8\n", encoding="utf-8")
    (root / "tools" / "update_checker.py").write_text("# updater\n", encoding="utf-8")
    (base / "GtaNativeSub.asi").write_bytes(b"old-asi-bytes")
    metadata = json.dumps({
        "format": "NSRMAP1", "locale": "zh-Hans", "source_commit": commit,
        "resources": [{"subtitle_revision": f"{translation_date}-{commit[:8]}",
                       "resource_id": "npc", "audio_revision": "abc"}],
    }, ensure_ascii=False).encode("utf-8")
    header = uc.HEADER.pack(uc.MAGIC, 1, 42, len(metadata), 1, 0)
    (root / "data" / "zh-Hans.nsr").write_bytes(header + metadata + b"payload")
    return root


def mod_release(version: str = "0.4.9", digest: str = "a" * 64) -> dict:
    name = f"GtaNativeSub-{version}-scarlett-6AF783D4.zip"
    return {
        "tag_name": "v" + version,
        "html_url": f"https://github.com/{uc.MOD_REPO}/releases/tag/v{version}",
        "published_at": "2026-12-30T10:00:00Z",
        "assets": [{
            "name": name, "size": 1234, "digest": "sha256:" + digest,
            "browser_download_url": f"https://github.com/{uc.MOD_REPO}/releases/download/v{version}/{name}",
        }],
    }


def translation_release(tag: str = "v1.5.0", date: str = "2026-12-29T02:17:48Z",
                        digest: str = "b" * 64) -> dict:
    return {
        "tag_name": tag,
        "html_url": f"https://github.com/{uc.TRANSLATION_REPO}/releases/tag/{tag}",
        "published_at": date,
        "assets": [
            {"name": "pack.zh-Hans.zip", "size": 4321, "digest": "sha256:" + digest,
             "browser_download_url": f"https://github.com/{uc.TRANSLATION_REPO}/releases/download/{tag}/pack.zh-Hans.zip"},
            {"name": "SHA256SUMS.txt", "size": 100, "digest": "sha256:" + "c" * 64,
             "browser_download_url": f"https://github.com/{uc.TRANSLATION_REPO}/releases/download/{tag}/SHA256SUMS.txt"},
        ],
    }


def fake_mod_zip(zh_pack: bytes = b"new-zh-hans-pack",
                 zh_map: bytes = b"new-zh-Hans-nsr",
                 extra: dict | None = None) -> bytes:
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as zf:
        zf.writestr("GtaNativeSub.asi", b"new-asi-bytes")
        zf.writestr("GtaNativeSub/config.ini", "menu_hotkey=F9\n")
        zf.writestr("GtaNativeSub/NOTICE.txt", "GtaNativeSub 0.4.9\n")
        zf.writestr("GtaNativeSub/data/zh-Hans.nsr", zh_map)
        zf.writestr("GtaNativeSub/worker_assets/gtasub_subs.pack.sqlite", zh_pack)
        for name, data in (extra or {}).items():
            zf.writestr(name, data)
    return buffer.getvalue()


def nested_sqlite_pack(path: Path, resource: str, locale: str, rows: int = 12) -> Path:
    """Small LocalizationPlus-shaped SQLite pack used by the real builders."""
    path.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(path)
    try:
        db.execute("CREATE TABLE meta(key TEXT PRIMARY KEY,value TEXT)")
        db.execute("CREATE TABLE subtitle_cue(audio_id TEXT,a REAL,b REAL,src TEXT,zh TEXT,speaker TEXT,cue_id TEXT,source_rev INTEGER)")
        db.executemany("INSERT INTO meta VALUES(?,?)", [
            ("resource_id", resource), ("language", locale),
            ("audio_revision", "audio-v1"), ("subtitle_revision", "2026.12.29-test"),
        ])
        db.executemany("INSERT INTO subtitle_cue VALUES(?,?,?,?,?,?,?,?)", [
            (f"{resource}_{index}", 1.0 + index, 2.5 + index,
             f"Source line {index} for the {resource} fixture.",
             f"Translated line {index} for the {resource} fixture.",
             "", f"{resource}_cue_{index}", 1)
            for index in range(rows)
        ])
        db.commit()
    finally:
        db.close()
    return path


def make_base_pack(path: Path) -> Path:
    """Base audio pack with the language-independent tables build_full_pack needs."""
    path.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(path)
    try:
        db.execute("CREATE TABLE radio_programs(station INTEGER,duration_ms INTEGER,addr INTEGER)")
        db.execute("CREATE TABLE program_stem(stream INTEGER,sig INTEGER,addr INTEGER)")
        db.execute("CREATE TABLE speech_addr(voice INTEGER,stream INTEGER,addr INTEGER,PRIMARY KEY(voice,stream)) WITHOUT ROWID")
        db.execute("CREATE TABLE track_data(cat TEXT PRIMARY KEY,data BLOB)")
        db.execute("CREATE TABLE meta(k TEXT PRIMARY KEY,v TEXT)")
        db.executemany("INSERT INTO meta VALUES(?,?)", [("locale", "zh-Hans"), ("base", "fixture")])
        db.execute("INSERT INTO radio_programs VALUES(1,1200,42)")
        db.execute("INSERT INTO program_stem VALUES(2,3,44)")
        db.execute("INSERT INTO track_data VALUES('radio',?)", (b"track",))
        db.commit()
    finally:
        db.close()
    return path


def install_real_tools(root: Path) -> None:
    for name in ("build_translation_map.py", "build_full_pack.py"):
        (root / "tools" / name).write_bytes((ROOT / "tools" / name).read_bytes())


def zip_translation(path: Path, locale: str, layout: str = "nested", rows: int = 12) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as temporary:
        staging = Path(temporary)
        with zipfile.ZipFile(path, "w") as zf:
            for resource in ("radio", "npc"):
                if layout == "nested":
                    name = f"{locale}/{resource}.sqlite"
                else:
                    name = f"subtitles.{resource}.{locale}.sqlite"
                pack = nested_sqlite_pack(staging / name, resource, locale, rows)
                zf.write(pack, name)
    return path


def record_subprocess(calls: list):
    """Records subprocess.run commands while still executing them for real."""
    real_run = subprocess.run

    def recording(command, *args, **kwargs):
        calls.append([str(part) for part in command])
        return real_run(command, *args, **kwargs)

    return mock.patch.object(uc.subprocess, "run", side_effect=recording)


def sqlite_meta(path: Path, key: str) -> str:
    db = sqlite3.connect(path)
    try:
        row = db.execute("SELECT v FROM meta WHERE k=?", (key,)).fetchone()
        return str(row[0]) if row and row[0] is not None else ""
    finally:
        db.close()


def sqlite_cues(path: Path) -> int:
    db = sqlite3.connect(path)
    try:
        return int(db.execute("SELECT COUNT(*) FROM cues").fetchone()[0])
    finally:
        db.close()


class UpdateCheckerTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        self.root = make_fixture(self.base)

    def tearDown(self):
        self.tmp.cleanup()

    def run_mod_update(self, old_config: str, zh_pack: bytes = b"new-zh-hans-pack",
                       old_active: bytes | None = None, old_packs: dict | None = None,
                       old_maps: dict | None = None, zh_map: bytes = b"new-zh-Hans-nsr",
                       extra: dict | None = None):
        root = self.root
        (root / "config.ini").write_bytes(old_config.encode("utf-8"))
        worker = root / "worker_assets"
        if old_active is not None:
            worker.mkdir(parents=True, exist_ok=True)
            (worker / "gtasub_subs.pack.sqlite").write_bytes(old_active)
        for name, data in (old_packs or {}).items():
            path = worker / "packs" / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        for name, data in (old_maps or {}).items():
            path = root / "data" / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        archive = uc.updates_dir(root) / "downloads" / "GtaNativeSub-0.5.3-test.zip"
        archive.parent.mkdir(parents=True, exist_ok=True)
        archive.write_bytes(fake_mod_zip(zh_pack=zh_pack, zh_map=zh_map, extra=extra))
        uc.write_json_atomic(uc.updates_dir(root) / "pending.json", {
            "kind": "mod", "version": "0.5.3", "file": str(archive),
            "sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
        })
        return uc.apply_pending(root)

    def write_translation_pending(self, locale: str, layout: str = "nested",
                                  version: str = "v1.5.0") -> Path:
        archive = uc.updates_dir(self.root) / "downloads" / f"pack.{locale}.zip"
        zip_translation(archive, locale, layout)
        uc.write_json_atomic(uc.updates_dir(self.root) / "pending.json", {
            "kind": "translation", "version": version, "locale": locale,
            "file": str(archive), "source_commit": "6388ba88",
            "sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
        })
        return archive

    def test_version_helpers(self):
        self.assertEqual(uc.version_tuple("v0.4.9"), (0, 4, 9))
        self.assertGreater(uc.version_tuple("0.4.9"), uc.version_tuple("0.4.8"))
        self.assertEqual(uc.local_mod_version(self.root), "0.4.8")
        info = uc.local_translation_info(self.root, "zh-Hans")
        self.assertEqual(info["revision"], "2026.12.27-f2023929")
        self.assertEqual(info["date"], "2026-12-27")
        self.assertEqual(info["records"], 42)
        self.assertTrue(info["source_commit"].startswith("f2023929"))

    def test_url_whitelist(self):
        uc.validate_github_url("https://api.github.com/repos/a/b", uc.DEFAULT_API_BASE)
        uc.validate_github_url("https://github.com/a/b/releases/download/v1/x.zip", uc.DEFAULT_API_BASE)
        with self.assertRaises(ValueError):
            uc.validate_github_url("http://github.com/a/b", uc.DEFAULT_API_BASE)
        with self.assertRaises(ValueError):
            uc.validate_github_url("https://evil.example/a", uc.DEFAULT_API_BASE)

    def test_check_detects_both_updates(self):
        def fake_api(path, api_base):
            if path.endswith("/releases/latest") and uc.MOD_REPO in path:
                return mod_release()
            if path.endswith("/releases/latest") and uc.TRANSLATION_REPO in path:
                return translation_release()
            if "/commits/v1.5.0" in path:
                return {"sha": "6388ba88" + "0" * 32}
            raise AssertionError(path)
        with mock.patch.object(uc, "api_json", side_effect=fake_api):
            result = uc.check_updates(self.root, "zh-Hans")
        self.assertEqual(result["error"], "")
        self.assertTrue(result["mod"]["update_available"])
        self.assertEqual(result["mod"]["remote"], "0.4.9")
        self.assertEqual(result["mod"]["asset_sha256"], "a" * 64)
        self.assertTrue(result["translation"]["update_available"])
        self.assertEqual(result["translation"]["remote"], "v1.5.0")
        self.assertEqual(result["translation"]["pack_asset"], "pack.zh-Hans.zip")

    def test_check_when_both_current(self):
        def fake_api(path, api_base):
            if uc.MOD_REPO in path:
                return mod_release("0.4.8")
            if path.endswith("/releases/latest"):
                return translation_release("v1.0.0", "2026-12-27T01:00:00Z")
            return {"sha": "f202392936c87b61f980f1346de8f85219060a0e"}
        with mock.patch.object(uc, "api_json", side_effect=fake_api):
            result = uc.check_updates(self.root, "zh-Hans")
        self.assertFalse(result["mod"]["update_available"])
        self.assertFalse(result["translation"]["update_available"])
        self.assertEqual(result["error"], "")

    def test_check_offline_reports_error(self):
        with mock.patch.object(uc, "api_json", side_effect=urllib.error.URLError("offline")):
            result = uc.check_updates(self.root, "zh-Hans")
        # The panel shows a short, actionable hint; the reason is kept separately.
        self.assertEqual(result["error"], uc.OFFLINE_HINT)
        self.assertIn("mod check failed:", result["error_detail"])
        self.assertIn("offline", result["error_detail"])
        self.assertIn("translation check failed:", result["error_detail"])
        self.assertLessEqual(len(result["error"]), 48)
        self.assertFalse(result["mod"]["update_available"])
        self.assertFalse(result["translation"]["update_available"])

    def test_check_reports_non_network_errors_verbatim(self):
        with mock.patch.object(uc, "api_json", side_effect=ValueError("bad json")):
            result = uc.check_updates(self.root, "zh-Hans")
        self.assertTrue(result["error"].startswith("mod check failed: bad json"))

    def test_proxy_is_used_only_when_set(self):
        seen = {}

        class FakeOpener:
            def open(self, request, timeout):
                seen["proxy"] = True
                return io.BytesIO(b"{}")

        def fake_urlopen(request, timeout):
            seen["direct"] = True
            return io.BytesIO(b"{}")

        url = "https://api.github.com/repos/a/b"
        try:
            uc.set_proxy("")
            with mock.patch.object(uc.urllib.request, "urlopen", side_effect=fake_urlopen), \
                    mock.patch.object(uc.urllib.request, "build_opener") as build:
                uc.http_get(url)
            self.assertTrue(seen.get("direct"))
            self.assertFalse(seen.get("proxy"))
            build.assert_not_called()

            uc.set_proxy("http://127.0.0.1:7890")
            with mock.patch.object(uc.urllib.request, "build_opener",
                                   return_value=FakeOpener()) as build:
                uc.http_get(url)
            self.assertTrue(seen.get("proxy"))
            handler = build.call_args.args[0]
            self.assertEqual(handler.proxies, {"http": "http://127.0.0.1:7890",
                                               "https": "http://127.0.0.1:7890"})
            with self.assertRaises(ValueError):
                uc.set_proxy("socks5://127.0.0.1:1080")
            self.assertEqual(uc.proxy_in_use(), "http://127.0.0.1:7890",
                             "an invalid value must not replace the current proxy")
        finally:
            uc.set_proxy("")

    def test_version_matches_notice_and_sources(self):
        notice = (ROOT / "NOTICE.txt").read_text(encoding="utf-8").splitlines()[0]
        self.assertEqual(uc.version_tuple(notice), uc.version_tuple(uc.UPDATER_VERSION))
        self.assertIn(f'"{uc.UPDATER_VERSION}"',
                      (ROOT / "src" / "version.h").read_text(encoding="utf-8"))
        self.assertIn(f"'{uc.UPDATER_VERSION}'",
                      (ROOT / "installer" / "engine.ps1").read_text(encoding="utf-8"))
        self.assertEqual(uc.USER_AGENT, f"GtaNativeSub-Updater/{uc.UPDATER_VERSION}")

    def test_prepare_and_apply_mod(self):
        archive = fake_mod_zip()
        digest = hashlib.sha256(archive).hexdigest()
        def fake_api(path, api_base):
            if uc.MOD_REPO in path:
                release = mod_release(digest=digest)
                release["assets"][0]["size"] = len(archive)
                return release
            if path.endswith("/releases/latest"):
                return translation_release("v1.0.0", "2026-12-27T01:00:00Z")
            return {"sha": "f202392936c87b61f980f1346de8f85219060a0e"}
        with mock.patch.object(uc, "api_json", side_effect=fake_api), \
             mock.patch.object(uc, "download_file", side_effect=lambda url, dest, base, sha="", size=0: dest.write_bytes(archive)):
            prepared = uc.prepare_update("mod", self.root, "zh-Hans", uc.DEFAULT_API_BASE,
                                         game_pid=0, start_waiter=False)
        self.assertTrue(prepared["ok"])
        self.assertTrue((uc.updates_dir(self.root) / "pending.json").is_file())
        self.assertTrue((uc.updates_dir(self.root) / "apply_update.bat").is_file())
        applied = uc.apply_pending(self.root)
        self.assertTrue(applied["ok"], applied)
        self.assertEqual((self.base / "GtaNativeSub.asi").read_bytes(), b"new-asi-bytes")
        # User's config.ini is never overwritten by an update.
        self.assertEqual((self.root / "config.ini").read_text(encoding="utf-8"), "menu_hotkey=F8\n")
        self.assertEqual((self.root / "NOTICE.txt").read_text(encoding="utf-8"), "GtaNativeSub 0.4.9\n")
        self.assertFalse((uc.updates_dir(self.root) / "pending.json").exists())
        backups = list((uc.updates_dir(self.root) / "backup").rglob("GtaNativeSub.asi"))
        self.assertEqual(len(backups), 1)
        self.assertEqual(backups[0].read_bytes(), b"old-asi-bytes")

    def test_apply_refuses_tampered_download(self):
        archive = fake_mod_zip()
        pending = {"kind": "mod", "version": "0.4.9", "sha256": "a" * 64,
                   "file": str(uc.updates_dir(self.root) / "downloads" / "bad.zip")}
        path = Path(pending["file"])
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(archive)
        uc.write_json_atomic(uc.updates_dir(self.root) / "pending.json", pending)
        applied = uc.apply_pending(self.root)
        self.assertFalse(applied["ok"])
        self.assertIn("SHA256 mismatch", applied["error"])
        self.assertEqual((self.base / "GtaNativeSub.asi").read_bytes(), b"old-asi-bytes")
        self.assertTrue((uc.updates_dir(self.root) / "pending.json").is_file())

    def test_download_checks_sha_and_size(self):
        payload = b"hello"
        response = mock.MagicMock()
        response.__enter__.return_value.read.side_effect = io.BytesIO(payload).read
        dest = self.base / "out.bin"
        with mock.patch.object(uc.urllib.request, "urlopen", return_value=response):
            uc.download_file("https://github.com/a/b", dest, uc.DEFAULT_API_BASE,
                             hashlib.sha256(payload).hexdigest(), len(payload))
            self.assertEqual(dest.read_bytes(), payload)
            with self.assertRaises(ValueError):
                uc.download_file("https://github.com/a/b", dest, uc.DEFAULT_API_BASE,
                                 "0" * 64, len(payload))
            with self.assertRaises(ValueError):
                uc.download_file("https://github.com/a/b", dest, uc.DEFAULT_API_BASE,
                                 hashlib.sha256(payload).hexdigest(), len(payload) + 1)

    def test_apply_translation_nested_ko_rebuilds_pack_and_active(self):
        install_real_tools(self.root)
        config = "[settings]\r\nenabled=1\r\nlocale=ko\r\ndatabase=data\\ko.nsr\r\n"
        (self.root / "config.ini").write_bytes(config.encode("utf-8"))
        (self.root / "data" / "ko.nsr").write_bytes(b"old-ko-nsr")
        base = make_base_pack(self.root / "worker_assets" / "gtasub_subs.pack.sqlite")
        base_bytes = base.read_bytes()
        self.write_translation_pending("ko", "nested")
        calls = []
        with record_subprocess(calls):
            result = uc.apply_pending(self.root)
        self.assertTrue(result["ok"], result)
        staging = uc.updates_dir(self.root) / "staging" / "translation-v1.5.0"
        map_call = next(call for call in calls if "build_translation_map.py" in " ".join(call))
        pack_call = next(call for call in calls if "build_full_pack.py" in " ".join(call))
        # v1.5.0 packs are nested: the mapper gets <staging>/<locale> as --input.
        self.assertEqual(map_call[map_call.index("--input") + 1], str(staging / "ko"))
        self.assertEqual(map_call[map_call.index("--locale") + 1], "ko")
        self.assertEqual(pack_call[pack_call.index("--locale") + 1], "ko")
        self.assertEqual(pack_call[pack_call.index("--pack-dir") + 1], str(staging / "ko"))
        info = uc.local_translation_info(self.root, "ko")
        self.assertEqual(info["records"], 24)
        self.assertEqual(info["date"], "2026-12-29")
        stored = self.root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite"
        active = self.root / "worker_assets" / "gtasub_subs.pack.sqlite"
        self.assertTrue(stored.is_file(), "packs/gtasub_subs.ko.pack.sqlite missing")
        self.assertTrue(active.is_file())
        self.assertEqual(stored.read_bytes(), active.read_bytes())
        self.assertNotEqual(active.read_bytes(), base_bytes)
        self.assertEqual(sqlite_meta(active, "locale"), "ko")
        self.assertEqual(sqlite_cues(active), 24)
        self.assertEqual((self.root / "config.ini").read_bytes(), config.encode("utf-8"))
        backups = list((uc.updates_dir(self.root) / "backup").rglob("gtasub_subs.pack.sqlite"))
        self.assertEqual([item.read_bytes() for item in backups], [base_bytes])
        nsr_backups = list((uc.updates_dir(self.root) / "backup").rglob("ko.nsr"))
        self.assertEqual([item.read_bytes() for item in nsr_backups], [b"old-ko-nsr"])
        log_text = (uc.updates_dir(self.root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("installed worker_assets/packs/gtasub_subs.ko.pack.sqlite", log_text)
        self.assertIn("installed worker_assets/gtasub_subs.pack.sqlite (active)", log_text)

    def test_apply_translation_flat_layout_still_updates_zh_hans(self):
        install_real_tools(self.root)
        config = "[settings]\nlocale=zh-Hans\ndatabase=data\\zh-Hans.nsr\n"
        (self.root / "config.ini").write_bytes(config.encode("utf-8"))
        base = make_base_pack(self.root / "worker_assets" / "gtasub_subs.pack.sqlite")
        base_bytes = base.read_bytes()
        self.write_translation_pending("zh-Hans", "flat")
        calls = []
        with record_subprocess(calls):
            result = uc.apply_pending(self.root)
        self.assertTrue(result["ok"], result)
        staging = uc.updates_dir(self.root) / "staging" / "translation-v1.5.0"
        map_call = next(call for call in calls if "build_translation_map.py" in " ".join(call))
        pack_call = next(call for call in calls if "build_full_pack.py" in " ".join(call))
        self.assertEqual(map_call[map_call.index("--input") + 1], str(staging))
        self.assertEqual(map_call[map_call.index("--locale") + 1], "zh-Hans")
        self.assertEqual(pack_call[pack_call.index("--pack-dir") + 1], str(staging))
        self.assertEqual(pack_call[pack_call.index("--locale") + 1], "zh-Hans")
        stored = self.root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite"
        active = self.root / "worker_assets" / "gtasub_subs.pack.sqlite"
        self.assertEqual(stored.read_bytes(), active.read_bytes())
        self.assertNotEqual(active.read_bytes(), base_bytes)
        self.assertEqual(sqlite_meta(active, "locale"), "zh-Hans")
        self.assertEqual(sqlite_cues(active), 24)
        self.assertEqual(uc.local_translation_info(self.root, "zh-Hans")["records"], 24)
        self.assertEqual((self.root / "config.ini").read_bytes(), config.encode("utf-8"))

    def test_apply_translation_other_locale_keeps_active_pack(self):
        install_real_tools(self.root)
        config = "[settings]\nlocale=zh-Hans\ndatabase=data\\zh-Hans.nsr\n"
        (self.root / "config.ini").write_bytes(config.encode("utf-8"))
        base = make_base_pack(self.root / "worker_assets" / "gtasub_subs.pack.sqlite")
        base_bytes = base.read_bytes()
        self.write_translation_pending("ko", "nested")
        result = uc.apply_pending(self.root)
        self.assertTrue(result["ok"], result)
        stored = self.root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite"
        active = self.root / "worker_assets" / "gtasub_subs.pack.sqlite"
        self.assertTrue(stored.is_file())
        self.assertEqual(active.read_bytes(), base_bytes)
        self.assertEqual(sqlite_meta(stored, "locale"), "ko")
        self.assertEqual(sqlite_cues(stored), 24)
        self.assertEqual(uc.local_translation_info(self.root, "ko")["records"], 24)
        self.assertEqual((self.root / "config.ini").read_bytes(), config.encode("utf-8"))
        log_text = (uc.updates_dir(self.root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("active audio pack left unchanged", log_text)

    def test_apply_translation_pack_failure_keeps_active_pack(self):
        install_real_tools(self.root)
        (self.root / "tools" / "build_full_pack.py").write_text(
            "import sys\nsys.stderr.write('simulated pack failure\\n')\nsys.exit(1)\n",
            encoding="utf-8")
        config = "[settings]\nlocale=ko\ndatabase=data\\ko.nsr\n"
        (self.root / "config.ini").write_bytes(config.encode("utf-8"))
        base = make_base_pack(self.root / "worker_assets" / "gtasub_subs.pack.sqlite")
        base_bytes = base.read_bytes()
        self.write_translation_pending("ko", "nested")
        result = uc.apply_pending(self.root)
        self.assertTrue(result["ok"], result)
        active = self.root / "worker_assets" / "gtasub_subs.pack.sqlite"
        self.assertEqual(active.read_bytes(), base_bytes)
        self.assertFalse((self.root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite").exists())
        self.assertEqual(uc.local_translation_info(self.root, "ko")["records"], 24)
        log_text = (uc.updates_dir(self.root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("simulated pack failure", log_text)
        self.assertIn("audio pack left unchanged", log_text)

    def test_apply_mod_preserves_current_language_assets(self):
        old_config = "; keep these settings\r\n[settings]\r\nenabled=0\r\nlocale=ko\r\ndatabase=data\\ko.nsr\r\n"
        old_active = b"old-ko-active-pack"
        old_maps = {"ko.nsr": b"old-ko-nsr"}
        old_packs = {
            "gtasub_subs.ko.pack.sqlite": b"old-ko-stored-pack",
            "gtasub_subs.zh-Hans.pack.sqlite": b"old-zh-Hans-cache",
        }
        extra = {
            "GtaNativeSub/data/ko.nsr": b"package-ko-nsr",
            "GtaNativeSub/worker_assets/packs/gtasub_subs.ko.pack.sqlite": b"package-ko-pack",
        }
        result = self.run_mod_update(old_config, b"new-zh-Hans-pack", old_active=old_active,
                                     old_packs=old_packs, old_maps=old_maps, extra=extra)
        self.assertTrue(result["ok"], result)
        root = self.root
        self.assertEqual((root / "config.ini").read_bytes(), old_config.encode("utf-8"))
        self.assertEqual((root / "worker_assets" / "gtasub_subs.pack.sqlite").read_bytes(), old_active)
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite").read_bytes(),
                         old_active)
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "data" / "ko.nsr").read_bytes(), b"old-ko-nsr")
        self.assertEqual((root / "data" / "zh-Hans.nsr").read_bytes(), b"new-zh-Hans-nsr")
        self.assertEqual((root / "NOTICE.txt").read_text(encoding="utf-8"), "GtaNativeSub 0.4.9\n")
        log_text = (uc.updates_dir(root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("kept active audio pack for locale ko", log_text)
        self.assertIn("refreshed packs/gtasub_subs.ko.pack.sqlite from the active audio pack", log_text)
        backups = list((uc.updates_dir(root) / "backup").rglob("gtasub_subs.zh-Hans.pack.sqlite"))
        self.assertEqual([item.read_bytes() for item in backups], [b"old-zh-Hans-cache"])
        ko_backups = list((uc.updates_dir(root) / "backup").rglob("gtasub_subs.ko.pack.sqlite"))
        self.assertEqual([item.read_bytes() for item in ko_backups], [b"old-ko-stored-pack"])

    def test_apply_mod_creates_missing_locale_cache(self):
        old_config = "[settings]\nlocale=ko\ndatabase=data\\ko.nsr\n"
        old_active = b"old-ko-active"
        result = self.run_mod_update(old_config, b"new-zh-Hans-pack", old_active=old_active,
                                     old_packs={"gtasub_subs.zh-Hans.pack.sqlite": b"old-zh-cache"},
                                     old_maps={"ko.nsr": b"old-ko-nsr"})
        self.assertTrue(result["ok"], result)
        root = self.root
        self.assertEqual((root / "worker_assets" / "gtasub_subs.pack.sqlite").read_bytes(), old_active)
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite").read_bytes(),
                         old_active)
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "data" / "ko.nsr").read_bytes(), b"old-ko-nsr")
        log_text = (uc.updates_dir(root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("stored active audio pack as packs/gtasub_subs.ko.pack.sqlite", log_text)

    def test_apply_mod_updates_active_when_locale_is_zh_hans(self):
        old_config = "[settings]\nlocale=zh-Hans\ndatabase=data\\zh-Hans.nsr\n"
        old_packs = {
            "gtasub_subs.zh-Hans.pack.sqlite": b"old-zh-cache",
            "gtasub_subs.ko.pack.sqlite": b"old-ko-pack",
        }
        result = self.run_mod_update(old_config, b"new-zh-Hans-pack", old_active=b"old-zh-active",
                                     old_packs=old_packs, old_maps={"ko.nsr": b"old-ko-nsr"})
        self.assertTrue(result["ok"], result)
        root = self.root
        self.assertEqual((root / "config.ini").read_bytes(), old_config.encode("utf-8"))
        self.assertEqual((root / "worker_assets" / "gtasub_subs.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.ko.pack.sqlite").read_bytes(),
                         b"old-ko-pack")
        self.assertEqual((root / "data" / "ko.nsr").read_bytes(), b"old-ko-nsr")
        self.assertEqual((root / "data" / "zh-Hans.nsr").read_bytes(), b"new-zh-Hans-nsr")
        log_text = (uc.updates_dir(root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("active locale zh-Hans updated", log_text)
        self.assertIn("refreshed packs/gtasub_subs.zh-Hans.pack.sqlite", log_text)

    def test_apply_mod_switches_to_new_pack_when_old_active_missing(self):
        old_config = "[settings]\nlocale=ko\ndatabase=data\\ko.nsr\n"
        result = self.run_mod_update(old_config, b"new-zh-Hans-pack", old_active=None,
                                     old_packs={"gtasub_subs.zh-Hans.pack.sqlite": b"old-zh-cache"},
                                     old_maps={"ko.nsr": b"old-ko-nsr"})
        self.assertTrue(result["ok"], result)
        root = self.root
        self.assertEqual((root / "config.ini").read_bytes(), old_config.encode("utf-8"))
        self.assertEqual((root / "worker_assets" / "gtasub_subs.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "worker_assets" / "packs" / "gtasub_subs.zh-Hans.pack.sqlite").read_bytes(),
                         b"new-zh-Hans-pack")
        self.assertEqual((root / "data" / "ko.nsr").read_bytes(), b"old-ko-nsr")
        log_text = (uc.updates_dir(root) / "applied.log").read_text(encoding="utf-8")
        self.assertIn("switched to zh-Hans", log_text)


if __name__ == "__main__":
    unittest.main()
