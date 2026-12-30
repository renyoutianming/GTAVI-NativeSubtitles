// GtaNativeSub: native subtitle text replacement across GTA VI PC runtimes.
// Supports VISE (ABI 1.x), ViceHook-compatible hooks (ViceHook / AudacityHook /
// ScriptHookVI), and a hostless MinHook fallback for plain ASI proxy loaders.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <new>
#include <shared_mutex>
#include <string>
#include <vector>

#include "MinHook.h"
#include "bridge.h"
#include "config.h"
#include "i18n.h"
#include "menu.h"
#include "overlay.h"
#include "text_index.h"
#include "update.h"
#include "version.h"
#include "vise.h"

namespace {

HMODULE g_module = nullptr;
CRITICAL_SECTION g_log_lock;
wchar_t g_log_path[MAX_PATH]{};
wchar_t g_root_path[MAX_PATH]{};

const vise_host_api_v1* g_vise_host = nullptr;
const vise_host_api_v1* g_ui_host = nullptr;
CRITICAL_SECTION g_menu_lock;
std::atomic<bool> g_live_ready{false};
vise_handle_t g_hook_handle{};
bool g_vise_mode = false;
std::string g_host_name = "Standalone/MinHook";
std::atomic<bool> g_host_registered{false};
volatile LONG g_script_started = 0;
void (*g_script_wait)(DWORD) = nullptr;
void* (*g_get_game_base)() = nullptr;
const char* LoaderName() { return g_vise_mode ? "VISE" : g_host_name.c_str(); }

nsr::Settings g_settings;
nsr::Live g_live;
nsr::Menu g_menu;
nsr::Profile g_profile;
// The translation map is swapped in whole when the panel switches languages.
// Resolve() callers copy the current shared_ptr under a shared lock; replaced
// maps stay alive for a few seconds (g_retired_index) so a translation string
// already handed to the game stays valid.
std::shared_mutex g_index_lock;
std::shared_ptr<const nsr::TextIndex> g_index;
struct RetiredIndex {
    std::shared_ptr<const nsr::TextIndex> index;
    uint64_t retired_ms = 0;
};
std::vector<RetiredIndex> g_retired_index;  // guarded by g_index_lock
std::string g_active_locale;                // guarded by g_index_lock
std::string g_active_database;              // guarded by g_index_lock (UTF-8)
uint32_t g_map_records = 0;
uintptr_t g_game_base = 0;
uint32_t g_image_size = 0;
void* g_original = nullptr;
std::atomic<bool> g_hook_active{false};
// Subtitle manager pointer seen in the last real subtitle_add call. The audio
// caption bridge reuses it to queue radio / music / NPC / police captions.
std::atomic<uint64_t> g_last_subtitle_manager{0};
// Native subtitle manager lookup from the verified profile ([subtitle] section):
// the game getter returns the manager pointer; the slot is a fallback.
nsr::SubtitleManagerGetter g_subtitle_manager_getter = nullptr;
uint64_t* g_subtitle_manager_slot = nullptr;

struct Counters {
    std::atomic<uint64_t> calls{0};
    std::atomic<uint64_t> caller_filtered{0};
    std::atomic<uint64_t> invalid_text{0};
    std::atomic<uint64_t> unmatched{0};
    std::atomic<uint64_t> ambiguous{0};
    std::atomic<uint64_t> exact{0};
    std::atomic<uint64_t> normalized{0};
    std::atomic<uint64_t> speaker_variant{0};
    std::atomic<uint64_t> fuzzy{0};
};
Counters g_counters;

void Log(const char* format, ...) {
    if (!g_log_path[0]) return;
    EnterCriticalSection(&g_log_lock);
    FILE* file = nullptr;
    if (_wfopen_s(&file, g_log_path, L"ab") == 0 && file) {
        SYSTEMTIME now{};
        GetLocalTime(&now);
        std::fprintf(file, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] ",
                     now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
                     now.wSecond, now.wMilliseconds);
        va_list args;
        va_start(args, format);
        std::vfprintf(file, format, args);
        va_end(args);
        std::fputc('\n', file);
        std::fclose(file);
    }
    LeaveCriticalSection(&g_log_lock);
}

std::filesystem::path Root() { return std::filesystem::path(g_root_path); }

bool IsWritableLogPath(const std::filesystem::path& path) {
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"ab") != 0 || !file) return false;
    std::fclose(file);
    return true;
}

// The ASI may live in plugins\, mods\, mods\<ModName>\ or a launcher-managed
// directory. Locate the payload folder instead of assuming it sits beside the
// ASI, so one package works across launchers that reorganise mod folders.
void ResolveRuntimePaths(const std::filesystem::path& asi_dir) {
    std::vector<std::filesystem::path> roots;
    const std::wstring env_root = []() {
        wchar_t buffer[MAX_PATH]{};
        const DWORD size = GetEnvironmentVariableW(L"GtaNativeSubRoot", buffer, MAX_PATH);
        return size && size < MAX_PATH ? std::wstring(buffer) : std::wstring();
    }();
    if (!env_root.empty()) roots.emplace_back(env_root);
    roots.push_back(asi_dir / L"GtaNativeSub");
    roots.push_back(asi_dir.parent_path() / L"GtaNativeSub");
    roots.push_back(asi_dir.parent_path().parent_path() / L"GtaNativeSub");
    const auto local = []() {
        wchar_t buffer[MAX_PATH]{};
        return GetEnvironmentVariableW(L"LOCALAPPDATA", buffer, MAX_PATH)
                   ? std::filesystem::path(buffer) / L"GtaNativeSub"
                   : std::filesystem::path();
    }();
    if (!local.empty()) roots.push_back(local);
    const auto program_data = []() {
        wchar_t buffer[MAX_PATH]{};
        return GetEnvironmentVariableW(L"PROGRAMDATA", buffer, MAX_PATH)
                   ? std::filesystem::path(buffer) / L"GtaNativeSub"
                   : std::filesystem::path();
    }();
    if (!program_data.empty()) roots.push_back(program_data);

    std::error_code ec;
    std::filesystem::path chosen;
    for (const auto& candidate : roots) {
        if (std::filesystem::is_regular_file(candidate / L"config.ini", ec) &&
            std::filesystem::is_directory(candidate / L"profiles", ec)) {
            chosen = candidate;
            break;
        }
    }
    if (!chosen.empty()) wcsncpy_s(g_root_path, chosen.c_str(), _TRUNCATE);

    std::vector<std::filesystem::path> logs = {
        asi_dir / L"GtaNativeSub.log",
        (chosen.empty() ? asi_dir : chosen.parent_path()) / L"GtaNativeSub.log",
        std::filesystem::temp_directory_path(ec) / L"GtaNativeSub.log",
    };
    for (const auto& candidate : logs) {
        if (candidate.empty() || candidate == std::filesystem::path(L"GtaNativeSub.log")) continue;
        if (IsWritableLogPath(candidate)) {
            wcsncpy_s(g_log_path, candidate.c_str(), _TRUNCATE);
            break;
        }
    }
}

