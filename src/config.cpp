#include "config.h"
#include "i18n.h"
#include "text_index.h"
#include "vise.h"

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>

namespace nsr {
namespace {

std::wstring ReadIni(const std::filesystem::path& path, const wchar_t* section,
                     const wchar_t* key, const wchar_t* fallback = L"") {
    std::wstring buffer(4096, L'\0');
    const DWORD size = GetPrivateProfileStringW(section, key, fallback, buffer.data(),
                                                static_cast<DWORD>(buffer.size()), path.c_str());
    buffer.resize(size);
    return buffer;
}

std::wstring Trim(std::wstring value) {
    auto not_space = [](wchar_t c) { return iswspace(c) == 0; };
    auto first = std::find_if(value.begin(), value.end(), not_space);
    auto last = std::find_if(value.rbegin(), value.rend(), not_space).base();
    if (first >= last) return {};
    return std::wstring(first, last);
}

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool ReadBool(const std::filesystem::path& path, const wchar_t* key, bool fallback) {
    const std::wstring raw = Trim(ReadIni(path, L"settings", key, fallback ? L"1" : L"0"));
    const std::string value = Lower(WideToUtf8(raw));
    if (value == "1" || value == "true" || value == "yes" || value == "on") return true;
    if (value == "0" || value == "false" || value == "no" || value == "off") return false;
    return fallback;
}

bool ReadInt(const std::filesystem::path& path, const wchar_t* key, int fallback, int minimum,
             int maximum, int* output, std::string* error) {
    std::wstring raw = Trim(ReadIni(path, L"settings", key));
    if (raw.empty()) { *output = fallback; return true; }
    wchar_t* end = nullptr;
    errno = 0;
    const long value = wcstol(raw.c_str(), &end, 10);
    if (errno || end == raw.c_str() || *end != L'\0' || value < minimum || value > maximum) {
        if (error) *error = "invalid integer setting: " + WideToUtf8(key);
        return false;
    }
    *output = static_cast<int>(value);
    return true;
}

bool ParseColorValue(const std::string& raw, uint32_t* output) {
    std::string text;
    for (char c : raw) {
        if (!std::isspace(static_cast<unsigned char>(c))) text.push_back(c);
    }
    if (text.empty()) return false;
    if (text.front() == '#') {
        text.erase(text.begin());
    } else if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.erase(0, 2);
    } else if (text.rfind("0X", 0) == 0) {
        text.erase(0, 2);
    }
    if (text.size() != 6) return false;
    uint32_t value = 0;
    for (char c : text) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
        value <<= 4;
        if (c >= '0' && c <= '9') value |= static_cast<uint32_t>(c - '0');
        else value |= static_cast<uint32_t>((c >= 'a' ? c : c + 32) - 'a' + 10);
    }
    *output = value & 0xFFFFFFu;
    return true;
}

bool ReadColor(const std::filesystem::path& path, const wchar_t* key, uint32_t fallback,
               uint32_t* output, std::string* error) {
    const std::string raw = WideToUtf8(Trim(ReadIni(path, L"settings", key)));
    if (raw.empty()) {
        *output = fallback;
        return true;
    }
    if (!ParseColorValue(raw, output)) {
        if (error) *error = "invalid colour setting: " + WideToUtf8(key);
        return false;
    }
    return true;
}

bool ReadDouble(const std::filesystem::path& path, const wchar_t* key, double fallback,
                double minimum, double maximum, double* output, std::string* error) {
    std::wstring raw = Trim(ReadIni(path, L"settings", key));
    if (raw.empty()) { *output = fallback; return true; }
    wchar_t* end = nullptr;
    errno = 0;
    const double value = wcstod(raw.c_str(), &end);
    if (errno || end == raw.c_str() || *end != L'\0' || value < minimum || value > maximum) {
        if (error) *error = "invalid numeric setting: " + WideToUtf8(key);
        return false;
    }
    *output = value;
    return true;
}

bool ParseExpected(const std::string& text, std::vector<uint8_t>* bytes) {
    std::string hex;
    for (unsigned char c : text) {
        if (std::isxdigit(c)) hex.push_back(static_cast<char>(c));
        else if (!std::isspace(c) && c != ',') return false;
    }
    if (hex.size() < 16 || hex.size() > VISE_HOOK_MAX_EXPECTED_BYTES * 2 || hex.size() % 2)
        return false;
    bytes->clear();
    for (size_t i = 0; i < hex.size(); i += 2) {
        const std::string pair = hex.substr(i, 2);
        bytes->push_back(static_cast<uint8_t>(std::strtoul(pair.c_str(), nullptr, 16)));
    }
    return true;
}

bool ParseCallers(const std::string& text, std::vector<uint32_t>* callers) {
    callers->clear();
    std::string normalized = text;
    std::replace(normalized.begin(), normalized.end(), ',', ' ');
    std::istringstream input(normalized);
    std::string token;
    while (input >> token) {
        uint64_t value = 0;
        if (!ParseU64(token, &value) || value == 0 || value > 0xffffffffULL) return false;
        callers->push_back(static_cast<uint32_t>(value));
    }
    std::sort(callers->begin(), callers->end());
    callers->erase(std::unique(callers->begin(), callers->end()), callers->end());
    return true;
}

bool EqualNoCase(const std::string& a, const std::string& b) {
    return Lower(a) == Lower(b);
}

}  // namespace

