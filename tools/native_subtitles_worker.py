#!/usr/bin/env python3
"""Bridge native AudioProbe captions into the game's native subtitle queue.

Audio captions are rendered in the native "Speaker: text" format.  The speaker
is a localized source label (radio station / lyrics / passerby / police role)
that follows the active subtitle language in config.ini; see SOURCE_LABELS.
"""

from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import sys
import time
import traceback
from types import SimpleNamespace

SCRIPT_ROOT = Path(__file__).resolve().parents[1]
if str(SCRIPT_ROOT) not in sys.path:
    sys.path.insert(0, str(SCRIPT_ROOT))

from gamesub.probe_music import ProbeMusic
from gamesub.probe_speech import ProbeSpeech

HEARTBEAT_SEC = 15.0

# ---------------------------------------------------------------------------
# Caption source labels ("Speaker: text")
# ---------------------------------------------------------------------------
# The queue record format is unchanged: the worker writes the localized source
# label into "speaker" and the C++ bridge renders "speaker: text" (overlay and
# native modes).  Labels follow the active subtitle language: [settings] locale
# in <GtaNativeSub>/config.ini, while the worker runs from
# <GtaNativeSub>/worker_assets.  config.ini is stat'ed on every tick, so
# switching the translation language in the panel takes effect on the next
# caption without restarting the worker.  --locale overrides config.ini for
# tests / manual runs (an explicit override always wins over config.ini).
DEFAULT_LABEL_LANGUAGE = "zh-Hans"
UNKNOWN_LOCALE_LANGUAGE = "en"

# Keys: radio_fallback, police_fallback, officer, dispatcher, air_dispatch,
#       music, npc, military, police_report
SOURCE_LABELS: dict[str, dict[str, str]] = {
    "zh-Hans": {
        "radio_fallback": "电台",
        "police_fallback": "警察",
        "officer": "警员",
        "dispatcher": "调度员",
        "air_dispatch": "空中调度",
        "music": "歌词",
        "npc": "路人",
        "military": "军用无线电",
        "police_report": "警务报道",
    },
    "zh-Hant": {
        "radio_fallback": "電台",
        "police_fallback": "警察",
        "officer": "警員",
        "dispatcher": "調度員",
        "air_dispatch": "空中調度",
        "music": "歌詞",
        "npc": "路人",
        "military": "軍用無線電",
        "police_report": "警務報導",
    },
    "en": {
        "radio_fallback": "Radio",
        "police_fallback": "Police",
        "officer": "Officer",
        "dispatcher": "Dispatcher",
        "air_dispatch": "Air dispatch",
        "music": "Lyrics",
        "npc": "Passerby",
        "military": "Military radio",
        "police_report": "Police report",
    },
    "ja": {
        "radio_fallback": "ラジオ",
        "police_fallback": "警察",
        "officer": "警察官",
        "dispatcher": "通信指令員",
        "air_dispatch": "航空管制",
        "music": "歌詞",
        "npc": "通行人",
        "military": "軍用無線",
        "police_report": "警察レポート",
    },
    "ko": {
        "radio_fallback": "라디오",
        "police_fallback": "경찰",
        "officer": "경찰관",
        "dispatcher": "상황실",
        "air_dispatch": "항공 관제",
        "music": "가사",
        "npc": "행인",
        "military": "군용 무선",
        "police_report": "경찰 보고",
    },
    "ru": {
        "radio_fallback": "Радио",
        "police_fallback": "Полиция",
        "officer": "Офицер",
        "dispatcher": "Диспетчер",
        "air_dispatch": "Авиадиспетчер",
        "music": "Текст песни",
        "npc": "Прохожий",
        "military": "Военная радиосвязь",
        "police_report": "Полицейский отчёт",
    },
    "es": {
        "radio_fallback": "Radio",
        "police_fallback": "Policía",
        "officer": "Agente",
        "dispatcher": "Operador",
        "air_dispatch": "Control aéreo",
        "music": "Letra",
        "npc": "Transeúnte",
        "military": "Radio militar",
        "police_report": "Informe policial",
    },
    "pt-BR": {
        "radio_fallback": "Rádio",
        "police_fallback": "Polícia",
        "officer": "Policial",
        "dispatcher": "Despachante",
        "air_dispatch": "Controle aéreo",
        "music": "Letra",
        "npc": "Transeunte",
        "military": "Rádio militar",
        "police_report": "Relatório policial",
    },
    "fr": {
        "radio_fallback": "Radio",
        "police_fallback": "Police",
        "officer": "Agent",
        "dispatcher": "Opérateur",
        "air_dispatch": "Contrôle aérien",
        "music": "Paroles",
        "npc": "Passant",
        "military": "Radio militaire",
        "police_report": "Rapport de police",
    },
    "de": {
        "radio_fallback": "Radio",
        "police_fallback": "Polizei",
        "officer": "Beamter",
        "dispatcher": "Disponent",
        "air_dispatch": "Flugkontrolle",
        "music": "Songtext",
        "npc": "Passant",
        "military": "Militärfunk",
        "police_report": "Polizeibericht",
    },
    "it": {
        "radio_fallback": "Radio",
        "police_fallback": "Polizia",
        "officer": "Agente",
        "dispatcher": "Operatore",
        "air_dispatch": "Coordinamento aereo",
        "music": "Testo",
        "npc": "Passante",
        "military": "Radio militare",
        "police_report": "Rapporto di polizia",
    },
    "pl": {
        "radio_fallback": "Radio",
        "police_fallback": "Policja",
        "officer": "Funkcjonariusz",
        "dispatcher": "Dyspozytor",
        "air_dispatch": "Kontrola lotnicza",
        "music": "Tekst piosenki",
        "npc": "Przechodzień",
        "military": "Radio wojskowe",
        "police_report": "Raport policyjny",
    },
}

