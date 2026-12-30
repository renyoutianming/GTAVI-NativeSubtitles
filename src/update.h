// Update checker bridge for the in-game settings panel.
//
// Launches tools/update_checker.py with the bundled Python runtime on a
// background thread so checking GitHub Releases and downloading assets never
// blocks the game. Downloaded updates are applied only after the game exits
// (two-phase install), so GtaNativeSub.asi and data/*.nsr are never overwritten
// while in use.
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>

namespace nsr {
namespace update {

enum class Kind { kMod, kTranslation };

struct Result {
    std::string mod_local;
    std::string mod_remote;
    bool mod_available = false;
    std::string translation_local;
    std::string translation_remote;
    bool translation_available = false;
    std::string message;
    std::string error;
    std::string checked_at;
    bool busy = false;
    // Bumped whenever the result changes so the owner thread can refresh the
    // panel without polling string contents.
    uint64_t version = 0;
};

// Checks both release streams. Safe to call from any thread; never blocks the
// caller (work runs on a detached thread).
void StartCheck(const std::filesystem::path& root, const std::string& locale);
// Downloads and verifies the chosen update, then stages an post-exit installer.
void StartPrepare(Kind kind, const std::filesystem::path& root, const std::string& locale,
                  uint32_t game_pid);

// Latest result (thread-safe).
Result Status();
// Returns true and updates `seen` when the result version changed.
bool ConsumeChange(uint64_t* seen);

// Diagnostics / integration-test hooks -------------------------------------
// Sets a synthetic result (no network or Python process) and bumps version.
void SetTestResult(const Result& result);
// Serialises the current result as a compact diagnostic line.
std::string DebugText();

}  // namespace update
}  // namespace nsr