struct HostExports {
    void (*script_register)(HMODULE, void (*)()) = nullptr;
    void (*script_wait)(DWORD) = nullptr;
    void* (*get_game_base)() = nullptr;
    std::string name;
};

// All GTA V-style script hooks (ViceHook, AudacityHook, ScriptHookVI, ...) share
// the same three exports. Probe known names first, then any loaded module so a
// renamed hook DLL still works.
HostExports FindHostExports() {
    static const wchar_t* kKnownHosts[] = {
        L"ViceHook.dll", L"AudacityHook.dll", L"ScriptHookVI.dll",
        L"shvi_core.dll", L"ScriptHookV.dll"};
    const auto probe = [](HMODULE module, std::string name) -> HostExports {
        if (!module) return {};
        auto reg = reinterpret_cast<void (*)(HMODULE, void (*)())>(
            GetProcAddress(module, "scriptRegister"));
        auto wait = reinterpret_cast<void (*)(DWORD)>(
            GetProcAddress(module, "scriptWait"));
        auto base = reinterpret_cast<void* (*)()>(
            GetProcAddress(module, "getGameBase"));
        if (!reg || !wait || !base) return {};
        return HostExports{reg, wait, base, std::move(name)};
    };
    for (const wchar_t* dll : kKnownHosts) {
        HMODULE module = GetModuleHandleW(dll);
        if (!module) continue;
        std::string name = nsr::WideToUtf8(dll);
        const auto dot = name.rfind(".dll");
        if (dot != std::string::npos) name.erase(dot);
        HostExports found = probe(module, name);
        if (found.script_register) return found;
    }
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snapshot != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Module32FirstW(snapshot, &entry)) {
            do {
                HostExports found = probe(entry.hModule, nsr::WideToUtf8(entry.szModule));
                if (found.script_register) {
                    CloseHandle(snapshot);
                    return found;
                }
            } while (Module32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
    return {};
}

std::string LowerString(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::string PathKey(const std::filesystem::path& path) {
    if (path.empty()) return {};
    std::error_code ec;
    const auto absolute = path.is_absolute() ? path : Root() / path;
    auto canonical = std::filesystem::weakly_canonical(absolute, ec);
    if (ec) canonical = absolute.lexically_normal();
    return LowerString(nsr::WideToUtf8(canonical.wstring()));
}

// Loads a translation map into a fresh index and swaps it in atomically, so
// switching the translation language in the panel applies to the next native
// subtitle lookup. The previous map is retired for a few seconds instead of
// being freed at once: translation strings handed to the game point into it.
bool LoadMap(const std::string& locale, const std::filesystem::path& database, nsr::LoadInfo* info,
             std::string* error) {
    auto path = database;
    if (path.is_relative()) path = Root() / path;
    auto next = std::make_shared<nsr::TextIndex>();
    std::string map_error;
    if (!next->Load(path, locale, &map_error)) {
        if (error) *error = map_error;
        return false;
    }
    if (info) *info = next->info();
    {
        std::unique_lock<std::shared_mutex> guard(g_index_lock);
        for (auto it = g_retired_index.begin(); it != g_retired_index.end();) {
            if (GetTickCount64() - it->retired_ms > 5000)
                it = g_retired_index.erase(it);
            else
                ++it;
        }
        if (g_index) g_retired_index.push_back({g_index, GetTickCount64()});
        g_index = next;
        g_active_locale = locale;
        g_active_database = nsr::WideToUtf8(database.wstring());
    }
    return true;
}

void RefreshLibraries() {
    const auto libraries =
        nsr::DiscoverTranslationLibraries(Root(), g_settings.locale, g_settings.database);
    const std::string current = PathKey(g_settings.database);
    int selected = 0;
    for (size_t i = 0; i < libraries.size(); ++i) {
        if (PathKey(libraries[i].database) == current) {
            selected = static_cast<int>(i);
            break;
        }
    }
    g_menu.SetLibraries(libraries, selected);
}

void AttachUiHostWhenReady() {
    if (!g_live_ready.load(std::memory_order_acquire) || !g_ui_host) return;
    EnterCriticalSection(&g_menu_lock);
    if (g_ui_host) g_menu.Attach(g_ui_host, &g_live);
    LeaveCriticalSection(&g_menu_lock);
}

void ScriptWait(DWORD milliseconds) {
    if (g_vise_mode) {
        if (g_vise_host && g_vise_host->script_wait)
            g_vise_host->script_wait(g_vise_host->ctx, static_cast<double>(milliseconds));
        else
            Sleep(milliseconds);
    } else if (g_script_wait) {
        g_script_wait(milliseconds);
    } else {
        Sleep(milliseconds);
    }
}

struct TargetImage {
    uintptr_t base = 0;
    uint32_t timestamp = 0;
    uint32_t size = 0;
    std::string build;
};

bool ReadPeIdentity(uintptr_t base, uint32_t* timestamp, uint32_t* size) {
    if (!base) return false;
    IMAGE_DOS_HEADER dos{};
    SIZE_T read = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base), &dos,
                           sizeof(dos), &read) || read != sizeof(dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew <= 0 || dos.e_lfanew > 16 * 1024 * 1024)
        return false;
    IMAGE_NT_HEADERS64 nt{};
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + dos.e_lfanew),
                           &nt, sizeof(nt), &read) || read != sizeof(nt) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return false;
    *timestamp = nt.FileHeader.TimeDateStamp;
    *size = nt.OptionalHeader.SizeOfImage;
    return *timestamp != 0 && *size != 0;
}