std::string FormatColorHex(uint32_t rgb) {
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "#%06X", rgb & 0xFFFFFFu);
    return buffer;
}

const char* CaptionCategoryKey(int category) {
    static const char* const keys[kCaptionCategoryCount] = {
        "radio", "music", "npc", "police", "military", "police_report"};
    if (category < 0 || category >= kCaptionCategoryCount) return "npc";
    return keys[category];
}

const char* CaptionPositionKey(int position) {
    static const char* const keys[kCaptionPositionCount] = {"bottom", "top", "left", "right"};
    if (position < 0 || position >= kCaptionPositionCount) return "bottom";
    return keys[position];
}

bool ParseCaptionPosition(const std::string& raw, int* position) {
    std::string text;
    for (char c : raw) {
        if (!std::isspace(static_cast<unsigned char>(c)))
            text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (text == "bottom" || text == "native" || text == "subtitle" || text == "0") {
        *position = kCaptionBottom;
        return true;
    }
    if (text == "top" || text == "upper" || text == "1") {
        *position = kCaptionTop;
        return true;
    }
    if (text == "left" || text == "2") {
        *position = kCaptionLeft;
        return true;
    }
    if (text == "right" || text == "3") {
        *position = kCaptionRight;
        return true;
    }
    return false;
}

int CaptionCategoryForKind(std::string_view kind) {
    std::string text;
    text.reserve(kind.size());
    for (char c : kind) text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    if (text == "radio" || text == "broadcast" || text == "podcast" || text == "radio_host")
        return kCaptionCategoryRadio;
    if (text == "music" || text == "lyrics" || text == "song") return kCaptionCategoryMusic;
    if (text == "npc" || text == "speech_npc" || text == "dialogue") return kCaptionCategoryNpc;
    if (text == "police" || text == "police_radio" || text == "dispatch" || text == "speech" ||
        text == "emergency")
        return kCaptionCategoryPolice;
    if (text == "military" || text == "military_radio" || text == "mile_zero" ||
        text == "milezero" || text == "base" || text == "base_radio")
        return kCaptionCategoryMilitary;
    if (text == "police_report" || text == "police_report_supplement" || text == "report" ||
        text == "police_extra" || text == "police_supplement")
        return kCaptionCategoryPoliceReport;
    return kCaptionCategoryNpc;
}

bool IsHotkeyBindable(int vk) {
    if (vk <= 0 || vk > 0xFE) return false;
    switch (vk) {
        // Mouse buttons, pure modifiers, Windows keys and the keys the panel
        // itself uses for navigation are reserved.
        case VK_LBUTTON: case VK_RBUTTON: case VK_CANCEL: case VK_MBUTTON:
        case VK_XBUTTON1: case VK_XBUTTON2:
        case VK_BACK: case VK_RETURN: case VK_ESCAPE:
        case VK_SHIFT: case VK_CONTROL: case VK_MENU:
        case VK_LSHIFT: case VK_RSHIFT: case VK_LCONTROL: case VK_RCONTROL:
        case VK_LMENU: case VK_RMENU:
        case VK_LWIN: case VK_RWIN: case VK_APPS:
        case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN: case VK_TAB:
            return false;
        default:
            return true;
    }
}

std::string HotkeyName(int vk) {
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= 'A' && vk <= 'Z') return std::string(1, static_cast<char>(vk));
    if (vk >= '0' && vk <= '9') return std::string(1, static_cast<char>(vk));
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        return "Num" + std::to_string(vk - VK_NUMPAD0);
    switch (vk) {
        case VK_SPACE: return "Space";
        case VK_TAB: return "Tab";
        case VK_CAPITAL: return "CapsLock";
        case VK_INSERT: return "Insert";
        case VK_DELETE: return "Delete";
        case VK_HOME: return "Home";
        case VK_END: return "End";
        case VK_PRIOR: return "PageUp";
        case VK_NEXT: return "PageDown";
        case VK_PAUSE: return "Pause";
        case VK_SNAPSHOT: return "PrintScreen";
        case VK_SCROLL: return "ScrollLock";
        case VK_NUMLOCK: return "NumLock";
        case VK_MULTIPLY: return "Num*";
        case VK_ADD: return "Num+";
        case VK_SUBTRACT: return "Num-";
        case VK_DECIMAL: return "Num.";
        case VK_DIVIDE: return "Num/";
        case VK_OEM_1: return ";";
        case VK_OEM_PLUS: return "=";
        case VK_OEM_COMMA: return ",";
        case VK_OEM_MINUS: return "-";
        case VK_OEM_PERIOD: return ".";
        case VK_OEM_2: return "/";
        case VK_OEM_3: return "`";
        case VK_OEM_4: return "[";
        case VK_OEM_5: return "\\";
        case VK_OEM_6: return "]";
        case VK_OEM_7: return "'";
        default: {
            char buffer[16]{};
            std::snprintf(buffer, sizeof(buffer), "VK_%02X", vk & 0xFF);
            return buffer;
        }
    }
}

