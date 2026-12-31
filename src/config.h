#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "i18n.h"

namespace nsr {

enum class TextEncoding { kUtf8, kUtf16 };
enum class HookKind { kTextLookup, kSubtitleAdd };

// How audio captions (radio / music / NPC / police) are presented.
//   kCaptionNative  - queued through the game's own subtitle_add; position is
//                     the game's subtitle position, speaker colour comes from
//                     the game text colour tag ~HC_0x...~.
//   kCaptionOverlay - drawn by the plugin's native-style layered overlay at
//                     per-category positions with configurable colours.
enum CaptionRender : int { kCaptionNative = 0, kCaptionOverlay = 1 };

// Audio caption categories, mirroring the translation library sections.
enum CaptionCategory : int {
    kCaptionCategoryRadio = 0,         // 广播和播客
    kCaptionCategoryMusic = 1,         // 音乐和歌词
    kCaptionCategoryNpc = 2,           // NPC 对话
    kCaptionCategoryPolice = 3,        // 警用无线电
    kCaptionCategoryMilitary = 4,      // 零英里：基地和军用无线电
    kCaptionCategoryPoliceReport = 5,  // 警务报道补充
    kCaptionCategoryCount = 6
};

// Screen placement presets for an audio caption category.
enum CaptionPosition : int {
    kCaptionBottom = 0,  // native subtitle position (bottom centre)
    kCaptionTop = 1,     // top centre
    kCaptionLeft = 2,    // left edge, narrow column
    kCaptionRight = 3,   // right edge, narrow column
    kCaptionPositionCount = 4
};

constexpr bool kDefaultCategoryShow[kCaptionCategoryCount] = {true, true, true, true, true, true};
// Prefix each audio caption with its localised source/speaker label
// ("Speaker: text"), e.g. "歌词: ..." / "Lyrics: ...". Toggle per category in
// the category style page (config.ini label_<category>).
constexpr bool kDefaultCategoryLabel[kCaptionCategoryCount] = {true, true, true, true, true, true};
constexpr int kDefaultCategoryPosition[kCaptionCategoryCount] = {
    kCaptionTop,        // radio
    kCaptionBottom,     // music (lyrics sit above the game's dialogue line)
    kCaptionBottom,     // npc
    kCaptionBottom,     // police
    kCaptionBottom,     // military
    kCaptionBottom      // police report supplement
};

constexpr uint32_t kDefaultSpeakerColor = 0xD9A6FFu;  // 0xRRGGBB, light lavender
constexpr uint32_t kDefaultTextColor = 0xFFFFFFu;
constexpr uint32_t kDefaultOutlineColor = 0x000000u;
constexpr int kDefaultCaptionScale = 100;
constexpr int kCaptionScaleMin = 60;
constexpr int kCaptionScaleMax = 180;

// Global placement ranges for the four caption presets, in percent of the
// game window: top/bottom are anchored by their outer edge, side presets are
// centred vertically at side_y and use side_width (max column width) and
// side_inset (distance from the screen edge).
constexpr int kDefaultTopY = 7;
constexpr int kDefaultBottomY = 88;
constexpr int kDefaultSideY = 52;
constexpr int kDefaultSideWidth = 26;
constexpr int kDefaultSideInset = 3;
constexpr int kTopYMin = 0;
constexpr int kTopYMax = 40;
constexpr int kBottomYMin = 55;
constexpr int kBottomYMax = 98;
constexpr int kSideYMin = 10;
constexpr int kSideYMax = 90;
constexpr int kSideWidthMin = 12;
constexpr int kSideWidthMax = 50;
constexpr int kSideInsetMin = 0;
constexpr int kSideInsetMax = 20;

constexpr int kDefaultCategoryScale[kCaptionCategoryCount] = {100, 100, 100, 100, 100, 100};
constexpr uint32_t kDefaultCategorySpeakerColor[kCaptionCategoryCount] = {
    kDefaultSpeakerColor, kDefaultSpeakerColor, kDefaultSpeakerColor,
    kDefaultSpeakerColor, kDefaultSpeakerColor, kDefaultSpeakerColor};
constexpr uint32_t kDefaultCategoryTextColor[kCaptionCategoryCount] = {
    kDefaultTextColor, kDefaultTextColor, kDefaultTextColor,
    kDefaultTextColor, kDefaultTextColor, kDefaultTextColor};
constexpr uint32_t kDefaultCategoryOutlineColor[kCaptionCategoryCount] = {
    kDefaultOutlineColor, kDefaultOutlineColor, kDefaultOutlineColor,
    kDefaultOutlineColor, kDefaultOutlineColor, kDefaultOutlineColor};

std::string FormatColorHex(uint32_t rgb);
const char* CaptionCategoryKey(int category);  // "radio", "music", ...
const char* CaptionPositionKey(int position);  // "bottom", "top", "left", "right"
bool ParseCaptionPosition(const std::string& text, int* position);
// Maps a bridge caption `kind` to a category index (unknown kinds fall back to
// the NPC category).
int CaptionCategoryForKind(std::string_view kind);

// ---- settings panel hotkey -------------------------------------------------
// Virtual-key code (Win32 VK_*). Defaults to F8 (0x77). Arrows, Enter, Esc,
// Backspace, Tab and pure modifier / mouse buttons are reserved by the panel
// and cannot be bound.
constexpr int kDefaultMenuHotkey = 0x77;  // VK_F8
bool IsHotkeyBindable(int vk);
// "F8", "K", "Num5", "PageUp", ...
std::string HotkeyName(int vk);
// Parses the config.ini `menu_hotkey` value (e.g. "F8", "K", "Insert"); false
// for unknown or reserved keys.
bool ParseHotkeyName(std::string_view text, int* vk);

// ---- translation libraries -------------------------------------------------
// One installed subtitle translation map (data/*.nsr). The active library is
// selected in the settings panel and persisted as config.ini locale /
// database (the panel's display language follows it when menu_language=auto).
struct TranslationLibrary {
    std::string locale;             // BCP-47 tag from the map metadata
    std::filesystem::path path;     // file path (root / database)
    std::filesystem::path database; // path relative to the plugin root, as in config.ini
    std::string label;              // native display label, e.g. "简体中文 (zh-Hans)"
};
// Scans root/data/*.nsr (plus the currently configured database when it lives
// elsewhere) for valid translation maps. Entries are sorted by locale and
// contain no duplicate locales; the currently configured library is always
// included when its file is readable.
std::vector<TranslationLibrary> DiscoverTranslationLibraries(
    const std::filesystem::path& root, const std::string& current_locale,
    const std::filesystem::path& current_database);

struct Settings {
    bool enabled = true;
    bool fuzzy = true;
    bool allow_any_caller = false;
    bool log_matches = false;
    // Run the audio caption bridge (radio / music / NPC / police captions
    // forwarded to the rendition selected by caption_render). Startup switch only.
    bool bridge = true;
    // Audio caption presentation (live adjustable from the settings panel).
    int caption_render = kCaptionOverlay;
    // Placement ranges of the four presets (percent of the game window).
    int top_y = kDefaultTopY;
    int bottom_y = kDefaultBottomY;
    int side_y = kDefaultSideY;
    int side_width = kDefaultSideWidth;
    int side_inset = kDefaultSideInset;
    // Per-category show / source label / position / font scale / speaker /
    // text / outline colours (live adjustable from each category's detail page).
    std::array<bool, kCaptionCategoryCount> category_show = {
        true, true, true, true, true, true};
    std::array<bool, kCaptionCategoryCount> category_label = {
        true, true, true, true, true, true};
    std::array<int, kCaptionCategoryCount> category_pos = {
        kCaptionTop, kCaptionBottom, kCaptionBottom, kCaptionBottom, kCaptionBottom, kCaptionBottom};
    std::array<int, kCaptionCategoryCount> category_scale = {
        kDefaultCaptionScale, kDefaultCaptionScale, kDefaultCaptionScale,
        kDefaultCaptionScale, kDefaultCaptionScale, kDefaultCaptionScale};
    std::array<uint32_t, kCaptionCategoryCount> category_speaker = {
        kDefaultSpeakerColor, kDefaultSpeakerColor, kDefaultSpeakerColor,
        kDefaultSpeakerColor, kDefaultSpeakerColor, kDefaultSpeakerColor};
    std::array<uint32_t, kCaptionCategoryCount> category_text = {
        kDefaultTextColor, kDefaultTextColor, kDefaultTextColor,
        kDefaultTextColor, kDefaultTextColor, kDefaultTextColor};
    std::array<uint32_t, kCaptionCategoryCount> category_outline = {
        kDefaultOutlineColor, kDefaultOutlineColor, kDefaultOutlineColor,
        kDefaultOutlineColor, kDefaultOutlineColor, kDefaultOutlineColor};
    // "auto" follows the subtitle library locale; otherwise a supported
    // language tag (zh-Hans, zh-Hant, en, ja, ko, ru, es, pt, fr, de, it, pl).
    std::string menu_language = "auto";
    // Settings panel hotkey (Win32 virtual-key name, e.g. "F8").
    std::string menu_hotkey = "F8";
    double fuzzy_threshold = 0.92;
    double fuzzy_margin = 0.03;
    std::string locale = "zh-Hans";
    std::filesystem::path database = L"data/zh-Hans.nsr";
};

// Settings that change while the game is running. The subtitle hook reads these
// on the game thread, the settings menu writes them from the window/overlay
// thread, so every field is atomic instead of guarded by a lock.
struct Live {
    std::atomic<bool> enabled{true};
    std::atomic<bool> fuzzy{true};
    std::atomic<bool> allow_any_caller{false};
    std::atomic<bool> log_matches{false};
    std::atomic<int> caption_render{kCaptionOverlay};
    std::atomic<int> top_y{kDefaultTopY};
    std::atomic<int> bottom_y{kDefaultBottomY};
    std::atomic<int> side_y{kDefaultSideY};
    std::atomic<int> side_width{kDefaultSideWidth};
    std::atomic<int> side_inset{kDefaultSideInset};
    std::array<std::atomic<bool>, kCaptionCategoryCount> category_show;
    std::array<std::atomic<bool>, kCaptionCategoryCount> category_label;
    std::array<std::atomic<int>, kCaptionCategoryCount> category_pos;
    std::array<std::atomic<int>, kCaptionCategoryCount> category_scale;
    std::array<std::atomic<uint32_t>, kCaptionCategoryCount> category_speaker;
    std::array<std::atomic<uint32_t>, kCaptionCategoryCount> category_text;
    std::array<std::atomic<uint32_t>, kCaptionCategoryCount> category_outline;
    std::atomic<int> menu_language{kMenuLanguageAuto};
    std::atomic<int> hotkey_vk{kDefaultMenuHotkey};
    std::atomic<double> fuzzy_threshold{0.92};
    std::atomic<double> fuzzy_margin{0.03};