// Verified 16-byte prologue of subtitle_add in the Scarlett game image. The
// profile's expected= bytes are still checked against the live image before
// hooking; this signature is only used to identify which loaded module is the
// game image when no host supplies getGameBase / target_image.
const std::vector<uint8_t> kStandaloneGameSignature = {
    0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83,
    0xEC, 0x20, 0x4D, 0x89, 0xC6, 0x89, 0xD5, 0x48};

TargetImage FindStandaloneGameImage() {
    const auto matches = [](uintptr_t base, uint32_t size) {
        uint64_t rva = 0;
        return base && size && size >= 32u * 1024u * 1024u &&
               nsr::LocateSignature(base, size, kStandaloneGameSignature, &rva);
    };
    const uintptr_t main_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    uint32_t main_ts = 0, main_size = 0;
    if (ReadPeIdentity(main_base, &main_ts, &main_size) && matches(main_base, main_size)) {
        return TargetImage{main_base, main_ts, main_size, "<standalone>"};
    }
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snapshot != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Module32FirstW(snapshot, &entry)) {
            do {
                const uintptr_t base = reinterpret_cast<uintptr_t>(entry.modBaseAddr);
                if (base == main_base) continue;
                uint32_t ts = 0, size = 0;
                if (ReadPeIdentity(base, &ts, &size) && matches(base, size)) {
                    CloseHandle(snapshot);
                    return TargetImage{base, ts, size, "<standalone>"};
                }
            } while (Module32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
    return {};
}

TargetImage GetTargetImage() {
    TargetImage target;
    if (g_vise_mode) {
        if (!g_vise_host || !g_vise_host->target_image) return target;
        vise_target_image_info_v1 info{};
        info.size = sizeof(info);
        if (g_vise_host->target_image(g_vise_host->ctx, &info) != VISE_OK) return target;
        target.base = static_cast<uintptr_t>(info.base_address);
        target.timestamp = info.coff_timestamp;
        target.size = static_cast<uint32_t>(std::min<uint64_t>(info.image_size, 0xffffffffULL));
        if (info.build.data && info.build.len)
            target.build.assign(info.build.data, info.build.len);
    } else {
        target.base = g_get_game_base ? reinterpret_cast<uintptr_t>(g_get_game_base()) : 0;
    }
    if (!target.base && !g_vise_mode) target = FindStandaloneGameImage();
    uint32_t pe_timestamp = 0, pe_size = 0;
    if (ReadPeIdentity(target.base, &pe_timestamp, &pe_size)) {
        if (target.timestamp && target.timestamp != pe_timestamp) {
            Log("target identity mismatch: host timestamp=%08x PE timestamp=%08x",
                target.timestamp, pe_timestamp);
            target.base = 0;
            return target;
        }
        if (target.size && target.size != pe_size) {
            Log("target image size mismatch: host=%u PE=%u", target.size, pe_size);
            target.base = 0;
            return target;
        }
        target.timestamp = pe_timestamp;
        target.size = pe_size;
    }
    return target;
}

constexpr size_t kInvalidLength = std::numeric_limits<size_t>::max();

size_t SafeStringLengthA(const char* text, size_t maximum) {
    if (!text) return kInvalidLength;
    __try {
        for (size_t i = 0; i < maximum; ++i) {
            if (text[i] == '\0') return i;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return kInvalidLength;
    }
    return kInvalidLength;
}

size_t SafeStringLengthW(const char16_t* text, size_t maximum) {
    if (!text) return kInvalidLength;
    __try {
        for (size_t i = 0; i < maximum; ++i) {
            if (text[i] == 0) return i;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return kInvalidLength;
    }
    return kInvalidLength;
}

bool CallerAllowed(uintptr_t return_address) {
    if (g_profile.caller_rvas.empty())
        return g_profile.kind == nsr::HookKind::kSubtitleAdd ||
               g_live.allow_any_caller.load(std::memory_order_relaxed);
    if (!g_game_base || return_address <= g_game_base || !g_image_size) return false;
    const uint64_t offset = return_address - g_game_base;
    if (offset >= g_image_size) return false;
    return std::binary_search(g_profile.caller_rvas.begin(), g_profile.caller_rvas.end(),
                              static_cast<uint32_t>(offset));
}

std::string LogText(std::string_view value) {
    std::string result;
    for (size_t i = 0; i < value.size() && result.size() < 320; ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (c == '\r' || c == '\n' || c == '\t') result.push_back(' ');
        else if (c >= 0x20 || c >= 0x80) result.push_back(static_cast<char>(c));
    }
    if (value.size() > 320) result.append("...");
    return result;
}

const void* ReplaceResult(const void* original, uintptr_t caller, bool eligible) {
    ++g_counters.calls;
    if (!eligible || !CallerAllowed(caller)) {
        ++g_counters.caller_filtered;
        if (g_live.log_matches.load(std::memory_order_relaxed))
            Log("FILTER caller=%p active=%d", reinterpret_cast<void*>(caller), eligible ? 1 : 0);
        return original;
    }
    std::string source;
    if (g_profile.encoding == nsr::TextEncoding::kUtf8) {
        const auto text = static_cast<const char*>(original);
        const size_t length = SafeStringLengthA(text, 65536);
        if (length == kInvalidLength || length == 0) {
            ++g_counters.invalid_text;
            return original;
        }
        source.assign(text, length);
    } else {
        const auto text = static_cast<const char16_t*>(original);
        const size_t length = SafeStringLengthW(text, 32768);
        if (length == kInvalidLength || length == 0 ||
            !nsr::Utf16ToUtf8(std::u16string_view(text, length), &source)) {
            ++g_counters.invalid_text;
            return original;
        }
    }
    std::shared_ptr<const nsr::TextIndex> index;
    {
        std::shared_lock<std::shared_mutex> guard(g_index_lock);
        index = g_index;
    }
    if (!index) {
        ++g_counters.unmatched;
        return original;
    }
    const nsr::Match match = index->Resolve(source, g_live.fuzzy.load(std::memory_order_relaxed),
                                            g_live.fuzzy_threshold.load(std::memory_order_relaxed),
                                            g_live.fuzzy_margin.load(std::memory_order_relaxed));
    if (!match.found()) {
        if (match.kind == nsr::MatchKind::kAmbiguous) ++g_counters.ambiguous;
        else ++g_counters.unmatched;
        if (g_live.log_matches.load(std::memory_order_relaxed))
            Log("MISS kind=%u source=\"%s\"", static_cast<unsigned>(match.kind), LogText(source).c_str());
        return original;
    }
    switch (match.kind) {
        case nsr::MatchKind::kExact: ++g_counters.exact; break;
        case nsr::MatchKind::kNormalized: ++g_counters.normalized; break;
        case nsr::MatchKind::kSpeakerVariant: ++g_counters.speaker_variant; break;
        case nsr::MatchKind::kFuzzy: ++g_counters.fuzzy; break;
        default: break;
    }
    if (g_live.log_matches.load(std::memory_order_relaxed)) {
        Log("MATCH kind=%u score=%.4f resource=%u source=\"%s\" target=\"%s\"",
            static_cast<unsigned>(match.kind), match.similarity, match.cue->resource,
            LogText(source).c_str(), LogText(match.cue->translation).c_str());
    }
    if (g_profile.encoding == nsr::TextEncoding::kUtf8)
        return match.cue->translation.c_str();

    thread_local std::array<std::u16string, 16> ring;
    thread_local size_t ring_position = 0;
    auto& slot = ring[ring_position++ % ring.size()];
    if (!nsr::Utf8ToUtf16(match.cue->translation, &slot)) return original;
    return slot.c_str();
}

using Lookup1 = const void* (*)(uint64_t);
using Lookup2 = const void* (*)(uint64_t, uint64_t);
using Lookup3 = const void* (*)(uint64_t, uint64_t, uint64_t);
using Lookup4 = const void* (*)(uint64_t, uint64_t, uint64_t, uint64_t);
using SubtitleAdd = int (*)(uint64_t, uint32_t, const char*);

bool Eligible() {
    return g_hook_active.load(std::memory_order_acquire) &&
           g_live.enabled.load(std::memory_order_relaxed);
}

const void* Detour1(uint64_t a) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool eligible = Eligible();
    const void* result = g_original ? reinterpret_cast<Lookup1>(g_original)(a) : nullptr;
    return ReplaceResult(result, caller, eligible);
}
const void* Detour2(uint64_t a, uint64_t b) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool eligible = Eligible();
    const void* result = g_original ? reinterpret_cast<Lookup2>(g_original)(a, b) : nullptr;
    return ReplaceResult(result, caller, eligible);
}
const void* Detour3(uint64_t a, uint64_t b, uint64_t c) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool eligible = Eligible();
    const void* result = g_original ? reinterpret_cast<Lookup3>(g_original)(a, b, c) : nullptr;
    return ReplaceResult(result, caller, eligible);
}
const void* Detour4(uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool eligible = Eligible();
    const void* result = g_original ? reinterpret_cast<Lookup4>(g_original)(a, b, c, d) : nullptr;
    return ReplaceResult(result, caller, eligible);
}

