#!/usr/bin/env python3
"""End-to-end test for the audio caption bridge worker.

Drives tools/native_subtitles_worker.py with synthetic AudioProbe files
(AudioProbe.state / .speech / .lookups) and checks that music, radio, NPC
and police captions reach the caption queue consumed by the ASI.

Usage:
    python tests/test_bridge.py [--python <python.exe>] [--work <dir>]
"""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
WORKER = REPO / "tools" / "native_subtitles_worker.py"
ASSETS = REPO / "worker_assets"
BUNDLE_BUILDER = REPO / "tools" / "build_worker_bundle.py"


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


def run_bundle_smoke(python: str, work: Path) -> None:
    """Runs the zipapp worker the way a 6Mods/OpenSix install must run it.

    Those managers skip every .py file, so only worker_assets/worker_bundle.txt
    and the bundled Python runtime are available on disk.
    """
    root = work / "bundle"
    root.mkdir(parents=True)
    bundle = root / "worker_bundle.txt"
    bundled_python = REPO / "runtime" / "python.exe"
    builder_python = bundled_python if bundled_python.is_file() else Path(sys.executable)
    subprocess.run([str(builder_python), str(BUNDLE_BUILDER), "--root", str(REPO),
                    "--output", str(bundle)],
                   check=True, capture_output=True, text=True)
    state = root / "AudioProbe.state"
    speech = root / "AudioProbe.speech"
    lookups = root / "AudioProbe.lookups"
    queue = root / "caption_queue.jsonl"
    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")
    worker = subprocess.Popen(
        [python, str(bundle), "--root", str(ASSETS), "--state", str(state), "--queue", str(queue)],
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
        worker.terminate()
        try:
            out, err = worker.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            worker.kill()
            out, err = worker.communicate()
    records = read_queue(queue)
    assert any(r.get("kind") == "radio" and r.get("speaker") == "Afrobank FM" for r in records), (
        "worker bundle lost the radio speaker label")
    assert any(r.get("kind") == "police" and DISPATCH_NEEDLE in str(r.get("text") or "") for r in records), (
        "worker bundle lost the dispatch caption")
    if err.strip():
        print("bundle worker stderr:", err.strip()[:500])
    print("BRIDGE_WORKER_BUNDLE_TEST_OK", len(records))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--python", default=sys.executable)
    parser.add_argument("--work", type=Path, default=REPO / ".temp" / "bridge-test")
    args = parser.parse_args()

    for name in ("gtasub_subs.pack.sqlite", "catalog.vsc", "probe_map.sqlite", "radio_stations.json"):
        if not (ASSETS / name).is_file():
            print(f"missing worker asset: {ASSETS / name}", file=sys.stderr)
            return 1

    work = args.work
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    state = work / "AudioProbe.state"
    speech = work / "AudioProbe.speech"
    lookups = work / "AudioProbe.lookups"
    queue = work / "caption_queue.jsonl"

    state.write_text(json.dumps(radio_music_state(0x0D1D1DEF)), encoding="utf-8")
    speech.write_text("", encoding="utf-8")
    lookups.write_text("", encoding="utf-8")

    worker = subprocess.Popen(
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
        worker.terminate()
        try:
            out, err = worker.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            worker.kill()
            out, err = worker.communicate()

    records = read_queue(queue)
    for record in records:
        assert record.get("text"), "caption without text"
        assert 1200 <= int(record.get("duration_ms") or 0) <= 12000, "bad duration"
        assert record.get("audio_id"), "caption without audio_id"
        assert record.get("key"), "caption without key"
        assert "speaker" in record, "caption without speaker field"
    # Speaker labels: radio host lines carry the station name, police lines the
    # dispatch role (matching the native "Speaker: text" dialogue format);
    # song lyrics and pedestrian chatter stay unlabelled.
    radio_records = [r for r in records if r.get("kind") == "radio"]
    assert radio_records, "no radio caption"
    assert all(r.get("speaker") == "Afrobank FM" for r in radio_records), (
        "unexpected radio speaker: " + repr([r.get("speaker") for r in radio_records]))
    police_records = [r for r in records if r.get("kind") == "police"]
    for needle, expected in (("好了，把手举起来。", "警员"),
                             (DISPATCH_NEEDLE, "调度员"),
                             (DISPATCH_FALLBACK_NEEDLE, "调度员")):
        matched = [r for r in police_records if needle in str(r.get("text") or "")]
        assert matched and all(r.get("speaker") == expected for r in matched), (
            f"unexpected speaker for police caption {needle!r}: "
            + repr([r.get("speaker") for r in matched]))
    for kind in ("music", "npc"):
        for record in (r for r in records if r.get("kind") == kind):
            assert record.get("speaker") == "", f"{kind} caption should have no speaker: {record!r}"
    summary = {}
    for record in records:
        summary.setdefault(record["kind"], record["text"][:24])
    print("captions:", len(records), json.dumps(summary, ensure_ascii=False))
    if out.strip():
        print("worker stdout:", out.strip()[:500])
    if err.strip():
        print("worker stderr:", err.strip()[:500])
    run_bundle_smoke(args.python, work)
    print("BRIDGE_WORKER_TEST_OK")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"BRIDGE_WORKER_TEST_FAILED: {exc}", file=sys.stderr)
        raise SystemExit(1)
