#!/usr/bin/env python3
"""End-to-end test for the audio caption bridge worker.

Drives tools/native_subtitles_worker.py with synthetic AudioProbe files
(AudioProbe.state / .speech / .lookups) and checks that music, radio, NPC
and police captions reach the caption queue consumed by the ASI.  Also checks
the localized caption source ("speaker") labels: the 12-language table, the
[settings] locale lookup from config.ini (including switching the language
while the worker runs), the --locale override, and the zipapp worker bundle.

Usage:
    python tests/test_bridge.py [--python <python.exe>] [--work <dir>]
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
TOOLS = REPO / "tools"
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))
import native_subtitles_worker as worker  # noqa: E402  (needs TOOLS on sys.path)

WORKER = TOOLS / "native_subtitles_worker.py"
ASSETS = REPO / "worker_assets"
BUNDLE_BUILDER = TOOLS / "build_worker_bundle.py"
ASSET_FILES = ("catalog.vsc", "gtasub_subs.pack.sqlite", "probe_map.sqlite", "radio_stations.json")

# Documented source-label table (SOURCE_LABELS in the worker).  Key order:
# radio_fallback, police_fallback, officer, dispatcher, air_dispatch,
# music, npc, military, police_report.
LABEL_KEYS = ("radio_fallback", "police_fallback", "officer", "dispatcher", "air_dispatch",
              "music", "npc", "military", "police_report")
EXPECTED_LABELS = {
    "zh-Hans": ("电台", "警察", "警员", "调度员", "空中调度", "歌词", "路人", "军用无线电", "警务报道"),
    "zh-Hant": ("電台", "警察", "警員", "調度員", "空中調度", "歌詞", "路人", "軍用無線電", "警務報導"),
    "en": ("Radio", "Police", "Officer", "Dispatcher", "Air dispatch", "Lyrics", "Passerby",
           "Military radio", "Police report"),
    "ja": ("ラジオ", "警察", "警察官", "通信指令員", "航空管制", "歌詞", "通行人", "軍用無線",
           "警察レポート"),
    "ko": ("라디오", "경찰", "경찰관", "상황실", "항공 관제", "가사", "행인", "군용 무선", "경찰 보고"),
    "ru": ("Радио", "Полиция", "Офицер", "Диспетчер", "Авиадиспетчер", "Текст песни", "Прохожий",
           "Военная радиосвязь", "Полицейский отчёт"),
    "es": ("Radio", "Policía", "Agente", "Operador", "Control aéreo", "Letra", "Transeúnte",
           "Radio militar", "Informe policial"),
    "pt-BR": ("Rádio", "Polícia", "Policial", "Despachante", "Controle aéreo", "Letra", "Transeunte",
              "Rádio militar", "Relatório policial"),
    "fr": ("Radio", "Police", "Agent", "Opérateur", "Contrôle aérien", "Paroles", "Passant",
           "Radio militaire", "Rapport de police"),
    "de": ("Radio", "Polizei", "Beamter", "Disponent", "Flugkontrolle", "Songtext", "Passant",
           "Militärfunk", "Polizeibericht"),
    "it": ("Radio", "Polizia", "Agente", "Operatore", "Coordinamento aereo", "Testo", "Passante",
           "Radio militare", "Rapporto di polizia"),
    "pl": ("Radio", "Policja", "Funkcjonariusz", "Dyspozytor", "Kontrola lotnicza", "Tekst piosenki",
           "Przechodzień", "Radio wojskowe", "Raport policyjny"),
}


def radio_music_state(ns: int) -> dict:
    return {
        "ns": ns, "track": 0x019DE834, "clock": 15.0, "length": 183.14004,
        "station": ns, "tuned": ns, "on": 1, "started": 1, "retune": 0, "tick": 1,
        "posok": 0, "camok": 0, "playing": [],
    }


NPC_STATE = {
    "ns": 0xF3992334, "track": 0, "clock": -1, "length": -1,
    "station": 0xF3992334, "tuned": 0xF3992334, "on": 1, "started": 1,
    "retune": 0, "tick": 1, "posok": 0, "camok": 0, "playing": [],
}

# Radio host line (query low bits = station stream 0x007e6f88, non-spatial)
# and a music track event resolved through the catalog probe map.
RADIO_MUSIC_EVENTS = [
    {"seq": 1083, "voice": 629037996, "partial": 236788879, "take": 1,
     "query": 2287123414, "serial": 0, "dist": 0.7,
     "sx": -2352.0, "sy": -5534.0, "sz": 7.0},
    {"seq": 1084, "voice": 803581780, "partial": 236787868, "take": 1,
     "query": 0x007E6F88, "serial": 0, "dist": -1.0,
     "sx": 0.0, "sy": 0.0, "sz": 0.0},
]

# Nearby pedestrian line: the first cue is suppressed by the short-line rule,
# the second cue (>= 3 s in) is the first visible NPC caption.
NPC_EVENTS = [
    {"seq": 3001, "voice": 2006035318, "partial": 1046023135, "take": 1,
     "query": 0, "serial": 0, "dist": 0.7,
     "sx": -2352.0, "sy": -5534.0, "sz": 7.0},
]

# Real AudioProbe lookup/play pair (police dispatch stream) taken from a
# GtaSub-Native probe session; resolves to a radio dispatch line.
POLICE_LOOKUP_EVENTS = [
    {"ev": "lookup", "tick": 211,
     "h": [1413563457, 4278321153, 740, 44416, 3758384707, 3759516690,
           4007317940, 4294636344, 2147555744, 905969666],
     "hash": 1204992047, "idx": 201, "act": 0, "rva": 70977293},
    {"ev": "play", "tick": 214,
     "h": [1413563457, 4278321153, 740, 44416, 3758384707, 3759516690,
           4007317940, 4294636344, 2147555744, 905969666],
     "hash": 1204992047, "idx": 201, "ch": 233, "cbank": 423, "cidx": 201,
     "pos": 916, "rate": 48000, "chn": 1, "age": 3, "st": 65792},
]


# Real AudioProbe session capture (2026-12-29): the non-spatial police-radio
# dispatch voice reports partial=0 with query=stream; AudioProbe logs the
# matching lookup (act=0) but never a "play" event, so the speech event itself
# must drive the caption.
DISPATCH_LOOKUP = {
    "ev": "lookup", "tick": 35,
    "h": [1413563457, 4278321153, 1856, 66832, 2147623083, 2147897892,
          2424972267, 2684311186, 3221296400, 905969666],
    "hash": 1954592805, "idx": 1166, "act": 0, "rva": 70977293,
}
DISPATCH_SPEECH = {
    "seq": 9001, "voice": 2061474576, "partial": 0, "take": 1,
    "query": 1954592805, "serial": 0, "dist": -1.0,
    "sx": 0.0, "sy": 0.0, "sz": 0.0,
}
DISPATCH_NEEDLE = "嫌犯体型魁梧"

# Fallback without any lookup record: stream 0x00b312ca is resolved straight
# from the subtitle pack (audio_23713000_00b312ca).
DISPATCH_ONLY_SPEECH = {
    "seq": 9002, "voice": 2061474576, "partial": 0, "take": 1,
    "query": 1622348490, "serial": 0, "dist": -1.0,
    "sx": 0.0, "sy": 0.0, "sz": 0.0,
}
DISPATCH_FALLBACK_NEEDLE = "嫌犯年龄60多岁"


def append_lines(path: Path, records) -> None:
    with path.open("a", encoding="utf-8", newline="\n") as stream:
        for record in records:
            stream.write(json.dumps(record, ensure_ascii=False) + "\n")
        stream.flush()


def read_queue(path: Path) -> list[dict]:
    if not path.is_file():
        return []
    records = []
    for line in path.read_text("utf-8", errors="replace").splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            records.append(json.loads(line))
        except ValueError:
            continue
    return records


def wait_kinds(queue: Path, wanted: set[str], timeout: float) -> set[str]:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        kinds = {r.get("kind") for r in read_queue(queue)}
        if wanted <= kinds:
            return kinds
        time.sleep(0.15)
    return {r.get("kind") for r in read_queue(queue)}


def wait_text(queue: Path, needle: str, timeout: float) -> bool:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if any(needle in str(r.get("text") or "") for r in read_queue(queue)):
            return True
        time.sleep(0.15)
    return False


def wait_record(queue: Path, predicate, timeout: float, description: str) -> dict:
    """Waits for a queued caption matching predicate; raises with the queue tail."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        for record in read_queue(queue):
            if predicate(record):
                return record
        time.sleep(0.15)
    tail = read_queue(queue)[-8:]
    raise AssertionError(f"timed out waiting for {description}; queue tail={tail!r}")