int DetourSubtitleAdd(uint64_t manager, uint32_t duration, const char* text) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool eligible = Eligible();
    if (manager) g_last_subtitle_manager.store(manager, std::memory_order_relaxed);
    const char* replacement = static_cast<const char*>(ReplaceResult(text, caller, eligible));
    if (!g_original) return 0;
    return reinterpret_cast<SubtitleAdd>(g_original)(manager, duration, replacement);
}

void* SelectDetour(unsigned arguments) {
    switch (arguments) {
        case 1: return reinterpret_cast<void*>(&Detour1);
        case 2: return reinterpret_cast<void*>(&Detour2);
        case 3: return reinterpret_cast<void*>(&Detour3);
        case 4: return reinterpret_cast<void*>(&Detour4);
        default: return nullptr;
    }
}

bool InstallHook() {
    if (!g_game_base || g_profile.lookup_rva >= g_image_size ||
        g_profile.lookup_rva + g_profile.expected.size() > g_image_size) {
        Log("hook RVA is outside target image");
        return false;
    }
    const auto target = reinterpret_cast<void*>(g_game_base + g_profile.lookup_rva);
    std::array<uint8_t, VISE_HOOK_MAX_EXPECTED_BYTES> actual{};
    SIZE_T read = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), target, actual.data(), g_profile.expected.size(), &read) ||
        read != g_profile.expected.size() ||
        std::memcmp(actual.data(), g_profile.expected.data(), g_profile.expected.size()) != 0) {
        Log("hook expected-byte check failed at RVA=0x%llx",
            static_cast<unsigned long long>(g_profile.lookup_rva));
        return false;
    }
    void* detour = g_profile.kind == nsr::HookKind::kSubtitleAdd
        ? reinterpret_cast<void*>(&DetourSubtitleAdd) : SelectDetour(g_profile.arguments);
    if (!detour) return false;

    if (g_vise_mode) {
        if (!g_vise_host || !g_vise_host->register_hook || g_vise_host->abi_minor < 6) {
            Log("VISE hooks capability requires ABI 1.6 or newer");
            return false;
        }
        vise_hook_desc_v1 desc{};
        desc.size = sizeof(desc);
        desc.target_rva = g_profile.lookup_rva;
        desc.detour = detour;
        desc.original = &g_original;
        desc.expected = g_profile.expected.data();
        desc.expected_len = static_cast<uint32_t>(g_profile.expected.size());
        const vise_status_t status = g_vise_host->register_hook(g_vise_host->ctx, &desc, &g_hook_handle);
        if (status != VISE_OK || !g_original) {
            Log("VISE register_hook failed: status=%d (%s)", static_cast<int>(status),
                vise_status_name(status));
            return false;
        }
    } else {
        MH_STATUS status = MH_Initialize();
        if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) {
            Log("MH_Initialize failed: %s", MH_StatusToString(status));
            return false;
        }
        status = MH_CreateHook(target, detour, &g_original);
        if (status != MH_OK || !g_original) {
            Log("MH_CreateHook failed: %s", MH_StatusToString(status));
            MH_Uninitialize();
            return false;
        }
        status = MH_EnableHook(target);
        if (status != MH_OK) {
            Log("MH_EnableHook failed: %s", MH_StatusToString(status));
            MH_RemoveHook(target);
            MH_Uninitialize();
            return false;
        }
    }
    g_hook_active.store(true, std::memory_order_release);
    return true;
}

