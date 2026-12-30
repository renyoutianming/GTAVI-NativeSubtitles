#!/usr/bin/env python3
"""Offline unit tests for tools/update_checker.py."""

from __future__ import annotations

import hashlib
import io
import json
from pathlib import Path
import struct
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


def fake_mod_zip() -> bytes:
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as zf:
        zf.writestr("GtaNativeSub.asi", b"new-asi-bytes")
        zf.writestr("GtaNativeSub/config.ini", "menu_hotkey=F9\n")
        zf.writestr("GtaNativeSub/NOTICE.txt", "GtaNativeSub 0.4.9\n")
        zf.writestr("GtaNativeSub/data/zh-Hans.nsr", b"new-nsr")
    return buffer.getvalue()


class UpdateCheckerTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        self.root = make_fixture(self.base)

    def tearDown(self):
        self.tmp.cleanup()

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
        self.assertIn("mod check failed", result["error"])
        self.assertIn("translation check failed", result["error"])
        self.assertFalse(result["mod"]["update_available"])
        self.assertFalse(result["translation"]["update_available"])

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


if __name__ == "__main__":
    unittest.main()