def write_config(path: Path, locale: str | None, extra: str = "") -> None:
    """Writes a minimal config.ini fixture; locale=None omits the locale key."""
    lines = ["; fixture configuration for caption source labels", "[settings]", "enabled=1", "bridge=1"]
    if locale is not None:
        lines.append(f"locale={locale}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n" + extra, encoding="utf-8", newline="\n")


def bump_mtime(path: Path, seconds: float = 2.0) -> None:
    """Moves mtime forward so the worker's mtime cache must notice a rewrite."""
    stat = path.stat()
    os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns + int(seconds * 1_000_000_000)))


def link_assets(destination: Path) -> None:
    """Builds a private worker_assets root sharing the repo assets.

    Files are hard-linked when possible (probes only read them), so a locale
    test gets its own root/config.ini without copying the ~300 MB caption
    pack; a real copy is the fallback when the work directory is on another
    volume.
    """
    destination.mkdir(parents=True, exist_ok=True)
    for name in ASSET_FILES:
        target = destination / name
        if target.exists():
            target.unlink()
        try:
            os.link(ASSETS / name, target)
        except OSError:
            shutil.copy2(ASSETS / name, target)


# ---------------------------------------------------------------------------
# Localized source labels: table, locale mapping, config.ini and label rules
# ---------------------------------------------------------------------------

def check_label_tables() -> None:
    assert tuple(worker.SOURCE_LABELS) == tuple(EXPECTED_LABELS), (
        "SOURCE_LABELS languages changed: " + repr(list(worker.SOURCE_LABELS)))
    for language, row in EXPECTED_LABELS.items():
        labels = worker.SOURCE_LABELS[language]
        assert set(labels) == set(LABEL_KEYS), f"{language}: label keys {sorted(labels)}"
        assert tuple(labels[key] for key in LABEL_KEYS) == row, (
            f"{language}: unexpected source labels {labels!r}")
        assert all(str(value).strip() for value in labels.values()), f"{language}: empty label"
    print("LABEL_TABLE_OK", len(EXPECTED_LABELS), "languages x", len(LABEL_KEYS), "keys")