DWORD WINAPI InitializationWorker(LPVOID parameter) {
    std::unique_ptr<TargetImage> owned(static_cast<TargetImage*>(parameter));
    if (!owned) return 0;
    TargetImage target = std::move(*owned);
    g_game_base = target.base;
    g_image_size = target.size;
    nsr::overlay::SetLog(&Log);
    nsr::overlay::SetLive(&g_live);
    Log("GtaNativeSub " NSR_VERSION " loader=%s base=%p image_size=%u timestamp=%08x build=%s",
        LoaderName(), reinterpret_cast<void*>(target.base), target.size,
        target.timestamp, target.build.empty() ? "<unknown>" : target.build.c_str());

    char build_buffer[192]{};
    std::snprintf(build_buffer, sizeof(build_buffer), "loader %s    build %s    timestamp %08x",
                  LoaderName(),
                  target.build.empty() ? "<unknown>" : target.build.c_str(), target.timestamp);
    const std::string build_line = build_buffer;
    const auto status = [&build_line](const std::string& state) {
        g_menu.SetStatus(build_line, state);
        Log("status: %s", state.c_str());
    };

    // The settings menu is registered before anything else so a configuration or
    // profile problem is visible in game instead of only in the log file.
    if (g_vise_mode) {
        g_menu.Attach(g_vise_host, &g_live);
    } else if (g_ui_host) {
        AttachUiHostWhenReady();
    } else {
        Log("settings menu is waiting for a VISE-compatible UI host");
    }

    std::string error;
    if (!nsr::LoadSettings(Root(), &g_settings, &error)) {
        status("config.ini error: " + error);
        return 0;
    }
    nsr::Publish(g_settings, &g_live);
    g_menu.SetLocale(g_settings.locale);
    RefreshLibraries();
    g_live_ready.store(true, std::memory_order_release);
    AttachUiHostWhenReady();
    if (!g_settings.enabled)
        Log("disabled in config.ini; the hook stays installed in pass-through mode");

    if (!nsr::SelectProfile(Root(), target.build, target.timestamp, target.size,
                            g_settings.allow_any_caller, &g_profile, &error, target.base)) {
        status("no profile for this build: " + error);
        return 0;
    }
    Log("profile=%s kind=%s lookup_rva=0x%llx arguments=%u encoding=%s callers=%zu",
        nsr::WideToUtf8(g_profile.path.filename().wstring()).c_str(),
        g_profile.kind == nsr::HookKind::kSubtitleAdd ? "subtitle_add" : "text_lookup",
        static_cast<unsigned long long>(g_profile.lookup_rva), g_profile.arguments,
        g_profile.encoding == nsr::TextEncoding::kUtf8 ? "utf8_ptr" : "utf16_ptr",
        g_profile.caller_rvas.size());

    const auto load_map = [&]() -> bool {
        nsr::LoadInfo info{};
        std::string map_error;
        if (!LoadMap(g_settings.locale, g_settings.database, &info, &map_error)) {
            status("translation map error: " + map_error);
            return false;
        }
        g_map_records = info.records;
        char line[192]{};
        std::snprintf(line, sizeof(line), "hook active    map %u records    %s", info.records,
                      nsr::WideToUtf8(g_profile.path.filename().wstring()).c_str());
        g_menu.SetStatus(build_line, line);
        return true;
    };
    if (!load_map()) return 0;
    {
        std::shared_lock<std::shared_mutex> guard(g_index_lock);
        const nsr::LoadInfo info = g_index ? g_index->info() : nsr::LoadInfo{};
        Log("translation map loaded: records=%u exact_keys=%u loose_keys=%u locale=%s",
            info.records, info.exact_keys, info.loose_keys, g_settings.locale.c_str());
    }
    if (!InstallHook()) {
        status("hook not installed; see GtaNativeSub.log");
        return 0;
    }
    Log("native subtitle hook installed; fuzzy=%d threshold=%.3f margin=%.3f any_caller=%d",
        g_live.fuzzy.load() ? 1 : 0, g_live.fuzzy_threshold.load(), g_live.fuzzy_margin.load(),
        g_live.allow_any_caller.load() ? 1 : 0);
    if (g_profile.kind == nsr::HookKind::kSubtitleAdd && g_settings.bridge) {
        const auto fits = [](uint64_t rva, uint64_t size) {
            return g_game_base && g_image_size && rva && rva < g_image_size &&
                   size <= static_cast<uint64_t>(g_image_size) - rva;
        };
        if (g_profile.subtitle_manager_getter_rva) {
            if (fits(g_profile.subtitle_manager_getter_rva, 1)) {
                g_subtitle_manager_getter = reinterpret_cast<nsr::SubtitleManagerGetter>(
                    g_game_base + g_profile.subtitle_manager_getter_rva);
            } else {
                Log("subtitle manager getter RVA 0x%llx is outside the target image; ignored",
                    static_cast<unsigned long long>(g_profile.subtitle_manager_getter_rva));
            }
        }
        if (g_profile.subtitle_manager_slot_rva) {
            if (fits(g_profile.subtitle_manager_slot_rva, sizeof(uint64_t))) {
                g_subtitle_manager_slot =
                    reinterpret_cast<uint64_t*>(g_game_base + g_profile.subtitle_manager_slot_rva);
            } else {
                Log("subtitle manager slot RVA 0x%llx is outside the target image; ignored",
                    static_cast<unsigned long long>(g_profile.subtitle_manager_slot_rva));
            }
        }
        Log("subtitle manager source: getter_rva=0x%llx slot_rva=0x%llx",
            static_cast<unsigned long long>(g_profile.subtitle_manager_getter_rva),
            static_cast<unsigned long long>(g_profile.subtitle_manager_slot_rva));
        nsr::StartCaptionBridge(Root(), Root().parent_path(),
                                reinterpret_cast<nsr::SubtitleAddFn>(g_original),
                                g_subtitle_manager_getter, g_subtitle_manager_slot,
                                &g_last_subtitle_manager, &g_live.enabled, &g_live, &Log);
        g_menu.SetBridgeLine(nsr::CaptionBridgeSummary());
    } else if (!g_settings.bridge) {
        Log("caption bridge disabled in config.ini (bridge=0)");
        g_menu.SetBridgeLine("音频字幕桥：已禁用 (bridge=0)");
    }

    uint64_t last_stats = GetTickCount64();
    uint64_t last_update_version = 0;
    for (;;) {
        Sleep(200);
        if (nsr::update::ConsumeChange(&last_update_version))
            g_menu.SetUpdateState(nsr::update::Status());
        const unsigned actions = g_menu.TakeActions();
        if (actions == nsr::kMenuActionNone) {
            // no menu interaction this tick
        } else {
            if (actions & nsr::kMenuActionClosePage) g_menu.LeavePausePage();
            if (actions & nsr::kMenuActionChangeLibrary) {
                nsr::TranslationLibrary choice;
                if (g_menu.SelectedLibrary(&choice)) {
                    const std::string old_locale = g_settings.locale;
                    const auto old_database = g_settings.database;
                    g_settings.locale = choice.locale;
                    g_settings.database = choice.database;
                    g_menu.SetLocale(g_settings.locale);
                    if (load_map()) {
                        Log("translation library switched: locale=%s database=%s records=%u",
                            g_settings.locale.c_str(),
                            nsr::WideToUtf8(g_settings.database.wstring()).c_str(),
                            g_map_records);
                        std::string save_error;
                        if (!nsr::SaveSettings(Root(), nsr::Collect(g_live, g_settings),
                                               &save_error))
                            Log("settings save failed: %s", save_error.c_str());
                        RefreshLibraries();
                    } else {
                        Log("translation library switch failed: locale=%s database=%s",
                            g_settings.locale.c_str(),
                            nsr::WideToUtf8(g_settings.database.wstring()).c_str());
                        g_settings.locale = old_locale;
                        g_settings.database = old_database;
                        g_menu.SetLocale(g_settings.locale);
                        load_map();
                        RefreshLibraries();
                    }
                } else {
                    RefreshLibraries();
                }
            }
            if (actions & nsr::kMenuActionReset) {
                nsr::Settings defaults;
                defaults.locale = g_settings.locale;
                defaults.database = g_settings.database;
                nsr::Publish(defaults, &g_live);
                Log("settings restored to defaults");
            }
            if (actions & (nsr::kMenuActionSave | nsr::kMenuActionReset)) {
                const nsr::Settings snapshot = nsr::Collect(g_live, g_settings);
                std::string save_error;
                if (nsr::SaveSettings(Root(), snapshot, &save_error)) {
                    g_settings.fuzzy = snapshot.fuzzy;
                    g_settings.allow_any_caller = snapshot.allow_any_caller;
                    g_settings.log_matches = snapshot.log_matches;
                    g_settings.fuzzy_threshold = snapshot.fuzzy_threshold;
                    g_settings.fuzzy_margin = snapshot.fuzzy_margin;
                    g_settings.enabled = snapshot.enabled;
                    g_settings.caption_render = snapshot.caption_render;
                    g_settings.top_y = snapshot.top_y;
                    g_settings.bottom_y = snapshot.bottom_y;
                    g_settings.side_y = snapshot.side_y;
                    g_settings.side_width = snapshot.side_width;
                    g_settings.side_inset = snapshot.side_inset;
                    g_settings.menu_language = snapshot.menu_language;
                    g_settings.menu_hotkey = snapshot.menu_hotkey;
                    g_settings.category_show = snapshot.category_show;
                    g_settings.category_pos = snapshot.category_pos;
                    g_settings.category_scale = snapshot.category_scale;
                    g_settings.category_speaker = snapshot.category_speaker;
                    g_settings.category_text = snapshot.category_text;
                    g_settings.category_outline = snapshot.category_outline;
                    Log("settings saved: enabled=%d fuzzy=%d threshold=%.2f margin=%.2f "
                        "any_caller=%d log=%d | caption %s menu_language=%s menu_hotkey=%s "
                        "top=%d bottom=%d side=%d side_width=%d side_inset=%d",
                        snapshot.enabled ? 1 : 0, snapshot.fuzzy ? 1 : 0,
                        snapshot.fuzzy_threshold, snapshot.fuzzy_margin,
                        snapshot.allow_any_caller ? 1 : 0, snapshot.log_matches ? 1 : 0,
                        snapshot.caption_render == nsr::kCaptionNative ? "native" : "overlay",
                        snapshot.menu_language.c_str(), snapshot.menu_hotkey.c_str(),
                        snapshot.top_y, snapshot.bottom_y, snapshot.side_y,
                        snapshot.side_width, snapshot.side_inset);
                    for (int category = 0; category < nsr::kCaptionCategoryCount; ++category) {
                        Log("caption category %s: show=%d position=%s scale=%d speaker=%s text=%s "
                            "outline=%s",
                            nsr::CaptionCategoryKey(category),
                            snapshot.category_show[category] ? 1 : 0,
                            nsr::CaptionPositionKey(snapshot.category_pos[category]),
                            snapshot.category_scale[category],
                            nsr::FormatColorHex(snapshot.category_speaker[category]).c_str(),
                            nsr::FormatColorHex(snapshot.category_text[category]).c_str(),
                            nsr::FormatColorHex(snapshot.category_outline[category]).c_str());
                    }
                } else {
                    Log("settings save failed: %s", save_error.c_str());
                }
            }
            if (actions & nsr::kMenuActionReload) {
                if (load_map())
                    Log("translation map reloaded: records=%u", g_map_records);
                else
                    Log("translation map reload failed");
            }
            if (actions & nsr::kMenuActionCheckUpdates) {
                Log("checking mod and translation updates");
                nsr::update::StartCheck(Root(), g_settings.locale);
            }
            if (actions & nsr::kMenuActionUpdateMod) {
                Log("preparing mod update");
                nsr::update::StartPrepare(nsr::update::Kind::kMod, Root(), g_settings.locale,
                                          GetCurrentProcessId());
            }
            if (actions & nsr::kMenuActionUpdateTranslation) {
                Log("preparing translation update");
                nsr::update::StartPrepare(nsr::update::Kind::kTranslation, Root(),
                                          g_settings.locale, GetCurrentProcessId());
            }
        }
        if (!g_retired_index.empty()) {
            // Retired translation maps stay alive a few seconds so strings
            // already returned to the game remain valid, then are freed.
            std::unique_lock<std::shared_mutex> guard(g_index_lock);
            const uint64_t now = GetTickCount64();
            while (!g_retired_index.empty() && now - g_retired_index.front().retired_ms > 5000)
                g_retired_index.erase(g_retired_index.begin());
        }
        const uint64_t now = GetTickCount64();
        if (now - last_stats < 10000) continue;
        last_stats = now;
        g_menu.SetBridgeLine(nsr::CaptionBridgeSummary());
        Log("stats calls=%llu replaced=%llu exact=%llu normalized=%llu speaker=%llu fuzzy=%llu "
            "unmatched=%llu ambiguous=%llu filtered=%llu invalid=%llu | bridge overlay=%llu native=%llu failed=%llu",
            static_cast<unsigned long long>(g_counters.calls.load()),
            static_cast<unsigned long long>(g_counters.exact.load() + g_counters.normalized.load() +
                                            g_counters.speaker_variant.load() + g_counters.fuzzy.load()),
            static_cast<unsigned long long>(g_counters.exact.load()),
            static_cast<unsigned long long>(g_counters.normalized.load()),
            static_cast<unsigned long long>(g_counters.speaker_variant.load()),
            static_cast<unsigned long long>(g_counters.fuzzy.load()),
            static_cast<unsigned long long>(g_counters.unmatched.load()),
            static_cast<unsigned long long>(g_counters.ambiguous.load()),
            static_cast<unsigned long long>(g_counters.caller_filtered.load()),
            static_cast<unsigned long long>(g_counters.invalid_text.load()),
            static_cast<unsigned long long>(nsr::CaptionBridgeOverlayCount()),
            static_cast<unsigned long long>(nsr::CaptionBridgeNativeCount()),
            static_cast<unsigned long long>(nsr::CaptionBridgeFailedCount()));
    }
}