bool ParseHotkeyName(std::string_view raw, int* vk) {
    if (!vk) return false;
    std::string text;
    for (char c : raw) {
        if (std::isspace(static_cast<unsigned char>(c))) continue;
        text.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }
    if (text.empty()) return false;
    int result = 0;
    const auto all_digits = [](const std::string& value, size_t from) {
        if (from >= value.size()) return false;
        for (size_t i = from; i < value.size(); ++i)
            if (!std::isdigit(static_cast<unsigned char>(value[i]))) return false;
        return true;
    };
    if (text.size() >= 2 && text[0] == 'F' && text.size() <= 3 && all_digits(text, 1)) {
        const int number = std::atoi(text.c_str() + 1);
        if (number >= 1 && number <= 24) result = VK_F1 + number - 1;
    } else if (text.size() == 1 && ((text[0] >= 'A' && text[0] <= 'Z') ||
                                    (text[0] >= '0' && text[0] <= '9'))) {
        result = text[0];
    } else if (text.size() == 4 && text.rfind("NUM", 0) == 0 && all_digits(text, 3)) {
        result = VK_NUMPAD0 + (text[3] - '0');
    } else if (text.size() == 5 && text.rfind("VK_", 0) == 0) {
        result = static_cast<int>(std::strtol(text.c_str() + 3, nullptr, 16));
    } else {
        static const struct {
            const char* name;
            int vk;
        } kNames[] = {
            {"SPACE", VK_SPACE},         {"TAB", VK_TAB},
            {"CAPSLOCK", VK_CAPITAL},    {"INSERT", VK_INSERT},
            {"INS", VK_INSERT},          {"DELETE", VK_DELETE},
            {"DEL", VK_DELETE},          {"HOME", VK_HOME},
            {"END", VK_END},             {"PAGEUP", VK_PRIOR},
            {"PGUP", VK_PRIOR},          {"PAGEDOWN", VK_NEXT},
            {"PGDN", VK_NEXT},           {"PAUSE", VK_PAUSE},
            {"PRINTSCREEN", VK_SNAPSHOT}, {"PRTSC", VK_SNAPSHOT},
            {"SCROLLLOCK", VK_SCROLL},   {"NUMLOCK", VK_NUMLOCK},
            {"NUM*", VK_MULTIPLY},       {"NUM+", VK_ADD},
            {"NUM-", VK_SUBTRACT},       {"NUM.", VK_DECIMAL},
            {"NUM/", VK_DIVIDE},         {";", VK_OEM_1},
            {"=", VK_OEM_PLUS},          {",", VK_OEM_COMMA},
            {"-", VK_OEM_MINUS},         {".", VK_OEM_PERIOD},
            {"/", VK_OEM_2},             {"`", VK_OEM_3},
            {"[", VK_OEM_4},             {"\\", VK_OEM_5},
            {"]", VK_OEM_6},             {"'", VK_OEM_7},
        };
        for (const auto& entry : kNames) {
            if (text == entry.name) {
                result = entry.vk;
                break;
            }
        }
    }
    if (!IsHotkeyBindable(result)) return false;
    *vk = result;
    return true;
}

std::vector<TranslationLibrary> DiscoverTranslationLibraries(
    const std::filesystem::path& root, const std::string& current_locale,
    const std::filesystem::path& current_database) {
    struct Entry {
        TranslationLibrary library;
        bool current = false;
    };
    (void)current_locale;  // the active library is identified by current_database
    std::vector<Entry> entries;
    const auto path_key = [&root](const std::filesystem::path& path) {
        if (path.empty()) return std::string();
        std::error_code ec;
        const auto absolute = path.is_absolute() ? path : root / path;
        auto canonical = std::filesystem::weakly_canonical(absolute, ec);
        if (ec) canonical = absolute.lexically_normal();
        return Lower(WideToUtf8(canonical.wstring()));
    };
    const std::string current_key = path_key(current_database);
    const auto add = [&](const std::filesystem::path& relative) {
        MapSummary summary;
        if (!ReadMapSummary(root / relative, &summary, nullptr)) return;
        Entry entry;
        entry.library.locale =
            summary.locale.empty() ? WideToUtf8(relative.stem().wstring()) : summary.locale;
        entry.library.path = root / relative;
        entry.library.database = relative.lexically_normal();
        entry.library.label = LibraryDisplayName(entry.library.locale);
        entry.current = !current_key.empty() && path_key(relative) == current_key;
        for (auto& existing : entries) {
            if (!EqualNoCase(existing.library.locale, entry.library.locale)) continue;
            if (entry.current && !existing.current) existing = std::move(entry);
            return;
        }
        entries.push_back(std::move(entry));
    };
    if (!current_database.empty()) add(current_database);
    std::error_code ec;
    const auto data_dir = root / L"data";
    for (std::filesystem::directory_iterator it(data_dir, ec), end; !ec && it != end;
         it.increment(ec)) {
        std::error_code file_ec;
        if (!it->is_regular_file(file_ec)) continue;
        std::wstring extension = it->path().extension().wstring();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
        if (extension != L".nsr") continue;
        add(std::filesystem::path(L"data") / it->path().filename());
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        const std::string left = Lower(a.library.locale);
        const std::string right = Lower(b.library.locale);
        if (left != right) return left < right;
        return Lower(WideToUtf8(a.library.database.wstring())) <
               Lower(WideToUtf8(b.library.database.wstring()));
    });
    std::vector<TranslationLibrary> result;
    result.reserve(entries.size());
    for (auto& entry : entries) result.push_back(std::move(entry.library));
    return result;
}