def check_locale_mapping() -> None:
    cases = {
        "zh-Hans": "zh-Hans", "zh-Hans-CN": "zh-Hans", "zh-CN": "zh-Hans", "zh-SG": "zh-Hans",
        "zh": "zh-Hans", "zh_Hans": "zh-Hans",
        "zh-Hant": "zh-Hant", "zh-Hant-TW": "zh-Hant", "zh-TW": "zh-Hant", "zh-HK": "zh-Hant",
        "zh-MO": "zh-Hant", "zh_Hant": "zh-Hant", "ZH-tw": "zh-Hant",
        "en": "en", "en-US": "en", "EN_gb": "en",
        "ja": "ja", "ja-JP": "ja", "ko-KR": "ko", "ru-RU": "ru", "es-419": "es",
        "pt": "pt-BR", "pt-BR": "pt-BR", "pt-PT": "pt-BR",
        "fr-FR": "fr", "de-DE": "de", "it-IT": "it", "pl-PL": "pl",
        "  ko  ": "ko",
    }
    for tag, expected in cases.items():
        actual = worker.label_language_for_locale(tag)
        assert actual == expected, f"locale {tag!r} -> {actual!r}, expected {expected!r}"
    assert worker.label_language_for_locale("") == "zh-Hans"
    assert worker.label_language_for_locale("   ") == "zh-Hans"
    assert worker.label_language_for_locale("xx-YY") == "en"
    assert worker.label_language_for_locale("zz") == "en"
    assert worker.label_language_for_locale("xx", default="ja") == "en"
    print("LOCALE_MAPPING_OK", len(cases), "tags")


def check_config_reading(work: Path) -> None:
    base = work / "unit" / "config"
    root = base / "worker_assets"
    root.mkdir(parents=True, exist_ok=True)
    config = base / "config.ini"

    # No config.ini / no locale key -> zh-Hans (pre-localization behaviour).
    missing = worker.SourceLabels(config)
    assert missing.language == "zh-Hans" and missing.labels["music"] == "歌词"
    assert worker.read_config_locale(config) == ""

    write_config(config, "ko")
    labels = worker.SourceLabels(config)
    assert labels.language == "ko" and labels.labels["music"] == "가사"
    assert worker.read_config_locale(config) == "ko"

    # Same mtime_ns and size -> cached: the file is not re-parsed, even though
    # its bytes now say something else.
    stat = config.stat()
    original = config.read_bytes()
    same_size = original.replace(b"locale=ko", b"locale=en")
    assert len(same_size) == len(original)
    config.write_bytes(same_size)
    os.utime(config, ns=(stat.st_atime_ns, stat.st_mtime_ns))
    assert labels.refresh() is False, "unchanged mtime/size must keep the cached language"
    assert labels.language == "ko"

    # Rewriting config.ini (mtime changes) applies on the next refresh/tick.
    write_config(config, "en")
    bump_mtime(config, 2.0)
    assert labels.refresh() is True and labels.language == "en"
    assert labels.refresh() is False
    assert labels.labels["music"] == "Lyrics" and labels.label("npc") == "Passerby"

    # zh-TW is Traditional Chinese; values are trimmed.
    write_config(config, "  zh-TW  ")
    bump_mtime(config, 2.0)
    assert labels.refresh() is True and labels.language == "zh-Hant"

    # Realistic file: BOM, comments, other sections, spaces and quotes.
    config.write_text(
        "\ufeff; comment line\n[other]\nlocale=ko\n[settings]\nenabled=1\n"
        'locale = "ja-JP"  \nbridge=1\n[update]\nproxy=\n',
        encoding="utf-8", newline="\n")
    bump_mtime(config, 2.0)
    assert worker.read_config_locale(config) == "ja-JP"
    assert labels.refresh() is True and labels.language == "ja"

    # Missing locale key -> zh-Hans; unknown locale -> en.
    write_config(config, None)
    bump_mtime(config, 2.0)
    assert labels.refresh() is True and labels.language == "zh-Hans"
    write_config(config, "xx-YY")
    bump_mtime(config, 2.0)
    assert labels.refresh() is True and labels.language == "en"

    # Removing config.ini falls back to zh-Hans; an appearing file is picked up.
    config.unlink()
    assert labels.refresh() is True and labels.language == "zh-Hans"
    write_config(config, "ja")
    assert labels.refresh() is True and labels.language == "ja"

    # UTF-16 config.ini (written with a BOM) is parsed too.
    config.write_bytes("[settings]\r\nlocale=pl\r\n".encode("utf-16"))
    assert worker.read_config_locale(config) == "pl"

    # Explicit --locale overrides win over config.ini for the worker lifetime.
    write_config(config, "ko")
    labels = worker.SourceLabels(config)
    assert labels.language == "ko"
    override = worker.SourceLabels(config, "pt")
    assert override.language == "pt-BR" and override.labels["music"] == "Letra"
    write_config(config, "zh-Hant")
    bump_mtime(config, 2.0)
    assert override.refresh() is False and override.language == "pt-BR"
    assert worker.SourceLabels(config, "xx").language == "en"
    # "auto" (or empty) follows config.ini like the default.
    auto = worker.SourceLabels(config, "auto")
    assert auto.language == "zh-Hant"
    write_config(config, "ko")
    bump_mtime(config, 2.0)
    assert auto.refresh() is True and auto.language == "ko"
    print("CONFIG_LOCALE_READING_OK")