void ScriptMain() {
    TargetImage target;
    for (uint64_t waits = 0; !target.base; ++waits) {
        if (waits == 0 || waits % 10 == 0) Log("waiting for target game image");
        ScriptWait(1000);
        target = GetTargetImage();
    }
    auto* state = new (std::nothrow) TargetImage(std::move(target));
    if (!state) {
        Log("cannot allocate initialization state");
        return;
    }
    HANDLE worker = CreateThread(nullptr, 0, &InitializationWorker, state, 0, nullptr);
    if (!worker) {
        delete state;
        Log("cannot create initialization worker: error=%lu", GetLastError());
        return;
    }
    CloseHandle(worker);
    Log("native subtitle initialization moved to worker thread");
}

void VISE_CALL ViseScriptEntry(void*) {
    if (InterlockedCompareExchange(&g_script_started, 1, 0) == 0) ScriptMain();
}

// With a plain proxy-DLL ASI loader (xinput1_4.dll / dinput8.dll / winmm.dll /
// dxgi.dll) or manual injection, no scriptRegister exists. Wait briefly for a
// host to appear; otherwise drive ScriptMain on our own thread and let
// InstallHook() attach MinHook directly.
DWORD WINAPI StandaloneCompatWorker(LPVOID) {
    Sleep(2500);
    if (g_host_registered.load(std::memory_order_acquire)) return 0;
    if (InterlockedCompareExchange(&g_script_started, 1, 0) != 0) return 0;
    Log("no script host detected; starting standalone MinHook compatibility mode");
    ScriptMain();
    return 0;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    g_module = module;
    DisableThreadLibraryCalls(module);
    InitializeCriticalSection(&g_log_lock);
    InitializeCriticalSection(&g_menu_lock);
    wchar_t module_path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(module, module_path, MAX_PATH);
    if (length && length < MAX_PATH) {
        ResolveRuntimePaths(std::filesystem::path(module_path).parent_path());
    }
    HostExports host = FindHostExports();
    if (host.script_register) {
        g_host_name = host.name;
        g_script_wait = host.script_wait;
        g_get_game_base = host.get_game_base;
        g_host_registered.store(true, std::memory_order_release);
        if (InterlockedCompareExchange(&g_script_started, 1, 0) == 0) {
            Log("%s detected; registering native subtitle script", g_host_name.c_str());
            host.script_register(module, &ScriptMain);
        }
    } else {
        Log("no script host exports at attach; waiting for VISE or standalone fallback");
        HANDLE thread = CreateThread(nullptr, 0, &StandaloneCompatWorker, nullptr, 0, nullptr);
        if (thread) CloseHandle(thread);
        else Log("cannot start standalone fallback worker: error=%lu", GetLastError());
    }
    return TRUE;
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    static const char name[] = "GtaNativeSub Native Subtitle Replacer";
    static const char version[] = NSR_VERSION;
    static const char author[] = "GtaNativeSub contributors";
    if (info) {
        info->size = sizeof(*info);
        info->abi_major = VISE_ABI_MAJOR;
        info->abi_minor = VISE_ABI_MINOR;
        info->name = {name, sizeof(name) - 1};
        info->version = {version, sizeof(version) - 1};
        info->author = {author, sizeof(author) - 1};
    }
    if (!vise_host_compatible(host)) {
        Log("VISE ABI is incompatible");
        return VISE_ERR_ABI_MISMATCH;
    }
    if (!host->register_script || !host->script_wait || !host->target_image) {
        Log("VISE host is missing required script/target APIs");
        return VISE_ERR_NOT_SUPPORTED;
    }
    if (InterlockedCompareExchange(&g_script_started, 0, 0) != 0) {
        g_ui_host = host;
        AttachUiHostWhenReady();
        Log("VISE-compatible UI host attached; subtitle hook stays on ViceHook");
        return VISE_OK;
    }
    g_vise_host = host;
    g_vise_mode = true;
    g_host_name = "VISE";
    g_host_registered.store(true, std::memory_order_release);
    vise_handle_t handle{};
    const vise_status_t status = host->register_script(host->ctx, &ViseScriptEntry, nullptr, &handle);
    if (status != VISE_OK) {
        Log("VISE register_script failed: status=%d (%s)", static_cast<int>(status),
            vise_status_name(status));
        g_vise_host = nullptr;
        g_vise_mode = false;
        return status;
    }
    Log("VISE plugin initialized: abi=%u.%u script_handle=%u", host->abi_major,
        host->abi_minor, handle.id);
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    g_hook_active.store(false, std::memory_order_release);
    nsr::StopCaptionBridge();
    EnterCriticalSection(&g_menu_lock);
    if (g_ui_host == host) g_ui_host = nullptr;
    g_menu.Detach();
    LeaveCriticalSection(&g_menu_lock);
    Log("GtaNativeSub shutdown");
}