# Caption kinds (source_kind / channel / fallback kind) grouped by label rule.
# The aliases mirror CaptionCategoryForKind in src/config.cpp.  military and
# police_report are not produced by the current audio pack, but newer packs
# must not label them as passers-by.  Kinds not listed here (including the
# worker's generic "speech" fallback) use the npc rule.
KIND_LABEL_GROUPS = {
    "radio": "radio",
    "broadcast": "radio",
    "podcast": "radio",
    "radio_host": "radio",
    "music": "music",
    "lyrics": "music",
    "song": "music",
    "npc": "npc",
    "speech_npc": "npc",
    "dialogue": "npc",
    "police": "police",
    "police_radio": "police",
    "dispatch": "police",
    "emergency": "police",
    "military": "military",
    "military_radio": "military",
    "mile_zero": "military",
    "milezero": "military",
    "base": "military",
    "base_radio": "military",
    "police_report": "police_report",
    "police_report_supplement": "police_report",
    "report": "police_report",
    "police_extra": "police_report",
    "police_supplement": "police_report",
}
POLICE_ROLE_LABEL_KEYS = ("officer", "dispatcher", "air_dispatch")
# Chinese role words written by gamesub.probe_speech.SPEAKER_BY_ROLE (and by
# older queue records): map them back to a role before localizing so another
# language never shows Chinese role names.  "警察" is the police fallback.
LEGACY_POLICE_ROLE_WORDS = {
    "警员": "officer",
    "警員": "officer",
    "调度员": "dispatcher",
    "調度員": "dispatcher",
    "空中调度": "air_dispatch",
    "空中調度": "air_dispatch",
    "警察": "police_fallback",
}

CONFIG_FILENAME = "config.ini"
CONFIG_SECTION = "settings"
CONFIG_LOCALE_KEY = "locale"


def now_us() -> int:
    return time.perf_counter_ns() // 1000


def log(message: str) -> None:
    """Worker diagnostics; stdout/stderr is captured in bridge_worker.log."""
    try:
        print(f"[worker {time.strftime('%H:%M:%S')}] {message}", file=sys.stderr, flush=True)
    except Exception:
        pass


def text_of(value: object) -> str:
    if isinstance(value, str):
        return value.strip()
    if isinstance(value, (list, tuple)):
        return " / ".join(str(item).strip() for item in value if str(item).strip())
    return str(value or "").strip()


def normalize_locale(tag: object) -> str:
    """Lowercases a locale tag and normalizes underscores (zh_Hant -> zh-hant)."""
    return str(tag or "").strip().replace("_", "-").lower()


