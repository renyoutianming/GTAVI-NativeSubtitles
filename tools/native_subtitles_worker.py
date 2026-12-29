#!/usr/bin/env python3
"""Bridge native AudioProbe captions into the game's native subtitle queue."""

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

# Speaker labels for audio captions: the native subtitle format is
# "Speaker: text" (e.g. "雪莉: 芝麻菜，安静！"), so radio host lines carry the
# station name and police-radio lines the dispatch role.
SPEAKER_BY_ROLE = {
    "officer": "警员",
    "dispatcher": "调度员",
    "air_dispatch": "空中调度",
}
RADIO_FALLBACK_SPEAKER = "电台"
POLICE_FALLBACK_SPEAKER = "警察"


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


class Bridge:
    def __init__(self, root: Path, state: Path, queue: Path):
        started = time.perf_counter()
        self.root = root.resolve()
        os.environ['GAMESUB_NATIVE_ROOT'] = str(self.root)
        os.environ['GAMESUB_PROBE_CATALOG'] = str(self.root / 'catalog.vsc')
        self.state = state.resolve()
        self.queue = queue.resolve()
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
        log(f"init root={self.root} state={self.state} queue={self.queue} "
            f"elapsed={time.perf_counter() - started:.2f}s")

    def close(self):
        self.speech.close()
        self.music.close()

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
        speaker = text_of(cap.get("speaker"))
        if not speaker:
            speaker = SPEAKER_BY_ROLE.get(text_of(cap.get("speaker_role")), "")
        if not speaker and kind == "radio":
            speaker = RADIO_FALLBACK_SPEAKER
        elif not speaker and kind == "police":
            speaker = POLICE_FALLBACK_SPEAKER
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
            )

    def tick(self) -> None:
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
    args = parser.parse_args()
    bridge = Bridge(args.root, args.state, args.queue)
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
