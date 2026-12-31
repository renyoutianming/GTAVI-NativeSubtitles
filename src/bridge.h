#pragma once

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>

#include "config.h"

namespace nsr {

// Native subtitle queue entry point: int subtitle_add(manager, duration_ms, utf8_text).
using SubtitleAddFn = int (*)(uint64_t manager, uint32_t duration, const char* utf8_text);
// Game getter that returns the native subtitle manager pointer
// (subtitle manager slot at *(uint64_t*)manager_slot is read as a fallback).
using SubtitleManagerGetter = uint64_t (*)();

// Starts the audio caption bridge (radio / music / NPC / police captions).
//
// The bridge runs the worker with the bundled Python runtime, watching
// AudioProbe.state / .speech / .lookups written by the AudioProbe ASI
// (GtaSub.asi), tailing caption_queue.jsonl and presenting every caption
// according to `live->caption_render`. The worker is either the plain
// tools\native_subtitles_worker.py + gamesub layout (installer copy) or, when
// restricted mod managers skip the Python sources, the zipapp shipped as
// worker_assets\worker_bundle.txt:
//   kCaptionOverlay (default) - drawn by the plugin's own native-style layered
//     overlay (bold outlined text, coloured speaker) at the configurable
//     position/colours from `live`; no subtitle manager is needed.
//   kCaptionNative - forwarded to the game's native subtitle queue through the
//     original subtitle_add trampoline (game subtitle position and styling).
//
// The native subtitle manager is resolved for every caption from, in order:
// `manager_getter` (when non-null), `manager_slot` (when non-null) and
// `last_manager` (the last manager pointer seen in a real subtitle_add call).
//
// `plugin_root` is <asi dir>\GtaNativeSub; `asi_dir` is the directory of
// this ASI (where AudioProbe.state lives). `enabled` is the live master
// switch (same as subtitle replacement); `live` supplies the caption render
// mode and overlay style.
// Returns false and logs the reason when the worker cannot be started.
bool StartCaptionBridge(const std::filesystem::path& plugin_root,
                        const std::filesystem::path& asi_dir,
                        SubtitleAddFn original,
                        SubtitleManagerGetter manager_getter,
                        uint64_t* manager_slot,
                        std::atomic<uint64_t>* last_manager,
                        std::atomic<bool>* enabled,
                        const Live* live,
                        void (*log)(const char* format, ...));

// Stops the queue thread and terminates the worker process. Safe to call when
// the bridge was never started.
void StopCaptionBridge();

// One-line UTF-8 status of the caption bridge for the settings panel.
std::string CaptionBridgeSummary();
// Diagnose counters since the bridge started.
uint64_t CaptionBridgeOverlayCount();
uint64_t CaptionBridgeNativeCount();
uint64_t CaptionBridgeFailedCount();

}  // namespace nsr