def check_speaker_rules() -> None:
    zh = worker.SOURCE_LABELS["zh-Hans"]
    zht = worker.SOURCE_LABELS["zh-Hant"]
    en = worker.SOURCE_LABELS["en"]
    ko = worker.SOURCE_LABELS["ko"]
    ru = worker.SOURCE_LABELS["ru"]

    def speaker(kind: str, cap: dict, labels: dict) -> str:
        return worker.caption_speaker(kind, cap, labels)

    # radio: station names are preserved verbatim; unlabelled lines localize.
    assert speaker("radio", {"speaker": "Afrobank FM"}, ko) == "Afrobank FM"
    assert speaker("broadcast", {"speaker": "Afrobank FM"}, en) == "Afrobank FM"
    assert speaker("radio", {}, zh) == "电台"
    assert speaker("radio", {"speaker": "   "}, en) == "Radio"
    assert speaker("radio", {"speaker": "Afrobank FM", "speaker_role": "officer"}, ru) == "Afrobank FM"

    # music: always the localized lyrics label.
    assert speaker("music", {"speaker": "Anything"}, ko) == "가사"
    assert speaker("song", {}, en) == "Lyrics"
    assert speaker("lyrics", {}, zh) == "歌词"

    # npc / speech fallback / unknown kinds: keep a speaker, else "passerby".
    assert speaker("npc", {}, zh) == "路人"
    assert speaker("npc", {"speaker": "雪莉"}, ko) == "雪莉"
    assert speaker("speech", {}, ko) == "행인"
    assert speaker("speech", {"speaker": "雪莉"}, en) == "雪莉"
    assert speaker("dialogue", {"speaker": "雪莉"}, en) == "雪莉"
    assert speaker("speech_npc", {}, zht) == "路人"
    assert speaker("unknown_kind", {}, ru) == "Прохожий"
    assert speaker("unknown_kind", {"speaker": "雪莉"}, ru) == "雪莉"

    # police: speaker_role wins; Chinese role words are mapped back to a role;
    # otherwise the localized police fallback.  No Chinese role word leaks into
    # another language.
    for role in ("officer", "dispatcher", "air_dispatch"):
        for labels in (zh, zht, en, ko, ru):
            assert speaker("police", {"speaker_role": role}, labels) == labels[role], role
    legacy_words = {
        "警员": "officer", "警員": "officer",
        "调度员": "dispatcher", "調度員": "dispatcher",
        "空中调度": "air_dispatch", "空中調度": "air_dispatch",
        "警察": "police_fallback",
    }
    for language, labels in worker.SOURCE_LABELS.items():
        if language.startswith("zh"):
            continue
        # Every Chinese role word maps to that language's label, so a raw
        # Chinese role name never leaks into another language's captions.
        for word, key in legacy_words.items():
            actual = speaker("police", {"speaker": word}, labels)
            assert actual == labels[key], f"{language}: {word!r} -> {actual!r}, expected {labels[key]!r}"
    assert speaker("police", {}, zh) == "警察"
    assert speaker("police", {"speaker": "", "speaker_role": ""}, en) == "Police"
    assert speaker("police", {"speaker": "警员", "speaker_role": "dispatcher"}, ko) == "상황실"
    assert speaker("police", {"speaker_role": "detective"}, ru) == "Полиция"
    assert speaker("police_radio", {"speaker_role": "officer"}, en) == "Officer"
    assert speaker("dispatch", {"speaker": "调度员"}, ko) == "상황실"
    assert speaker("emergency", {}, zht) == "警察"

    # military and police_report: kind aliases map to their own label, with an
    # explicit speaker preserved.
    for alias in ("military", "military_radio", "mile_zero", "milezero", "base", "base_radio"):
        assert speaker(alias, {}, ko) == "군용 무선", alias
        assert speaker(alias, {"speaker": "Base 1"}, en) == "Base 1", alias
    for alias in ("police_report", "police_report_supplement", "report", "police_extra",
                  "police_supplement"):
        assert speaker(alias, {}, ru) == "Полицейский отчёт", alias
        assert speaker(alias, {"speaker": "News"}, zh) == "News", alias
    # Unknown kinds must not silently become military / police_report labels.
    assert speaker("military_archive", {}, en) == "Passerby"
    assert speaker("police_report_extra", {}, en) == "Passerby"
    print("SPEAKER_RULES_OK")


class FakeSpeech:
    def __init__(self, caps, radio=None):
        self._caps = caps
        self._radio = radio

    def captions(self, timestamp):
        return list(self._caps)

    def radio_caption(self, timestamp):
        return self._radio

    def close(self):
        pass


class FakeMusic:
    def __init__(self, snapshot):
        self._snapshot = snapshot

    def snapshot(self, now_us=None):
        return self._snapshot

    def close(self):
        pass


def make_fake_bridge(base: Path, caps, radio, music, locale_override: str = ""):
    """A Bridge wired to fake probes so tick() can be driven deterministically."""
    root = base / "worker_assets"
    root.mkdir(parents=True, exist_ok=True)
    bridge = object.__new__(worker.Bridge)
    bridge.root = root.resolve()
    bridge.state = (base / "AudioProbe.state").resolve()
    bridge.queue = (base / "caption_queue.jsonl").resolve()
    bridge.source = worker.SourceLabels(base / "config.ini", locale_override)
    bridge.speech = FakeSpeech(caps, radio)
    bridge.music = FakeMusic(music)
    bridge.seen = {}
    bridge.ticks = 0
    bridge.counts = {}
    bridge.errors = 0
    bridge.queue_announced = True
    return bridge