std::string WideToUtf8(std::wstring_view input) {
    if (input.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input.data(),
                                         static_cast<int>(input.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string output(static_cast<size_t>(size), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input.data(),
                            static_cast<int>(input.size()), output.data(), size, nullptr, nullptr) != size)
        return {};
    return output;
}

bool ParseU64(const std::string& text, uint64_t* value) {
    const char* begin = text.c_str();
    while (*begin && std::isspace(static_cast<unsigned char>(*begin))) ++begin;
    if (!*begin || *begin == '-') return false;
    char* end = nullptr;
    errno = 0;
    const unsigned long long parsed = std::strtoull(begin, &end, 0);
    if (errno || end == begin) return false;
    while (*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
    if (*end) return false;
    *value = static_cast<uint64_t>(parsed);
    return true;
}

bool LoadSettings(const std::filesystem::path& root, Settings* settings, std::string* error) {
    const auto path = root / L"config.ini";
    settings->enabled = ReadBool(path, L"enabled", true);
    settings->fuzzy = ReadBool(path, L"fuzzy", true);
    settings->allow_any_caller = ReadBool(path, L"allow_any_caller", false);
    settings->log_matches = ReadBool(path, L"log_matches", false);
    settings->bridge = ReadBool(path, L"bridge", true);
    const std::string render = Lower(
        WideToUtf8(Trim(ReadIni(path, L"settings", L"caption_render", L"overlay"))));
    if (render == "overlay" || render == "layer" || render == "1" || render == "on") {
        settings->caption_render = kCaptionOverlay;
    } else if (render == "native" || render == "0" || render == "off") {
        settings->caption_render = kCaptionNative;
    } else {
        if (error) *error = "invalid caption_render setting (use overlay or native)";
        return false;
    }
    // 0.4.4/0.4.5 wrote one global style (caption_scale / speaker_color /
    // text_color / outline_color). They remain readable as the fallback for
    // per-category keys that are absent, and are dropped on the next save.
    int legacy_scale = kDefaultCaptionScale;
    uint32_t legacy_speaker = kDefaultSpeakerColor;
    uint32_t legacy_text = kDefaultTextColor;
    uint32_t legacy_outline = kDefaultOutlineColor;
    if (!ReadInt(path, L"caption_scale", kDefaultCaptionScale, kCaptionScaleMin, kCaptionScaleMax,
                 &legacy_scale, error) ||
        !ReadColor(path, L"speaker_color", kDefaultSpeakerColor, &legacy_speaker, error) ||
        !ReadColor(path, L"text_color", kDefaultTextColor, &legacy_text, error) ||
        !ReadColor(path, L"outline_color", kDefaultOutlineColor, &legacy_outline, error)) {
        return false;
    }
    if (!ReadInt(path, L"top_y", kDefaultTopY, kTopYMin, kTopYMax, &settings->top_y, error) ||
        !ReadInt(path, L"bottom_y", kDefaultBottomY, kBottomYMin, kBottomYMax,
                 &settings->bottom_y, error) ||
        !ReadInt(path, L"side_y", kDefaultSideY, kSideYMin, kSideYMax, &settings->side_y, error) ||
        !ReadInt(path, L"side_width", kDefaultSideWidth, kSideWidthMin, kSideWidthMax,
                 &settings->side_width, error) ||
        !ReadInt(path, L"side_inset", kDefaultSideInset, kSideInsetMin, kSideInsetMax,
                 &settings->side_inset, error)) {
        return false;
    }
    for (int i = 0; i < kCaptionCategoryCount; ++i) {
        const std::string name = CaptionCategoryKey(i);
        const std::wstring wide(name.begin(), name.end());
        const std::wstring show_key = L"show_" + wide;
        const std::wstring pos_key = L"pos_" + wide;
        const std::wstring label_key = L"label_" + wide;
        settings->category_show[i] = ReadBool(path, show_key.c_str(), kDefaultCategoryShow[i]);
        settings->category_label[i] = ReadBool(path, label_key.c_str(), kDefaultCategoryLabel[i]);
        const std::string raw = Lower(WideToUtf8(Trim(ReadIni(path, L"settings", pos_key.c_str()))));
        if (raw.empty()) {
            settings->category_pos[i] = kDefaultCategoryPosition[i];
        } else if (!ParseCaptionPosition(raw, &settings->category_pos[i])) {
            if (error) {
                *error = "invalid position setting: pos_" + name +
                         " (use bottom, top, left or right)";
            }
            return false;
        }
        const std::wstring scale_key = L"scale_" + wide;
        const std::wstring speaker_key = L"speaker_color_" + wide;
        const std::wstring text_key = L"text_color_" + wide;
        const std::wstring outline_key = L"outline_color_" + wide;
        if (!ReadInt(path, scale_key.c_str(), legacy_scale, kCaptionScaleMin, kCaptionScaleMax,
                     &settings->category_scale[i], error) ||
            !ReadColor(path, speaker_key.c_str(), legacy_speaker, &settings->category_speaker[i],
                       error) ||
            !ReadColor(path, text_key.c_str(), legacy_text, &settings->category_text[i], error) ||
            !ReadColor(path, outline_key.c_str(), legacy_outline, &settings->category_outline[i],
                       error)) {
            return false;
        }
    }
    int menu_language = kMenuLanguageAuto;
    const std::string language_raw =
        Lower(WideToUtf8(Trim(ReadIni(path, L"settings", L"menu_language", L"auto"))));
    if (!ParseMenuLanguage(language_raw, &menu_language)) {
        if (error) *error = "invalid menu_language setting: " + language_raw;
        return false;
    }
    settings->menu_language = MenuLanguageKey(menu_language);
    const std::string hotkey_raw = WideToUtf8(Trim(ReadIni(path, L"settings", L"menu_hotkey", L"F8")));
    int hotkey_vk = kDefaultMenuHotkey;
    if (!ParseHotkeyName(hotkey_raw, &hotkey_vk)) {
        if (error) {
            *error = "invalid menu_hotkey setting: " + hotkey_raw +
                     " (use e.g. F8, K, Insert; arrows/Enter/Esc/Backspace/Tab are reserved)";
        }
        return false;
    }
    settings->menu_hotkey = HotkeyName(hotkey_vk);
    if (!ReadDouble(path, L"fuzzy_threshold", 0.92, 0.80, 1.0,
                    &settings->fuzzy_threshold, error) ||
        !ReadDouble(path, L"fuzzy_margin", 0.03, 0.0, 0.25,
                    &settings->fuzzy_margin, error)) return false;
    settings->locale = WideToUtf8(Trim(ReadIni(path, L"settings", L"locale", L"zh-Hans")));
    const std::regex locale_pattern("[A-Za-z]{2,3}(-[A-Za-z0-9]{2,8}){0,3}");
    if (!std::regex_match(settings->locale, locale_pattern)) {
        if (error) *error = "invalid BCP-47 locale in config.ini";
        return false;
    }
    const std::wstring database = Trim(ReadIni(path, L"settings", L"database", L"data\\zh-Hans.nsr"));
    if (database.empty() || database.find(L'\0') != std::wstring::npos) {
        if (error) *error = "database path is empty";
        return false;
    }
    settings->database = std::filesystem::path(database);
    return true;
}

namespace {

std::string FormatSetting(double value) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return buffer;
}

bool SplitLines(const std::string& text, std::vector<std::string>* lines) {
    size_t begin = 0;
    while (begin <= text.size()) {
        size_t end = text.find('\n', begin);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(begin, end - begin);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines->push_back(std::move(line));
        if (end == text.size()) break;
        begin = end + 1;
    }
    return true;
}

std::string TrimLeft(const std::string& value) {
    size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) ++begin;
    return value.substr(begin);
}

bool IsSectionHeader(const std::string& line, std::string* name) {
    const std::string trimmed = TrimLeft(line);
    if (trimmed.size() < 2 || trimmed.front() != '[') return false;
    const size_t close = trimmed.find(']');
    if (close == std::string::npos) return false;
    *name = Lower(trimmed.substr(1, close - 1));
    return true;
}

bool ParseAssignment(const std::string& line, std::string* key) {
    const std::string trimmed = TrimLeft(line);
    if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#') return false;
    const size_t equals = trimmed.find('=');
    if (equals == std::string::npos || equals == 0) return false;
    std::string name = trimmed.substr(0, equals);
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
    if (name.empty()) return false;
    *key = Lower(name);
    return true;
}

}  // namespace

