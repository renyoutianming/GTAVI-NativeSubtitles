import importlib.util
import json
from pathlib import Path
import sqlite3
import struct
import tempfile
import unittest


MODULE_PATH = Path(__file__).resolve().parents[1] / "tools" / "build_translation_map.py"
SPEC = importlib.util.spec_from_file_location("build_translation_map", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class TranslationMapTests(unittest.TestCase):
    def make_pack(self, root: Path, resource: str, locale: str = "zh-Hans") -> Path:
        path = root / f"subtitles.{resource}.{locale}.sqlite"
        db = sqlite3.connect(path)
        db.execute("CREATE TABLE meta(key TEXT PRIMARY KEY,value TEXT)")
        db.execute("CREATE TABLE subtitle_cue(audio_id TEXT,a REAL,b REAL,src TEXT,zh TEXT,speaker TEXT,cue_id TEXT,source_rev INTEGER)")
        db.executemany("INSERT INTO meta VALUES(?,?)", [
            ("resource_id", resource), ("language", locale),
            ("audio_revision", "audio-v1"), ("subtitle_revision", "test-v1"),
        ])
        db.executemany("INSERT INTO subtitle_cue VALUES(?,?,?,?,?,?,?,?)", [
            (f"{resource}_1", 1.0, 2.5, "Hello there.", "你好。", "", f"{resource}_cue_1", 1),
            (f"{resource}_1", 3.0, 4.0, "Untranslated", "", "", f"{resource}_cue_2", 1),
        ])
        db.commit()
        db.close()
        return path

    def test_build_and_layout(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.make_pack(root, "radio")
            self.make_pack(root, "npc")
            output = root / "zh-Hans.nsr"
            result = MODULE.build(root, output, "zh-Hans", "fixture", "abc123")
            self.assertEqual(result["records"], 2)
            self.assertEqual(result["ambiguous_source_texts"], 0)
            raw = output.read_bytes()
            magic, version, count, metadata_size, flags, reserved = struct.unpack_from("<8sIIIIQ", raw)
            self.assertEqual((magic, version, count, flags, reserved),
                             (b"NSRMAP1\0", 1, 2, 1, 0))
            metadata = json.loads(raw[32:32 + metadata_size])
            self.assertEqual(metadata["locale"], "zh-Hans")
            self.assertEqual(metadata["source_commit"], "abc123")
            self.assertEqual([r["resource_id"] for r in metadata["resources"]], ["npc", "radio"])
            offset = 32 + metadata_size
            for _ in range(count):
                source_size, target_size, audio_size, cue_size, start, end, resource = \
                    struct.unpack_from("<IIIIqqB7x", raw, offset)
                offset += 40
                source = raw[offset:offset + source_size].decode("utf-8")
                offset += source_size + target_size + audio_size + cue_size
                self.assertEqual(source, "Hello there.")
                self.assertEqual((start, end), (1000, 2500))
                self.assertIn(resource, (1, 3))
            self.assertEqual(offset, len(raw))

    def test_locale_mismatch_and_empty_input(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            pack = self.make_pack(root, "radio", "es")
            with self.assertRaisesRegex(ValueError, "locale mismatch"):
                MODULE.build(pack, root / "bad.nsr", "zh-Hans", "fixture", "")
            empty = root / "empty"
            empty.mkdir()
            with self.assertRaisesRegex(ValueError, "no subtitle SQLite"):
                MODULE.build(empty, root / "bad.nsr", "zh-Hans", "fixture", "")


if __name__ == "__main__":
    unittest.main()