def label_language_for_locale(tag: object, default: str = DEFAULT_LABEL_LANGUAGE) -> str:
    """Maps a subtitle locale tag to a key of SOURCE_LABELS.

    Mirrors UiLanguageForLocale in src/i18n.cpp: zh-TW/zh-HK/zh-MO/zh-Hant ->
    zh-Hant, other zh -> zh-Hans, pt* -> pt-BR, the remaining languages by
    primary tag, and an unknown non-empty tag -> en.  An empty tag keeps
    *default* (zh-Hans for "no config / no locale").
    """
    text = normalize_locale(tag)
    if not text:
        return default
    primary = text.split("-", 1)[0]
    if primary == "zh":
        if "hant" in text or any(region in text for region in ("-tw", "-hk", "-mo")):
            return "zh-Hant"
        return "zh-Hans"
    if primary == "pt":
        return "pt-BR"
    if primary in ("en", "ja", "ko", "ru", "es", "fr", "de", "it", "pl"):
        return primary
    return UNKNOWN_LOCALE_LANGUAGE


def read_config_locale(path: Path) -> str:
    """Returns the raw [settings] locale value from config.ini ("" if unset).

    Parses the small INI subset config.ini uses: [section] headers,
    key=value (first key wins, like GetPrivateProfileString in the plugin),
    ';'/'#' comment lines, optional matching quotes around a value, CRLF/LF,
    and UTF-8 (with or without BOM) or UTF-16 with a BOM.  Unreadable files
    are treated as "no config".
    """
    try:
        raw = path.read_bytes()
    except OSError:
        return ""
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        text = raw.decode("utf-16", errors="replace")
    else:
        text = raw.decode("utf-8-sig", errors="replace")
    section = ""
    for line in text.splitlines():
        line = line.strip()
        if not line or line[0] in ";#":
            continue
        if line.startswith("["):
            end = line.find("]")
            if end > 1:
                section = line[1:end].strip().lower()
            continue
        if section != CONFIG_SECTION or "=" not in line:
            continue
        key, value = line.split("=", 1)
        if key.strip().lower() != CONFIG_LOCALE_KEY:
            continue
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
            value = value[1:-1].strip()
        return value
    return ""


class SourceLabels:
    """Localized caption source labels tracked from config.ini.

    The file is stat'ed on every refresh() and only re-parsed when its
    mtime_ns or size changed.  A non-empty --locale override wins for the whole
    worker lifetime ("auto" or an empty override follows config.ini).
    """

    def __init__(self, config_path: Path, locale_override: str = ""):
        self.config_path = Path(config_path)
        override = str(locale_override or "").strip()
        self.override = "" if override.lower() == "auto" else override
        self.language = DEFAULT_LABEL_LANGUAGE
        self._stat: tuple[int, int] | None = None
        self.refresh(force=True)

    def refresh(self, force: bool = False) -> bool:
        """Re-reads config.ini if it changed; returns True when the language changed."""
        if self.override:
            language = label_language_for_locale(self.override)
            changed = language != self.language
            self.language = language
            return changed
        try:
            stat = self.config_path.stat()
            key = (stat.st_mtime_ns, stat.st_size)
        except OSError:
            key = None
        if not force and key == self._stat:
            return False
        self._stat = key
        raw = read_config_locale(self.config_path) if key is not None else ""
        # No config.ini / no locale key -> zh-Hans (pre-localization behaviour);
        # an explicit but unknown locale falls back to English.
        language = label_language_for_locale(raw) if raw else DEFAULT_LABEL_LANGUAGE
        changed = language != self.language
        self.language = language
        return changed

    @property
    def labels(self) -> dict[str, str]:
        return SOURCE_LABELS[self.language]

    def label(self, key: str) -> str:
        return SOURCE_LABELS[self.language][key]