// ---- test / diagnostics exports ---------------------------------------------
// Used by tests\test_integration.cpp (loaded with GetProcAddress) to inspect
// the self-drawn overlay without taking a screenshot.

extern "C" __declspec(dllexport) int nsr_test_overlay_panel(char* buffer, int size) {
    const std::string text = nsr::overlay::DebugPanelText();
    const bool visible = text.rfind("visible=1", 0) == 0;
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return visible ? 1 : 0;
}

extern "C" __declspec(dllexport) int nsr_test_overlay_caption(char* buffer, int size) {
    const std::string text = nsr::overlay::DebugCaptionLog();
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return text.empty() ? 0 : 1;
}

// Live caption style as seen by the overlay/bridge: render mode, placement
// ranges, menu language and per-category visibility, position, scale and
// colours, e.g.
// render=overlay top=7 bottom=88 side=52 side_width=26 side_inset=3 menu_language=auto
// show_radio=1 pos_radio=top scale_radio=100 speaker_radio=#D9A6FF ...
extern "C" __declspec(dllexport) int nsr_test_caption_style(char* buffer, int size) {
    std::string text;
    {
        char line[320]{};
        std::snprintf(line, sizeof(line),
                      "render=%s top=%d bottom=%d side=%d side_width=%d side_inset=%d "
                      "menu_language=%s",
                      g_live.caption_render.load(std::memory_order_relaxed) == nsr::kCaptionNative
                          ? "native"
                          : "overlay",
                      g_live.top_y.load(std::memory_order_relaxed),
                      g_live.bottom_y.load(std::memory_order_relaxed),
                      g_live.side_y.load(std::memory_order_relaxed),
                      g_live.side_width.load(std::memory_order_relaxed),
                      g_live.side_inset.load(std::memory_order_relaxed),
                      nsr::MenuLanguageKey(g_live.menu_language.load(std::memory_order_relaxed)));
        text = line;
    }
    for (int category = 0; category < nsr::kCaptionCategoryCount; ++category) {
        char line[320]{};
        const char* key = nsr::CaptionCategoryKey(category);
        std::snprintf(line, sizeof(line),
                      " show_%s=%d pos_%s=%s scale_%s=%d speaker_%s=%s text_%s=%s outline_%s=%s", key,
                      g_live.category_show[category].load(std::memory_order_relaxed) ? 1 : 0, key,
                      nsr::CaptionPositionKey(
                          g_live.category_pos[category].load(std::memory_order_relaxed)),
                      key, g_live.category_scale[category].load(std::memory_order_relaxed), key,
                      nsr::FormatColorHex(
                          g_live.category_speaker[category].load(std::memory_order_relaxed))
                          .c_str(),
                      key,
                      nsr::FormatColorHex(
                          g_live.category_text[category].load(std::memory_order_relaxed))
                          .c_str(),
                      key,
                      nsr::FormatColorHex(
                          g_live.category_outline[category].load(std::memory_order_relaxed))
                          .c_str());
        text += line;
    }
    text += " hotkey=";
    text += nsr::HotkeyName(g_live.hotkey_vk.load(std::memory_order_relaxed));
    text += "\n";
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return 1;
}