bool SaveSettings(const std::filesystem::path& root, const Settings& settings, std::string* error) {
    struct Entry {
        std::string key;
        std::string value;
    };
    std::vector<Entry> entries = {
        {"enabled", settings.enabled ? "1" : "0"},
        {"locale", settings.locale},
        {"database", WideToUtf8(settings.database.wstring())},
        {"fuzzy", settings.fuzzy ? "1" : "0"},
        {"fuzzy_threshold", FormatSetting(settings.fuzzy_threshold)},
        {"fuzzy_margin", FormatSetting(settings.fuzzy_margin)},
        {"allow_any_caller", settings.allow_any_caller ? "1" : "0"},
        {"log_matches", settings.log_matches ? "1" : "0"},
        {"bridge", settings.bridge ? "1" : "0"},
        {"caption_render", settings.caption_render == kCaptionNative ? "native" : "overlay"},
        {"top_y", std::to_string(settings.top_y)},
        {"bottom_y", std::to_string(settings.bottom_y)},
        {"side_y", std::to_string(settings.side_y)},
        {"side_width", std::to_string(settings.side_width)},
        {"side_inset", std::to_string(settings.side_inset)},
        {"menu_language", settings.menu_language.empty() ? "auto" : settings.menu_language},
        {"menu_hotkey", settings.menu_hotkey.empty() ? "F8" : settings.menu_hotkey},
    };
    for (int i = 0; i < kCaptionCategoryCount; ++i) {
        const std::string name = CaptionCategoryKey(i);
        entries.push_back(Entry{"show_" + name, settings.category_show[i] ? "1" : "0"});
        entries.push_back(Entry{"label_" + name, settings.category_label[i] ? "1" : "0"});
        entries.push_back(Entry{"pos_" + name, CaptionPositionKey(settings.category_pos[i])});
        entries.push_back(Entry{"scale_" + name, std::to_string(settings.category_scale[i])});
        entries.push_back(Entry{"speaker_color_" + name, FormatColorHex(settings.category_speaker[i])});
        entries.push_back(Entry{"text_color_" + name, FormatColorHex(settings.category_text[i])});
        entries.push_back(Entry{"outline_color_" + name, FormatColorHex(settings.category_outline[i])});
    }
    const size_t kEntryCount = entries.size();
    std::vector<bool> written(kEntryCount, false);

    const auto path = root / L"config.ini";
    std::vector<std::string> lines;
    {
        std::ifstream input(path, std::ios::binary);
        if (input) {
            std::ostringstream buffer;
            buffer << input.rdbuf();
            SplitLines(buffer.str(), &lines);
        }
    }
    if (lines.empty()) {
        lines.push_back("; GtaNativeSub settings. Paths are relative to the GtaNativeSub folder beside the ASI.");
        lines.push_back("[settings]");
    }

    std::vector<std::string> output;
    output.reserve(lines.size() + kEntryCount);
    bool in_settings = false;
    bool seen_settings = false;
    size_t settings_end = std::string::npos;
    for (const auto& line : lines) {
        std::string header;
        if (IsSectionHeader(line, &header)) {
            if (in_settings) settings_end = output.size();
            in_settings = header == "settings";
            if (in_settings) seen_settings = true;
            output.push_back(line);
            continue;
        }
        if (in_settings) {
            std::string key;
            if (ParseAssignment(line, &key)) {
                bool replaced = false;
                for (size_t i = 0; i < kEntryCount; ++i) {
                    if (key != entries[i].key) continue;
                    output.push_back(entries[i].key + "=" + entries[i].value);
                    written[i] = true;
                    replaced = true;
                    break;
                }
                if (replaced) continue;
                // Retired keys from older versions are dropped on save.
                if (key == "caption_scale" || key == "speaker_color" || key == "text_color" ||
                    key == "outline_color" || key == "caption_x" || key == "caption_y")
                    continue;
            }
        }
        output.push_back(line);
    }
    if (!seen_settings) {
        output.push_back("[settings]");
        settings_end = output.size();
    } else if (in_settings) {
        settings_end = output.size();
    }
    std::vector<std::string> missing;
    for (size_t i = 0; i < kEntryCount; ++i)
        if (!written[i]) missing.push_back(entries[i].key + "=" + entries[i].value);
    if (!missing.empty())
        output.insert(output.begin() + static_cast<std::ptrdiff_t>(settings_end), missing.begin(),
                      missing.end());

    std::string text;
    for (const auto& line : output) {
        text += line;
        text += "\r\n";
    }
    const auto temporary = root / L"config.ini.tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream || !stream.write(text.data(), static_cast<std::streamsize>(text.size()))) {
            if (error) *error = "cannot write config.ini.tmp";
            return false;
        }
    }
    if (!MoveFileExW(temporary.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        if (error) *error = "cannot replace config.ini (error " + std::to_string(GetLastError()) + ")";
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

void Publish(const Settings& settings, Live* live) {
    live->enabled.store(settings.enabled, std::memory_order_relaxed);
    live->fuzzy.store(settings.fuzzy, std::memory_order_relaxed);
    live->allow_any_caller.store(settings.allow_any_caller, std::memory_order_relaxed);
    live->log_matches.store(settings.log_matches, std::memory_order_relaxed);
    live->caption_render.store(settings.caption_render, std::memory_order_relaxed);
    live->top_y.store(settings.top_y, std::memory_order_relaxed);
    live->bottom_y.store(settings.bottom_y, std::memory_order_relaxed);
    live->side_y.store(settings.side_y, std::memory_order_relaxed);
    live->side_width.store(settings.side_width, std::memory_order_relaxed);
    live->side_inset.store(settings.side_inset, std::memory_order_relaxed);
    int menu_language = kMenuLanguageAuto;
    if (!ParseMenuLanguage(settings.menu_language, &menu_language))
        menu_language = kMenuLanguageAuto;
    live->menu_language.store(menu_language, std::memory_order_relaxed);
    int hotkey_vk = kDefaultMenuHotkey;
    if (!ParseHotkeyName(settings.menu_hotkey, &hotkey_vk)) hotkey_vk = kDefaultMenuHotkey;
    live->hotkey_vk.store(hotkey_vk, std::memory_order_relaxed);
    for (int i = 0; i < kCaptionCategoryCount; ++i) {
        live->category_show[i].store(settings.category_show[i], std::memory_order_relaxed);
        live->category_label[i].store(settings.category_label[i], std::memory_order_relaxed);
        live->category_pos[i].store(settings.category_pos[i], std::memory_order_relaxed);
        live->category_scale[i].store(settings.category_scale[i], std::memory_order_relaxed);
        live->category_speaker[i].store(settings.category_speaker[i], std::memory_order_relaxed);
        live->category_text[i].store(settings.category_text[i], std::memory_order_relaxed);
        live->category_outline[i].store(settings.category_outline[i], std::memory_order_relaxed);
    }
    live->fuzzy_threshold.store(settings.fuzzy_threshold, std::memory_order_relaxed);
    live->fuzzy_margin.store(settings.fuzzy_margin, std::memory_order_relaxed);
}

Settings Collect(const Live& live, const Settings& base) {
    Settings result = base;
    result.enabled = live.enabled.load(std::memory_order_relaxed);
    result.fuzzy = live.fuzzy.load(std::memory_order_relaxed);
    result.allow_any_caller = live.allow_any_caller.load(std::memory_order_relaxed);
    result.log_matches = live.log_matches.load(std::memory_order_relaxed);
    result.caption_render = live.caption_render.load(std::memory_order_relaxed);
    result.top_y = live.top_y.load(std::memory_order_relaxed);
    result.bottom_y = live.bottom_y.load(std::memory_order_relaxed);
    result.side_y = live.side_y.load(std::memory_order_relaxed);
    result.side_width = live.side_width.load(std::memory_order_relaxed);
    result.side_inset = live.side_inset.load(std::memory_order_relaxed);
    result.menu_language = MenuLanguageKey(live.menu_language.load(std::memory_order_relaxed));
    result.menu_hotkey = HotkeyName(live.hotkey_vk.load(std::memory_order_relaxed));
    for (int i = 0; i < kCaptionCategoryCount; ++i) {
        result.category_show[i] = live.category_show[i].load(std::memory_order_relaxed);
        result.category_label[i] = live.category_label[i].load(std::memory_order_relaxed);
        result.category_pos[i] = live.category_pos[i].load(std::memory_order_relaxed);
        result.category_scale[i] = live.category_scale[i].load(std::memory_order_relaxed);
        result.category_speaker[i] = live.category_speaker[i].load(std::memory_order_relaxed);
        result.category_text[i] = live.category_text[i].load(std::memory_order_relaxed);
        result.category_outline[i] = live.category_outline[i].load(std::memory_order_relaxed);
    }
    result.fuzzy_threshold = live.fuzzy_threshold.load(std::memory_order_relaxed);
    result.fuzzy_margin = live.fuzzy_margin.load(std::memory_order_relaxed);
    return result;
}

bool LocateSignature(uintptr_t image_base, uint32_t image_size,
                     const std::vector<uint8_t>& needle, uint64_t* rva) {
    if (!image_base || !image_size || !rva || needle.empty() || needle.size() > 64) return false;
    HANDLE process = GetCurrentProcess();
    SIZE_T read = 0;
    IMAGE_DOS_HEADER dos{};
    if (!ReadProcessMemory(process, reinterpret_cast<const void*>(image_base), &dos, sizeof(dos),
                           &read) ||
        read != sizeof(dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
        dos.e_lfanew > 16 * 1024 * 1024)
        return false;
    IMAGE_NT_HEADERS64 nt{};
    if (!ReadProcessMemory(process, reinterpret_cast<const void*>(image_base + dos.e_lfanew), &nt,
                           sizeof(nt), &read) ||
        read != sizeof(nt) || nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return false;
    const WORD count = nt.FileHeader.NumberOfSections;
    if (!count || count > 96) return false;
    const ULONG headers_offset = static_cast<ULONG>(
        dos.e_lfanew + sizeof(nt.Signature) + sizeof(IMAGE_FILE_HEADER) +
        nt.FileHeader.SizeOfOptionalHeader);
    std::vector<IMAGE_SECTION_HEADER> sections(count);
    if (!ReadProcessMemory(process,
                           reinterpret_cast<const void*>(image_base + headers_offset),
                           sections.data(), sections.size() * sizeof(IMAGE_SECTION_HEADER),
                           &read) ||
        read != sections.size() * sizeof(IMAGE_SECTION_HEADER))
        return false;

    constexpr size_t kChunk = 64 * 1024;
    std::vector<uint8_t> buffer(kChunk + 64);
    uint64_t hits = 0, found = 0;
    for (const auto& section : sections) {
        if (!(section.Characteristics & IMAGE_SCN_MEM_EXECUTE) || !section.SizeOfRawData) continue;
        const uint32_t span = std::min(section.Misc.VirtualSize ? section.Misc.VirtualSize
                                                                : section.SizeOfRawData,
                                       section.SizeOfRawData);
        if (!span) continue;
        for (uint32_t offset = 0; offset < span;) {
            const uint32_t want = static_cast<uint32_t>(std::min<size_t>(kChunk, span - offset));
            if (!ReadProcessMemory(process,
                                   reinterpret_cast<const void*>(image_base + section.VirtualAddress +
                                                                 offset),
                                   buffer.data(), want, &read) ||
                read != want)
                break;
            for (size_t i = 0; i + needle.size() <= want; ++i) {
                if (std::memcmp(buffer.data() + i, needle.data(), needle.size()) == 0) {
                    const uint64_t candidate =
                        static_cast<uint64_t>(section.VirtualAddress) + offset + i;
                    if (candidate != found) {
                        found = candidate;
                        ++hits;
                    }
                    if (hits > 1) return false;
                }
            }
            if (want < needle.size()) break;
            offset += want - static_cast<uint32_t>(needle.size() - 1);
        }
    }
    if (hits == 1) {
        *rva = found;
        return true;
    }
    return false;
}

bool SelectProfile(const std::filesystem::path& root, const std::string& build,
                   uint32_t coff_timestamp, uint32_t image_size, bool allow_any_caller,
                   Profile* selected, std::string* error, uintptr_t image_base) {
    if (!coff_timestamp) {
        if (error) *error = "target PE timestamp is unavailable";
        return false;
    }
    const auto directory = root / L"profiles";
    const auto pattern = directory / L"*.ini";
    WIN32_FIND_DATAW data{};
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
        if (error) *error = "profiles directory contains no .ini profile";
        return false;
    }
    int best_specificity = -1;
    int matches = 0;
    std::string last_error;
    do {
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const auto path = directory / data.cFileName;
        Profile candidate;
        candidate.path = path;
        candidate.build = WideToUtf8(Trim(ReadIni(path, L"identity", L"build", L"*")));
        const bool wildcard = candidate.build.empty() || candidate.build == "*";
        if (!wildcard) {
            if (build.empty() || !EqualNoCase(candidate.build, build)) continue;
        }
        const std::string timestamp_text =
            Lower(WideToUtf8(Trim(ReadIni(path, L"identity", L"coff_timestamp"))));
        const bool wildcard_timestamp = timestamp_text.empty() || timestamp_text == "*";
        uint64_t timestamp = 0, declared_size = 0;
        if (wildcard_timestamp) {
            timestamp = coff_timestamp;
        } else if (!ParseU64(timestamp_text, &timestamp) || timestamp == 0 ||
                   timestamp > 0xffffffffULL || timestamp != coff_timestamp) {
            continue;
        }
        const std::string size_text = WideToUtf8(Trim(ReadIni(path, L"identity", L"image_size")));
        if (!size_text.empty()) {
            if (!ParseU64(size_text, &declared_size) || declared_size > 0xffffffffULL) {
                last_error = "invalid image_size in " + WideToUtf8(path.filename().wstring());
                continue;
            }
            if (declared_size && declared_size != image_size) continue;
        }
        candidate.coff_timestamp = static_cast<uint32_t>(timestamp);
        candidate.image_size = static_cast<uint32_t>(declared_size);
        if (!ParseExpected(WideToUtf8(Trim(ReadIni(path, L"hook", L"expected"))), &candidate.expected)) {
            last_error = "expected must contain 8..32 bytes as hexadecimal in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        const std::string rva_text = Lower(WideToUtf8(Trim(ReadIni(path, L"hook", L"rva"))));
        const bool auto_rva = rva_text == "auto";
        if (!auto_rva &&
            (!ParseU64(rva_text, &candidate.lookup_rva) || candidate.lookup_rva == 0 ||
             candidate.lookup_rva > 0xffffffffULL)) {
            last_error = "invalid or missing hook rva in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        if (auto_rva || wildcard_timestamp) {
            if (!image_base || !image_size ||
                !LocateSignature(image_base, image_size, candidate.expected, &candidate.lookup_rva)) {
                last_error = "signature did not uniquely match the running image in " +
                             WideToUtf8(path.filename().wstring());
                continue;
            }
        }
        const std::string kind = Lower(WideToUtf8(Trim(ReadIni(path, L"hook", L"kind", L"text_lookup"))));
        if (kind == "text_lookup") candidate.kind = HookKind::kTextLookup;
        else if (kind == "subtitle_add") candidate.kind = HookKind::kSubtitleAdd;
        else {
            last_error = "unsupported hook kind in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        uint64_t arguments = 0;
        if (!ParseU64(WideToUtf8(Trim(ReadIni(path, L"hook", L"arguments", L"2"))), &arguments) ||
            arguments < 1 || arguments > 4) {
            last_error = "hook arguments must be 1..4 in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        candidate.arguments = static_cast<unsigned>(arguments);
        const std::string encoding = Lower(WideToUtf8(Trim(ReadIni(path, L"hook", L"encoding", L"utf8_ptr"))));
        if (encoding == "utf8_ptr") candidate.encoding = TextEncoding::kUtf8;
        else if (encoding == "utf16_ptr") candidate.encoding = TextEncoding::kUtf16;
        else {
            last_error = "unsupported hook encoding in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        if (candidate.kind == HookKind::kSubtitleAdd &&
            (candidate.arguments != 3 || candidate.encoding != TextEncoding::kUtf8)) {
            last_error = "subtitle_add requires arguments=3 and encoding=utf8_ptr";
            continue;
        }
        const auto read_optional_rva = [&path](const wchar_t* key, uint64_t* output) {
            const std::string text = WideToUtf8(Trim(ReadIni(path, L"subtitle", key)));
            if (text.empty()) {
                *output = 0;
                return true;
            }
            uint64_t value = 0;
            if (!ParseU64(text, &value) || value == 0 || value > 0xffffffffULL) return false;
            *output = value;
            return true;
        };
        if (!read_optional_rva(L"manager_getter_rva", &candidate.subtitle_manager_getter_rva) ||
            !read_optional_rva(L"manager_slot_rva", &candidate.subtitle_manager_slot_rva)) {
            last_error = "invalid [subtitle] manager rva in " +
                         WideToUtf8(path.filename().wstring());
            continue;
        }
        if (!ParseCallers(WideToUtf8(Trim(ReadIni(path, L"callers", L"rvas"))), &candidate.caller_rvas)) {
            last_error = "invalid subtitle caller RVA list in " + WideToUtf8(path.filename().wstring());
            continue;
        }
        if (candidate.caller_rvas.empty() && !allow_any_caller &&
            candidate.kind == HookKind::kTextLookup) {
            last_error = "text_lookup profile has no subtitle callers; set allow_any_caller=1 only for diagnosis";
            continue;
        }
        const int specificity = (wildcard ? 0 : 2) + (wildcard_timestamp ? 0 : 1);
        if (specificity > best_specificity) {
            best_specificity = specificity;
            matches = 1;
            *selected = std::move(candidate);
        } else if (specificity == best_specificity) {
            ++matches;
        }
    } while (FindNextFileW(find, &data));
    FindClose(find);
    if (best_specificity < 0) {
        if (error) *error = last_error.empty() ? "no native subtitle profile matches this game build" : last_error;
        return false;
    }
    if (matches != 1) {
        if (error) *error = "multiple native subtitle profiles have the same match priority";
        return false;
    }
    return true;
}

}  // namespace nsr