def caption_speaker(kind: str, cap: dict, labels: dict[str, str]) -> str:
    """Returns the localized "speaker" (source) label for one speech caption."""
    raw_kind = str(kind or "").strip().lower()
    group = KIND_LABEL_GROUPS.get(raw_kind, "")
    speaker = text_of(cap.get("speaker"))
    if group == "radio":
        # Radio host lines carry the station name; only unlabelled radio lines
        # use the localized "Radio" fallback.  Station names are not translated.
        return speaker or labels["radio_fallback"]
    if group == "music":
        return labels["music"]
    if group == "police":
        # Prefer the structured role so each language shows its own role name.
        role = text_of(cap.get("speaker_role"))
        if role in POLICE_ROLE_LABEL_KEYS:
            return labels[role]
        # Older caps only carry the Chinese role word in "speaker"; map it back
        # to a role (or the police fallback) instead of leaking Chinese.
        legacy = LEGACY_POLICE_ROLE_WORDS.get(speaker)
        if legacy == "police_fallback":
            return labels["police_fallback"]
        if legacy in POLICE_ROLE_LABEL_KEYS:
            return labels[legacy]
        return labels["police_fallback"]
    # npc / military / police_report / unknown kinds: keep an explicit speaker
    # (e.g. a named character or base) and otherwise use the category label.
    fallback = group if group in ("military", "police_report") else "npc"
    return speaker or labels[fallback]