def check_dynamic_label_switch(work: Path) -> None:
    """Config.ini locale changes relabel live captions on the very next tick."""
    base = work / "unit" / "switch"
    config = base / "config.ini"
    queue = base / "caption_queue.jsonl"
    music_text = "歌词标题"
    caps = [
        {"source_kind": "npc", "translation": "你好", "audio_id": "npc-1", "cue_start_seconds": 1.0},
        {"source_kind": "police", "translation": "站住", "audio_id": "police-1",
         "speaker": "", "speaker_role": "dispatcher", "cue_start_seconds": 2.0},
        {"source_kind": "military", "translation": "基地呼叫", "audio_id": "mil-1",
         "cue_start_seconds": 3.0},
        {"source_kind": "police_report", "translation": "报道内容", "audio_id": "report-1",
         "speaker": "新闻台", "cue_start_seconds": 4.0},
    ]
    radio = {"source_kind": "radio", "translation": "广播内容", "audio_id": "radio-1",
             "speaker": "", "cue_start_seconds": 5.0}
    music = {
        "audio_id": "0123abcd", "current_index": 1, "position_seconds": 10.0,
        "cues": [{"index": 0, "end_seconds": 9.0, "translation": "上一句"},
                 {"index": 1, "end_seconds": 40.0, "translation": music_text}],
    }
    write_config(config, "zh-Hans")
    bridge = make_fake_bridge(base, caps, radio, music)

    def latest() -> dict[str, dict]:
        return {record.get("kind"): record for record in read_queue(queue)}

    bridge.tick()
    first = latest()
    assert set(first) == {"npc", "police", "radio", "military", "police_report", "music"}, first
    assert {kind: first[kind]["speaker"] for kind in first} == {
        "npc": "路人", "police": "调度员", "radio": "电台", "military": "军用无线电",
        "police_report": "新闻台", "music": "歌词",
    }, first
    assert first["music"]["text"] == music_text
    assert len(read_queue(queue)) == 6

    # A second tick without a config change is still suppressed as a replay.
    bridge.tick()
    assert len(read_queue(queue)) == 6

    # Rewrite config.ini to Korean (new mtime): the next tick re-sends every live
    # caption with Korean labels, including the radio fallback and lyrics.
    write_config(config, "ko")
    bump_mtime(config, 2.0)
    bridge.tick()
    korean = latest()
    assert {kind: korean[kind]["speaker"] for kind in korean} == {
        "npc": "행인", "police": "상황실", "radio": "라디오", "military": "군용 무선",
        "police_report": "新闻台", "music": "가사",
    }, korean
    assert len(read_queue(queue)) == 12

    # English.
    write_config(config, "en")
    bump_mtime(config, 2.0)
    bridge.tick()
    english = latest()
    assert {kind: english[kind]["speaker"] for kind in english} == {
        "npc": "Passerby", "police": "Dispatcher", "radio": "Radio",
        "military": "Military radio", "police_report": "新闻台", "music": "Lyrics",
    }, english
    assert len(read_queue(queue)) == 18

    # Back to zh-Hans: must re-send again even though this exact label/digest
    # was already queued earlier for the same cues.
    write_config(config, "zh-Hans")
    bump_mtime(config, 2.0)
    bridge.tick()
    back = latest()
    assert {kind: back[kind]["speaker"] for kind in back} == {
        "npc": "路人", "police": "调度员", "radio": "电台", "military": "军用无线电",
        "police_report": "新闻台", "music": "歌词",
    }, back
    assert len(read_queue(queue)) == 24

    # An explicit --locale override ignores later config.ini changes.
    override_base = work / "unit" / "switch-override"
    override_config = override_base / "config.ini"
    write_config(override_config, "zh-Hans")
    override_bridge = make_fake_bridge(override_base, caps, radio, music, locale_override="ru")
    override_bridge.tick()
    override_records = read_queue(override_base / "caption_queue.jsonl")
    override_latest = {record["kind"]: record["speaker"] for record in override_records}
    assert override_latest == {
        "npc": "Прохожий", "police": "Диспетчер", "radio": "Радио",
        "military": "Военная радиосвязь", "police_report": "新闻台", "music": "Текст песни",
    }, override_latest
    write_config(override_config, "ko")
    bump_mtime(override_config, 2.0)
    override_bridge.tick()
    assert len(read_queue(override_base / "caption_queue.jsonl")) == 6, (
        "an explicit --locale override must ignore config.ini locale changes")
    print("DYNAMIC_LABEL_SWITCH_OK")


# ---------------------------------------------------------------------------
# End-to-end worker runs: --locale override and config.ini language switching
# ---------------------------------------------------------------------------

def check_session_labels(records: list[dict], language: str) -> None:
    """Checks the four wired caption kinds produced by a full probe session."""
    labels = worker.SOURCE_LABELS[language]
    radio = [r for r in records if r.get("kind") == "radio"]
    assert radio and all(r.get("speaker") == "Afrobank FM" for r in radio), (
        f"{language}: radio station speaker lost: {[r.get('speaker') for r in radio]!r}")
    for kind, key in (("music", "music"), ("npc", "npc")):
        matched = [r for r in records if r.get("kind") == kind]
        assert matched, f"{language}: no {kind} caption"
        assert all(r.get("speaker") == labels[key] for r in matched), (
            f"{language}: unexpected {kind} speaker {[r.get('speaker') for r in matched]!r}")
    police = [r for r in records if r.get("kind") == "police"]
    for needle, key in (("好了，把手举起来。", "officer"), (DISPATCH_NEEDLE, "dispatcher")):
        matched = [r for r in police if needle in str(r.get("text") or "")]
        assert matched, f"{language}: no police caption containing {needle!r}"
        assert all(r.get("speaker") == labels[key] for r in matched), (
            f"{language}: unexpected speaker for police caption {needle!r}: "
            + repr([r.get("speaker") for r in matched]))