// Menu input state: hotkey name, whether keyboard capture is requested by the
// menu and whether the low-level hook is installed, plus capture/menu state and
// the key currently held down (0 = none).
// e.g. "hotkey=F8 capture=0 hook=0 capturing=0 menu_open=0 held=0"
extern "C" __declspec(dllexport) int nsr_test_input_state(char* buffer, int size) {
    bool requested = false;
    bool hooked = false;
    nsr::overlay::DebugInputCaptureState(&requested, &hooked);
    char line[256]{};
    std::snprintf(line, sizeof(line),
                  "hotkey=%s capture=%d hook=%d capturing=%d menu_open=%d held=%u",
                  nsr::HotkeyName(g_live.hotkey_vk.load(std::memory_order_relaxed)).c_str(),
                  requested ? 1 : 0, hooked ? 1 : 0, g_menu.CapturingHotkey() ? 1 : 0,
                  g_menu.open() ? 1 : 0, g_menu.HeldKey());
    const std::string text = line;
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return 1;
}

// Whether a key-down would be swallowed (kept away from the game) right now:
// 1 for keys the menu consumes while the panel is open, 0 otherwise.
extern "C" __declspec(dllexport) int nsr_test_swallow(int vk) {
    return g_menu.ShouldSwallowKey(static_cast<uint32_t>(vk)) ? 1 : 0;
}

// Active translation library and installed choices, e.g.
// "locale=zh-Hans database=data\zh-Hans.nsr index=1 choices=en-US,zh-Hans"
extern "C" __declspec(dllexport) int nsr_test_library_state(char* buffer, int size) {
    std::string text;
    {
        std::shared_lock<std::shared_mutex> guard(g_index_lock);
        text = "locale=" + g_active_locale + " database=" + g_active_database;
    }
    text += " index=" + std::to_string(g_menu.SelectedLibraryIndex());
    text += " choices=" + g_menu.LibraryChoicesText();
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return 1;
}

// Update state as shown by the panel, e.g.
// "busy=0 mod=0.4.8/0.4.9 mod_available=1 translation=2026.12.27-f2023929/v1.5.0 translation_available=1 message= error=0"
extern "C" __declspec(dllexport) int nsr_test_update_state(char* buffer, int size) {
    const std::string text = g_menu.UpdateStateText();
    if (buffer && size > 0) {
        const size_t count = std::min(text.size(), static_cast<size_t>(size) - 1);
        if (count) std::memcpy(buffer, text.data(), count);
        buffer[count] = '\0';
    }
    return 1;
}

// Injects a synthetic update check result for offline panel tests.
extern "C" __declspec(dllexport) void nsr_test_set_update_state(
    int mod_available, int translation_available, int busy,
    const char* mod_local, const char* mod_remote,
    const char* translation_local, const char* translation_remote) {
    nsr::update::Result result;
    result.mod_available = mod_available != 0;
    result.translation_available = translation_available != 0;
    result.busy = busy != 0;
    result.mod_local = mod_local ? mod_local : "";
    result.mod_remote = mod_remote ? mod_remote : "";
    result.translation_local = translation_local ? translation_local : "";
    result.translation_remote = translation_remote ? translation_remote : "";
    nsr::update::SetTestResult(result);
}