class Bridge:
    def __init__(self, root: Path, state: Path, queue: Path, locale_override: str = ""):
        started = time.perf_counter()
        self.root = root.resolve()
        os.environ['GAMESUB_NATIVE_ROOT'] = str(self.root)
        os.environ['GAMESUB_PROBE_CATALOG'] = str(self.root / 'catalog.vsc')
        self.state = state.resolve()
        self.queue = queue.resolve()
        self.source = SourceLabels(self.root.parent / CONFIG_FILENAME, locale_override)
        self.speech = ProbeSpeech(state_path=self.state)
        resource = SimpleNamespace(
            database=self.root / "music.tracks.sqlite",
            subtitles=self.root / "music.subtitles.zh-Hans.sqlite",
        )
        self.music = ProbeMusic(resource, state_path=self.state)
        # digest -> (written_us, duration_ms); a caption is re-sent only after the
        # previous copy has left the screen, so replays are not swallowed forever.
        self.seen: dict[str, tuple[int, int]] = {}
        self.ticks = 0
        self.counts: dict[str, int] = {}
        self.errors = 0
        self.queue_announced = False
        origin = (f"override={self.source.override}" if self.source.override
                  else f"config={self.source.config_path}")
        log(f"init root={self.root} state={self.state} queue={self.queue} "
            f"locale={self.source.language} ({origin}) elapsed={time.perf_counter() - started:.2f}s")

    def close(self):
        self.speech.close()
        self.music.close()

    @property
    def labels(self) -> dict[str, str]:
        return self.source.labels

    def refresh_labels(self) -> None:
        if self.source.refresh():
            # The label language changed: forget replay suppression so captions
            # currently on screen are re-sent on this tick with the new labels
            # (also when switching back to a language used earlier for the cue).
            self.seen.clear()
            log(f"source label language -> {self.source.language} ({self.source.config_path})")

    def emit(self, kind: str, audio_id: str, cue_key: object, text: str, duration_ms: int,
             speaker: str = "") -> None:
        text = text_of(text)
        if not text:
            return
        speaker = text_of(speaker)
        duration_ms = max(1200, min(12000, int(duration_ms)))
        digest = hashlib.sha256(f"{kind}|{audio_id}|{cue_key}|{speaker}|{text}".encode("utf-8")).hexdigest()[:24]
        written = now_us()
        previous = self.seen.pop(digest, None)
        if previous is not None and written - previous[0] < max(1200, previous[1] + 300) * 1000:
            self.seen[digest] = previous
            return
        if previous is None and len(self.seen) >= 4096:
            for old in list(self.seen)[:1024]:
                self.seen.pop(old, None)
        self.seen[digest] = (written, duration_ms)
        record = {
            "text": text,
            "speaker": speaker,
            "duration_ms": duration_ms,
            "kind": kind,
            "audio_id": audio_id,
            "key": digest,
            "written_us": written,
        }
        self.queue.parent.mkdir(parents=True, exist_ok=True)
        with self.queue.open("a", encoding="utf-8", newline="\n") as stream:
            stream.write(json.dumps(record, ensure_ascii=False, separators=(",", ":")) + "\n")
            stream.flush()
        self.counts[kind] = self.counts.get(kind, 0) + 1
        if not self.queue_announced:
            self.queue_announced = True
            log(f"first caption queued: kind={kind} audio_id={audio_id} queue={self.queue}")
        log(f"emit kind={kind} speaker={speaker!r} audio_id={audio_id} duration_ms={duration_ms} text={text[:40]!r}")

    def caption(self, cap: dict, fallback_kind: str) -> None:
        translation = text_of(cap.get("translation") or cap.get("translated_text"))
        if not translation:
            return
        until = int(cap.get("valid_until_us") or 0)
        playout = int(cap.get("playout_us") or now_us())
        remaining = max(1200, (until - playout) // 1000 if until > playout else 1200)
        kind = str(cap.get("source_kind") or cap.get("channel") or fallback_kind)
        speaker = caption_speaker(kind, cap, self.labels)
        self.emit(
            kind,
            str(cap.get("audio_id") or ""),
            cap.get("cue_start_seconds") or cap.get("index") or cap.get("seq") or cap.get("voice") or "",
            translation,
            remaining,
            speaker,
        )

    def music_caption(self) -> None:
        snap = self.music.snapshot(now_us())
        if not snap:
            return
        index = int(snap.get("current_index", -1))
        if index < 0:
            return
        cues = snap.get("cues") or []
        for cue in cues:
            if int(cue.get("index", -2)) != index:
                continue
            end = float(cue.get("end_seconds") or 0)
            position = float(snap.get("position_seconds") or 0)
            self.emit(
                "music",
                str(snap.get("audio_id") or ""),
                index,
                text_of(cue.get("translation")),
                max(1200, int((end - position) * 1000)),
                self.labels["music"],
            )

    def tick(self) -> None:
        self.refresh_labels()
        timestamp = now_us()
        for cap in self.speech.captions(timestamp):
            self.caption(cap, "speech")
        radio = self.speech.radio_caption(timestamp)
        if radio:
            self.caption(radio, "radio")
        self.music_caption()
        self.ticks += 1

    def summary(self) -> str:
        kinds = " ".join(f"{k}={v}" for k, v in sorted(self.counts.items())) or "none"
        return f"ticks={self.ticks} captions={sum(self.counts.values())} ({kinds}) errors={self.errors}"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--state", type=Path, required=True)
    parser.add_argument("--queue", type=Path, required=True)
    parser.add_argument("--parent-pid", type=int, default=0)
    parser.add_argument("--once", action="store_true")
    parser.add_argument(
        "--locale", default="", metavar="TAG",
        help="override the caption source label language (e.g. ko, en, zh-Hant, pt-BR); "
             "default/auto follows [settings] locale in <root>/../config.ini")
    args = parser.parse_args()
    bridge = Bridge(args.root, args.state, args.queue, locale_override=args.locale)
    parent = None
    kernel32 = ctypes.windll.kernel32
    if args.parent_pid:
        parent = kernel32.OpenProcess(0x100000, False, args.parent_pid)  # SYNCHRONIZE
    last_heartbeat = time.monotonic()
    try:
        while True:
            try:
                bridge.tick()
            except Exception:
                bridge.errors += 1
                # Keep running: a transient parse/IO error must not silence the
                # bridge for the rest of the session. Repeat loudly only rarely.
                if bridge.errors <= 5 or bridge.errors % 200 == 1:
                    traceback.print_exc()
                    sys.stderr.flush()
                time.sleep(0.2)
            if args.once:
                break
            if parent and kernel32.WaitForSingleObject(parent, 80) == 0:
                log("parent process exited; worker stopping")
                break
            if not parent:
                time.sleep(0.08)
            now = time.monotonic()
            if now - last_heartbeat >= HEARTBEAT_SEC:
                last_heartbeat = now
                log(bridge.summary())
    except Exception:
        traceback.print_exc()
        sys.stderr.flush()
        raise
    finally:
        log("worker exit: " + bridge.summary())
        bridge.close()
        if parent:
            kernel32.CloseHandle(parent)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except SystemExit:
        raise
    except BaseException:
        traceback.print_exc()
        sys.stderr.flush()
        raise