def run_worker_session(python: str, directory: Path, root: Path, locale: str | None = None,
                       timeout: float = 10.0) -> list[dict]:
    """Runs a full worker session (radio/music, NPC and police) and returns its queue."""
    directory.mkdir(parents=True, exist_ok=True)
    state = directory / "AudioProbe.state"
    speech = directory / "AudioProbe.speech"
    lookups = directory / "AudioProbe.lookups"
    queue = directory / "caption_queue.jsonl"
    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")
    command = [python, str(WORKER), "--root", str(root), "--state", str(state), "--queue", str(queue)]
    if locale:
        command += ["--locale", locale]
    process = subprocess.Popen(
        command, cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        encoding="utf-8", errors="replace")
    try:
        time.sleep(1.2)
        append_lines(speech, RADIO_MUSIC_EVENTS)
        state.write_text(json.dumps(radio_music_state(0xF3992334)), encoding="utf-8")
        kinds = wait_kinds(queue, {"music", "radio"}, timeout)
        if not {"music", "radio"} <= kinds:
            raise AssertionError(
                f"missing music/radio caption (locale={locale}); kinds={sorted(k for k in kinds if k)}")
        state.write_text(json.dumps(NPC_STATE), encoding="utf-8")
        time.sleep(0.3)
        append_lines(speech, NPC_EVENTS)
        kinds = wait_kinds(queue, {"npc"}, timeout)
        if "npc" not in kinds:
            raise AssertionError(f"missing npc caption (locale={locale}); kinds={sorted(k for k in kinds if k)}")
        append_lines(lookups, POLICE_LOOKUP_EVENTS)
        kinds = wait_kinds(queue, {"police"}, timeout)
        if "police" not in kinds:
            raise AssertionError(
                f"missing police caption (locale={locale}); kinds={sorted(k for k in kinds if k)}")
        append_lines(lookups, [DISPATCH_LOOKUP])
        append_lines(speech, [DISPATCH_SPEECH])
        if not wait_text(queue, DISPATCH_NEEDLE, timeout):
            raise AssertionError(f"missing dispatch caption (locale={locale})")
    finally:
        process.terminate()
        try:
            out, err = process.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            out, err = process.communicate()
    return read_queue(queue)


def check_locale_override(python: str, work: Path) -> None:
    """--locale overrides the repo config.ini (zh-Hans) for a running worker."""
    for language, tag in (("ru", "ru-RU"), ("zh-Hant", "zh-TW")):
        records = run_worker_session(python, work / f"override-{language}", ASSETS, locale=tag)
        check_session_labels(records, language)
        print(f"LABEL_LOCALE_OVERRIDE_OK {tag} -> {language}")


def check_config_locale_switch(python: str, work: Path) -> None:
    """The worker follows <root>/../config.ini and relabels captions live.

    The music station stays tuned for the whole run (only its state mtime is
    refreshed) so the probe keeps reporting the same lyric line while
    config.ini changes underneath it; NPC speech and police dispatch are then
    added in the language that is active at that moment.
    """
    base = work / "config-switch"
    root = base / "worker_assets"
    link_assets(root)
    config = base / "config.ini"
    write_config(config, "zh-Hans")
    state = base / "AudioProbe.state"
    speech = base / "AudioProbe.speech"
    lookups = base / "AudioProbe.lookups"
    queue = base / "caption_queue.jsonl"
    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")
    process = subprocess.Popen(
        [python, str(WORKER), "--root", str(root), "--state", str(state), "--queue", str(queue)],
        cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        encoding="utf-8", errors="replace")
    try:
        first_music = wait_record(
            queue,
            lambda r: r.get("kind") == "music" and r.get("speaker") == "歌词",
            10.0, "zh-Hans lyrics label from config.ini")
        music_text = str(first_music.get("text") or "")
        assert music_text, "music caption without text"
        print("LABEL_CONFIG_INITIAL_OK zh-Hans")

        # Switch the translation language: rewrite config.ini (new mtime) while
        # the worker is running.  The next tick must re-send the live lyrics.
        write_config(config, "ko")
        bump_mtime(config, 2.0)
        state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
        wait_record(
            queue,
            lambda r: (r.get("kind") == "music" and r.get("speaker") == "가사"
                       and music_text in str(r.get("text") or "")),
            10.0, "Korean music label after rewriting config.ini")
        print("LABEL_CONFIG_SWITCH_MUSIC_OK zh-Hans -> ko")

        # New NPC speech and police dispatch after the switch are Korean too.
        append_lines(speech, NPC_EVENTS)
        wait_record(queue, lambda r: r.get("kind") == "npc" and r.get("speaker") == "행인",
                    10.0, "Korean passerby label for a fresh NPC caption")
        append_lines(lookups, [DISPATCH_LOOKUP])
        append_lines(speech, [DISPATCH_SPEECH])
        wait_record(
            queue,
            lambda r: (r.get("kind") == "police" and r.get("speaker") == "상황실"
                       and DISPATCH_NEEDLE in str(r.get("text") or "")),
            8.0, "Korean dispatcher label for a fresh dispatch caption")
        print("LABEL_CONFIG_SWITCH_KO_OK")

        # Second switch: English.
        write_config(config, "en")
        bump_mtime(config, 2.0)
        state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
        wait_record(
            queue,
            lambda r: (r.get("kind") == "music" and r.get("speaker") == "Lyrics"
                       and music_text in str(r.get("text") or "")),
            10.0, "English music label after rewriting config.ini")
        append_lines(lookups, POLICE_LOOKUP_EVENTS)
        wait_record(
            queue,
            lambda r: (r.get("kind") == "police" and r.get("speaker") == "Officer"
                       and "好了，把手举起来。" in str(r.get("text") or "")),
            8.0, "English officer label for a fresh police caption")
        append_lines(speech, [DISPATCH_ONLY_SPEECH])
        wait_record(
            queue,
            lambda r: (r.get("kind") == "police" and r.get("speaker") == "Dispatcher"
                       and DISPATCH_FALLBACK_NEEDLE in str(r.get("text") or "")),
            8.0, "English dispatcher label for a fresh pack-fallback dispatch caption")
        print("LABEL_CONFIG_SWITCH_EN_OK")
    finally:
        process.terminate()
        try:
            out, err = process.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            out, err = process.communicate()
    records = read_queue(queue)
    assert all(r.get("speaker") == "행인" for r in records if r.get("kind") == "npc"), (
        "Korean NPC captions must use the Korean passerby label: "
        + repr([r.get("speaker") for r in records if r.get("kind") == "npc"]))
    speakers = [(r.get("kind"), r.get("speaker")) for r in records if r.get("kind") in ("music", "police")]
    assert ("music", "歌词") in speakers and ("music", "가사") in speakers and ("music", "Lyrics") in speakers, speakers
    assert ("police", "상황실") in speakers and ("police", "Officer") in speakers, speakers
    assert ("police", "Dispatcher") in speakers, speakers
    print("LABEL_CONFIG_SWITCH_OK", len(records))