    Live() {
        for (int i = 0; i < kCaptionCategoryCount; ++i) {
            category_show[i].store(kDefaultCategoryShow[i], std::memory_order_relaxed);
            category_label[i].store(kDefaultCategoryLabel[i], std::memory_order_relaxed);
            category_pos[i].store(kDefaultCategoryPosition[i], std::memory_order_relaxed);
            category_scale[i].store(kDefaultCategoryScale[i], std::memory_order_relaxed);
            category_speaker[i].store(kDefaultCategorySpeakerColor[i], std::memory_order_relaxed);
            category_text[i].store(kDefaultCategoryTextColor[i], std::memory_order_relaxed);
            category_outline[i].store(kDefaultCategoryOutlineColor[i], std::memory_order_relaxed);
        }
    }
};

struct Profile {
    std::filesystem::path path;
    std::string build;
    uint32_t coff_timestamp = 0;
    uint32_t image_size = 0;
    uint64_t lookup_rva = 0;
    // Optional [subtitle] section: the game's native subtitle manager is
    // obtained either by calling manager_getter_rva (uint64_t (*)(void)) or by
    // reading the pointer stored at manager_slot_rva.
    uint64_t subtitle_manager_getter_rva = 0;
    uint64_t subtitle_manager_slot_rva = 0;
    std::vector<uint8_t> expected;
    std::vector<uint32_t> caller_rvas;
    unsigned arguments = 2;
    TextEncoding encoding = TextEncoding::kUtf8;
    HookKind kind = HookKind::kTextLookup;
};

bool LoadSettings(const std::filesystem::path& root, Settings* settings, std::string* error);
// Rewrites config.ini in place, keeping comments and unknown keys. Writes to a
// temporary file first so a crash cannot leave a half-written configuration.
bool SaveSettings(const std::filesystem::path& root, const Settings& settings, std::string* error);
// Copies the runtime-adjustable fields of settings into live.
void Publish(const Settings& settings, Live* live);
// Builds a full Settings view from live plus the immutable fields of base.
Settings Collect(const Live& live, const Settings& base);
// Scans executable PE sections of the live image for a unique byte signature
// and returns its RVA. Used to auto-locate the subtitle hook across runner
// rebuilds whose PE timestamp or image size changed.
bool LocateSignature(uintptr_t image_base, uint32_t image_size,
                     const std::vector<uint8_t>& needle, uint64_t* rva);
bool SelectProfile(const std::filesystem::path& root, const std::string& build,
                   uint32_t coff_timestamp, uint32_t image_size, bool allow_any_caller,
                   Profile* selected, std::string* error, uintptr_t image_base = 0);
bool ParseU64(const std::string& text, uint64_t* value);
std::string WideToUtf8(std::wstring_view input);

}  // namespace nsr