# ---------------------------------------------------------------------------
# Bundle zipapp smoke test
# ---------------------------------------------------------------------------

def run_bundle_smoke(python: str, work: Path) -> None:
    """Runs the zipapp worker the way a 6Mods/OpenSix install must run it.

    Those managers skip every .py file, so only worker_assets/worker_bundle.txt
    and the bundled Python runtime are available on disk.  The bundle runs on a
    private root whose config.ini selects Japanese, proving the zipapp still
    reads <root>/../config.ini for the localized source labels.
    """
    root = work / "bundle"
    root.mkdir(parents=True, exist_ok=True)
    bundle = root / "worker_bundle.txt"
    bundled_python = REPO / "runtime" / "python.exe"
    builder_python = bundled_python if bundled_python.is_file() else Path(sys.executable)
    subprocess.run([str(builder_python), str(BUNDLE_BUILDER), "--root", str(REPO),
                    "--output", str(bundle)],
                   check=True, capture_output=True, text=True)
    assets = work / "bundle-root" / "worker_assets"
    link_assets(assets)
    write_config(assets.parent / "config.ini", "ja")
    state = root / "AudioProbe.state"
    speech = root / "AudioProbe.speech"
    lookups = root / "AudioProbe.lookups"
    queue = root / "caption_queue.jsonl"
    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")
    worker_process = subprocess.Popen(
        [python, str(bundle), "--root", str(assets), "--state", str(state), "--queue", str(queue)],
        cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        encoding="utf-8", errors="replace")
    try:
        time.sleep(1.2)
        append_lines(speech, RADIO_MUSIC_EVENTS)
        state.write_text(json.dumps(radio_music_state(0xF3992334)), encoding="utf-8")
        kinds = wait_kinds(queue, {"music", "radio"}, 10.0)
        if not {"music", "radio"} <= kinds:
            raise AssertionError(f"missing music/radio caption from the worker bundle; kinds={sorted(k for k in kinds if k)}")
        append_lines(lookups, [DISPATCH_LOOKUP])
        append_lines(speech, [DISPATCH_SPEECH])
        if not wait_text(queue, DISPATCH_NEEDLE, 8.0):
            raise AssertionError("missing dispatch caption from the worker bundle")
    finally:
        worker_process.terminate()
        try:
            out, err = worker_process.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            worker_process.kill()
            out, err = worker_process.communicate()
    records = read_queue(queue)
    labels = worker.SOURCE_LABELS["ja"]
    assert any(r.get("kind") == "radio" and r.get("speaker") == "Afrobank FM" for r in records), (
        "worker bundle lost the radio speaker label")
    assert any(r.get("kind") == "music" and r.get("speaker") == labels["music"] for r in records), (
        "worker bundle did not localize the lyrics label from config.ini: "
        + repr([r.get("speaker") for r in records if r.get("kind") == "music"]))
    assert any(r.get("kind") == "police" and r.get("speaker") == labels["dispatcher"]
               and DISPATCH_NEEDLE in str(r.get("text") or "") for r in records), (
        "worker bundle lost the localized dispatch caption: "
        + repr([(r.get("kind"), r.get("speaker")) for r in records]))
    if err.strip():
        print("bundle worker stderr:", err.strip()[:500])
    print("BRIDGE_WORKER_BUNDLE_TEST_OK", len(records))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--python", default=sys.executable)
    parser.add_argument("--work", type=Path, default=REPO / ".temp" / "bridge-test")
    args = parser.parse_args()

    for name in ASSET_FILES:
        if not (ASSETS / name).is_file():
            print(f"missing worker asset: {ASSETS / name}", file=sys.stderr)
            return 1

    work = args.work
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)

    # Pure label checks (no probe assets needed).  The in-process tick test
    # would otherwise print every emit/heartbeat line; keep the test output
    # focused on the worker subprocess stderr printed below.
    original_log = worker.log
    worker.log = lambda message: None
    try:
        check_label_tables()
        check_locale_mapping()
        check_config_reading(work)
        check_speaker_rules()
        check_dynamic_label_switch(work)
    finally:
        worker.log = original_log

    state = work / "AudioProbe.state"
    speech = work / "AudioProbe.speech"
    lookups = work / "AudioProbe.lookups"
    queue = work / "caption_queue.jsonl"

    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")

    worker_process = subprocess.Popen(
        [args.python, str(WORKER), "--root", str(ASSETS), "--state", str(state), "--queue", str(queue)],
        cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        encoding="utf-8", errors="replace")
    try:
        time.sleep(1.5)
        append_lines(speech, RADIO_MUSIC_EVENTS)
        state.write_text(json.dumps(radio_music_state(0xF3992334)), encoding="utf-8")
        kinds = wait_kinds(queue, {"music", "radio"}, 8.0)
        if not {"music", "radio"} <= kinds:
            raise AssertionError(f"missing music/radio caption; kinds={sorted(k for k in kinds if k)}")

        state.write_text(json.dumps(NPC_STATE), encoding="utf-8")
        time.sleep(0.3)
        append_lines(speech, NPC_EVENTS)
        kinds = wait_kinds(queue, {"npc"}, 10.0)
        if "npc" not in kinds:
            raise AssertionError(f"missing npc caption; kinds={sorted(k for k in kinds if k)}")

        append_lines(lookups, POLICE_LOOKUP_EVENTS)
        kinds = wait_kinds(queue, {"police"}, 8.0)
        if "police" not in kinds:
            raise AssertionError(f"missing police caption; kinds={sorted(k for k in kinds if k)}")

        # Non-spatial police-radio dispatch line: lookup (act=0) + speech event
        # with partial=0. Must still produce a caption.
        append_lines(lookups, [DISPATCH_LOOKUP])
        append_lines(speech, [DISPATCH_SPEECH])
        if not wait_text(queue, DISPATCH_NEEDLE, 8.0):
            raise AssertionError("missing dispatch caption resolved from lookup stream")

        # Same, but without any lookup record: pack fallback resolves the stream.
        append_lines(speech, [DISPATCH_ONLY_SPEECH])
        if not wait_text(queue, DISPATCH_FALLBACK_NEEDLE, 8.0):
            raise AssertionError("missing dispatch caption resolved from pack fallback")
    finally:
        worker_process.terminate()
        try:
            out, err = worker_process.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            worker_process.kill()
            out, err = worker_process.communicate()

    records = read_queue(queue)
    for record in records:
        assert record.get("text"), "caption without text"
        assert 1200 <= int(record.get("duration_ms") or 0) <= 12000, "bad duration"
        assert record.get("audio_id"), "caption without audio_id"
        assert record.get("key"), "caption without key"
        assert "speaker" in record, "caption without speaker field"
        assert record.get("speaker"), "caption without a source label"
    # Speaker labels (zh-Hans from config.ini): radio host lines carry the
    # station name, police lines the dispatch role, song lyrics and pedestrian
    # chatter their localized source labels ("歌词" / "路人").  The C++ bridge
    # renders "Speaker: text" from these fields.
    zh = worker.SOURCE_LABELS["zh-Hans"]
    radio_records = [r for r in records if r.get("kind") == "radio"]
    assert radio_records, "no radio caption"
    assert all(r.get("speaker") == "Afrobank FM" for r in radio_records), (
        "unexpected radio speaker: " + repr([r.get("speaker") for r in radio_records]))
    police_records = [r for r in records if r.get("kind") == "police"]
    for needle, expected in (("好了，把手举起来。", zh["officer"]),
                             (DISPATCH_NEEDLE, zh["dispatcher"]),
                             (DISPATCH_FALLBACK_NEEDLE, zh["dispatcher"])):
        matched = [r for r in police_records if needle in str(r.get("text") or "")]
        assert matched and all(r.get("speaker") == expected for r in matched), (
            f"unexpected speaker for police caption {needle!r}: "
            + repr([r.get("speaker") for r in matched]))
    for kind, expected in (("music", zh["music"]), ("npc", zh["npc"])):
        matched = [r for r in records if r.get("kind") == kind]
        assert matched, f"no {kind} caption"
        assert all(r.get("speaker") == expected for r in matched), (
            f"{kind} caption should have speaker {expected!r}: "
            + repr([r.get("speaker") for r in matched]))
    summary = {}
    for record in records:
        summary.setdefault(record["kind"], record["text"][:24])
    print("captions:", len(records), json.dumps(summary, ensure_ascii=False))
    if out.strip():
        print("worker stdout:", out.strip()[:500])
    if err.strip():
        print("worker stderr:", err.strip()[:500])
    check_locale_override(args.python, work)
    check_config_locale_switch(args.python, work)
    run_bundle_smoke(args.python, work)
    print("BRIDGE_WORKER_TEST_OK")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"BRIDGE_WORKER_TEST_FAILED: {exc}", file=sys.stderr)
        raise SystemExit(1)
