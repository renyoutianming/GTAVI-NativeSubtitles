// GtaNativeSub audio caption bridge.
//
// Launches tools\native_subtitles_worker.py (or, when an installer skipped the
// Python sources, the zipapp in worker_assets\worker_bundle.txt) with the
// bundled Python runtime (stdout/stderr go to bridge_worker.log), tails
// caption_queue.jsonl (one JSON object per caption) and presents every caption
// according to the live render mode: either drawn by the plugin's native-style
// overlay at the configured position/colours (default), or queued through the
// original subtitle_add trampoline with the subtitle manager resolved from the
// game itself.
#include "bridge.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "config.h"
#include "overlay.h"

namespace nsr {
namespace {

using LogFn = void (*)(const char*, ...);

struct BridgeState {
    SubtitleAddFn original = nullptr;
    SubtitleManagerGetter manager_getter = nullptr;
    uint64_t* manager_slot = nullptr;
    std::atomic<uint64_t>* last_manager = nullptr;
    std::atomic<bool>* enabled = nullptr;
    const Live* live = nullptr;
    LogFn log = nullptr;
    std::filesystem::path queue_path;
    std::filesystem::path state_path;
    std::filesystem::path worker_log_path;
    HANDLE job = nullptr;
    HANDLE process = nullptr;
    DWORD worker_pid = 0;
    std::thread thread;
    std::atomic<bool> stop{false};
    std::atomic<uint64_t> overlay_pushed{0};  // delivered to the overlay caption renderer
    std::atomic<uint64_t> pushed{0};   // delivered through native subtitle_add
    std::atomic<uint64_t> failed{0};   // no native subtitle manager / call faulted
    std::atomic<uint64_t> hidden{0};   // category hidden in the settings panel
};

// Intentionally never destroyed: the queue thread is still running when the host
// process exits without calling StopCaptionBridge, and destroying a joinable
// std::thread during DLL_PROCESS_DETACH would fail-fast the whole game.
BridgeState& g_bridge = *new BridgeState();

void Logf(const char* format, ...) {
    if (!g_bridge.log) return;
    char buffer[1024];
    va_list args;
    va_start(args, format);
    _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
    va_end(args);
    g_bridge.log("%s", buffer);
}

bool FileExists(const std::filesystem::path& path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec) && !ec;
}

bool DirectoryExists(const std::filesystem::path& path) {
    std::error_code ec;
    return std::filesystem::is_directory(path, ec) && !ec;
}

std::filesystem::path ResolveToolingRoot(const std::filesystem::path& plugin_root) {
    wchar_t value[32768]{};
    const DWORD length = GetEnvironmentVariableW(L"GTANATIVESUB_BRIDGE_ROOT", value, 32768);
    if (length > 0 && length < 32768) {
        std::filesystem::path override_root(value);
        if (!override_root.empty()) return override_root;
    }
    return plugin_root;
}

std::wstring Quote(const std::filesystem::path& path) {
    return L"\"" + path.wstring() + L"\"";
}

std::string ClipText(const std::string& text) {
    constexpr size_t kLimit = 160;
    std::string flat;
    flat.reserve(text.size());
    for (char c : text) flat.push_back((c == '\r' || c == '\n' || c == '\t') ? ' ' : c);
    if (flat.size() <= kLimit) return flat;
    size_t cut = kLimit;
    while (cut > 0 && (static_cast<unsigned char>(flat[cut]) & 0xc0) == 0x80) --cut;
    return flat.substr(0, cut) + "...";
}

bool AppendUtf8(uint32_t code_point, std::string* out) {
    if (code_point <= 0x7f) {
        out->push_back(static_cast<char>(code_point));
    } else if (code_point <= 0x7ff) {
        out->push_back(static_cast<char>(0xc0 | (code_point >> 6)));
        out->push_back(static_cast<char>(0x80 | (code_point & 0x3f)));
    } else if (code_point <= 0xffff) {
        out->push_back(static_cast<char>(0xe0 | (code_point >> 12)));
        out->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | (code_point & 0x3f)));
    } else if (code_point <= 0x10ffff) {
        out->push_back(static_cast<char>(0xf0 | (code_point >> 18)));
        out->push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | (code_point & 0x3f)));
    } else {
        return false;
    }
    return true;
}

bool ParseHex4(std::string_view input, size_t position, uint32_t* value) {
    if (position + 4 > input.size()) return false;
    uint32_t parsed = 0;
    for (size_t i = 0; i < 4; ++i) {
        const char c = input[position + i];
        parsed <<= 4;
        if (c >= '0' && c <= '9') parsed |= static_cast<uint32_t>(c - '0');
        else if (c >= 'a' && c <= 'f') parsed |= static_cast<uint32_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') parsed |= static_cast<uint32_t>(c - 'A' + 10);
        else return false;
    }
    *value = parsed;
    return true;
}

bool ParseJsonString(std::string_view input, size_t* position, std::string* out) {
    size_t i = *position;
    if (i >= input.size() || input[i] != '"') return false;
    ++i;
    out->clear();
    while (i < input.size()) {
        const unsigned char c = static_cast<unsigned char>(input[i++]);
        if (c == '"') {
            *position = i;
            return true;
        }
        if (c != '\\') {
            out->push_back(static_cast<char>(c));
            continue;
        }
        if (i >= input.size()) return false;
        const char escape = input[i++];
        if (escape == '"') out->push_back('"');
        else if (escape == '\\') out->push_back('\\');
        else if (escape == '/') out->push_back('/');
        else if (escape == 'b') out->push_back('\b');
        else if (escape == 'f') out->push_back('\f');
        else if (escape == 'n') out->push_back('\n');
        else if (escape == 'r') out->push_back('\r');
        else if (escape == 't') out->push_back('\t');
        else if (escape == 'u') {
            uint32_t code_point = 0;
            if (!ParseHex4(input, i, &code_point)) return false;
            i += 4;
            if (code_point >= 0xd800 && code_point <= 0xdbff && i + 6 <= input.size() &&
                input[i] == '\\' && input[i + 1] == 'u') {
                uint32_t low = 0;
                if (ParseHex4(input, i + 2, &low) && low >= 0xdc00 && low <= 0xdfff) {
                    code_point = 0x10000 + ((code_point - 0xd800) << 10) + (low - 0xdc00);
                    i += 6;
                }
            }
            if (!AppendUtf8(code_point, out)) return false;
        } else {
            return false;
        }
    }
    return false;
}

struct CaptionRecord {
    std::string text;
    std::string speaker;
    std::string kind;
    uint32_t duration_ms = 0;
    bool has_duration = false;
};

// Parses the flat JSON objects written by native_subtitles_worker.py:
// {"text":"...","speaker":"调度员","duration_ms":2400,"kind":"police","audio_id":"...","key":"...","written_us":...}
bool ParseCaptionLine(const std::string& line, CaptionRecord* record) {
    size_t i = 0;
    const size_t n = line.size();
    while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
    if (i >= n || line[i] != '{') return false;
    ++i;
    for (;;) {
        while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= n) return false;
        if (line[i] == '}') return true;
        if (line[i] == ',') {
            ++i;
            continue;
        }
        std::string key;
        if (!ParseJsonString(line, &i, &key)) return false;
        while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= n || line[i] != ':') return false;
        ++i;
        while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= n) return false;
        if (line[i] == '"') {
            std::string value;
            if (!ParseJsonString(line, &i, &value)) return false;
            if (key == "text") record->text = std::move(value);
            else if (key == "speaker") record->speaker = std::move(value);
            else if (key == "kind") record->kind = std::move(value);
        } else if (line[i] == '{' || line[i] == '[') {
            return false;  // worker records are flat; nested values are not expected
        } else {
            const size_t start = i;
            while (i < n && line[i] != ',' && line[i] != '}' &&
                   !std::isspace(static_cast<unsigned char>(line[i]))) ++i;
            if (key == "duration_ms") {
                const std::string token = line.substr(start, i - start);
                record->duration_ms = static_cast<uint32_t>(std::strtoul(token.c_str(), nullptr, 10));
                record->has_duration = true;
            }
        }
    }
}

// Kept free of C++ objects so __try/__except is allowed under /EHsc.
int CallSubtitleAdd(SubtitleAddFn function, uint64_t manager, uint32_t duration, const char* text,
                    bool* faulted) {
    *faulted = false;
    __try {
        return function(manager, duration, text);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *faulted = true;
        return 0;
    }
}

uint64_t CallManagerGetter(SubtitleManagerGetter getter, bool* faulted) {
    *faulted = false;
    __try {
        return getter();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *faulted = true;
        return 0;
    }
}

uint64_t ReadManagerSlot(const uint64_t* slot, bool* faulted) {
    *faulted = false;
    __try {
        return *slot;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *faulted = true;
        return 0;
    }
}

uint64_t ResolveSubtitleManager() {
    uint64_t manager = 0;
    bool faulted = false;
    if (g_bridge.manager_getter) {
        manager = CallManagerGetter(g_bridge.manager_getter, &faulted);
        if (faulted) Logf("caption bridge: subtitle manager getter raised a structured exception");
    }
    if (!manager && g_bridge.manager_slot) {
        manager = ReadManagerSlot(g_bridge.manager_slot, &faulted);
        if (faulted) Logf("caption bridge: reading the subtitle manager slot raised a structured exception");
    }
    if (!manager && g_bridge.last_manager)
        manager = g_bridge.last_manager->load(std::memory_order_relaxed);
    if (manager && (manager < 0x10000 || manager > 0x00007fffffffffffULL)) {
        Logf("caption bridge: implausible subtitle manager pointer 0x%llx ignored",
             static_cast<unsigned long long>(manager));
        return 0;
    }
    return manager;
}

// Collapses whitespace/control characters in a speaker label; multi-byte UTF-8
// (Chinese role names) passes through untouched.
std::string CleanSpeaker(const std::string& speaker) {
    std::string clean;
    clean.reserve(speaker.size());
    bool pending_space = false;
    for (unsigned char c : speaker) {
        if (c == '\r' || c == '\n' || c == '\t' || c == ' ') {
            pending_space = !clean.empty();
            continue;
        }
        if (c < 0x20 || c == 0x7f) continue;
        if (pending_space) {
            clean.push_back(' ');
            pending_space = false;
        }
        clean.push_back(static_cast<char>(c));
    }
    return clean;
}

// Native dialogue subtitles read "Speaker: text" (e.g. "雪莉: 芝麻菜，安静！").
// Audio captions follow the same format; the player can turn the label off per
// category (label_<category>), in which case only the text is shown.
std::string ComposeSubtitleText(const std::string& speaker, const std::string& text) {
    if (speaker.empty()) return text;
    return speaker + ": " + text;
}

void DeliverCaption(const CaptionRecord& record, uint32_t duration) {
    std::string speaker = CleanSpeaker(record.speaker);
    const int category = CaptionCategoryForKind(record.kind);
    if (g_bridge.live &&
        !g_bridge.live->category_show[category].load(std::memory_order_relaxed)) {
        // Category disabled in the settings panel: do not show this caption in
        // either render mode. Throttled log so hidden categories stay diagnosable.
        const uint64_t hidden = g_bridge.hidden.fetch_add(1, std::memory_order_relaxed) + 1;
        if (hidden == 1 || hidden % 50 == 0)
            Logf("caption bridge: category %s disabled; skipped=%llu kind=%s",
                 CaptionCategoryKey(category), static_cast<unsigned long long>(hidden),
                 record.kind.empty() ? "?" : record.kind.c_str());
        return;
    }
    // Source-label switch: when the player turned the speaker/source label off
    // for this category, drop the effective speaker so neither the overlay nor
    // the native queue prefixes the caption ("speaker: text" -> "text").
    if (g_bridge.live &&
        !g_bridge.live->category_label[category].load(std::memory_order_relaxed))
        speaker.clear();
    const bool use_overlay =
        !g_bridge.live ||
        g_bridge.live->caption_render.load(std::memory_order_relaxed) != kCaptionNative;
    if (use_overlay) {
        // Drawn by the plugin's native-style layered overlay at the category's
        // configured position; no subtitle manager is required.
        overlay::PushCaption(record.kind.c_str(), speaker, record.text, duration);
        const uint64_t shown = g_bridge.overlay_pushed.fetch_add(1, std::memory_order_relaxed) + 1;
        Logf("bridge caption #%llu kind=%s category=%s dur=%u source=overlay speaker=\"%s\" text=\"%s\"",
             static_cast<unsigned long long>(shown),
             record.kind.empty() ? "?" : record.kind.c_str(), CaptionCategoryKey(category),
             duration, ClipText(speaker).c_str(), ClipText(record.text).c_str());
        return;
    }
    const uint64_t manager = ResolveSubtitleManager();
    if (manager && g_bridge.original) {
        bool faulted = false;
        const std::string display = ComposeSubtitleText(speaker, record.text);
        const int result =
            CallSubtitleAdd(g_bridge.original, manager, duration, display.c_str(), &faulted);
        if (!faulted) {
            const uint64_t pushed = g_bridge.pushed.fetch_add(1, std::memory_order_relaxed) + 1;
            Logf("bridge caption #%llu kind=%s category=%s dur=%u source=native manager=0x%llx ret=%d speaker=\"%s\" text=\"%s\"",
                 static_cast<unsigned long long>(pushed),
                 record.kind.empty() ? "?" : record.kind.c_str(), CaptionCategoryKey(category),
                 duration, static_cast<unsigned long long>(manager), result,
                 ClipText(speaker).c_str(), ClipText(record.text).c_str());
            return;
        }
        Logf("caption bridge: subtitle_add raised a structured exception; caption dropped");
    }
    const uint64_t failed = g_bridge.failed.fetch_add(1, std::memory_order_relaxed) + 1;
    if (failed == 1 || failed % 50 == 0) {
        Logf("caption bridge: dropped caption (no native subtitle manager) failed=%llu kind=%s speaker=\"%s\" text=\"%s\"",
             static_cast<unsigned long long>(failed),
             record.kind.empty() ? "?" : record.kind.c_str(),
             ClipText(speaker).c_str(), ClipText(record.text).c_str());
    }
}

void HandleCaptionLine(const std::string& line) {
    CaptionRecord record;
    if (!ParseCaptionLine(line, &record) || record.text.empty()) return;
    uint32_t duration = record.has_duration ? record.duration_ms : 2500;
    duration = std::max<uint32_t>(600, std::min<uint32_t>(12000, duration));
    if (g_bridge.enabled && !g_bridge.enabled->load(std::memory_order_relaxed)) return;
    DeliverCaption(record, duration);
}

void QueueThread() {
    HANDLE file = INVALID_HANDLE_VALUE;
    uint64_t offset = 0;
    std::string pending;
    while (!g_bridge.stop.load(std::memory_order_relaxed)) {
        if (file == INVALID_HANDLE_VALUE) {
            file = CreateFileW(g_bridge.queue_path.c_str(), GENERIC_READ,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file != INVALID_HANDLE_VALUE) {
                offset = 0;
                pending.clear();
                Logf("caption bridge: queue file detected: %s",
                     WideToUtf8(g_bridge.queue_path.wstring()).c_str());
            }
        }
        if (file != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER size{};
            if (GetFileSizeEx(file, &size)) {
                const uint64_t total = static_cast<uint64_t>(size.QuadPart);
                if (total < offset) {  // truncated or replaced: start over
                    offset = 0;
                    pending.clear();
                }
                while (total > offset) {
                    char chunk[8192];
                    const DWORD want =
                        static_cast<DWORD>(std::min<uint64_t>(total - offset, sizeof(chunk)));
                    LARGE_INTEGER position{};
                    position.QuadPart = static_cast<LONGLONG>(offset);
                    DWORD got = 0;
                    if (!SetFilePointerEx(file, position, nullptr, FILE_BEGIN) ||
                        !ReadFile(file, chunk, want, &got, nullptr) || got == 0) {
                        break;
                    }
                    offset += got;
                    pending.append(chunk, got);
                }
            }
            size_t begin = 0;
            for (;;) {
                const size_t newline = pending.find('\n', begin);
                if (newline == std::string::npos) break;
                std::string line = pending.substr(begin, newline - begin);
                begin = newline + 1;
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (!line.empty()) HandleCaptionLine(line);
            }
            if (begin) pending.erase(0, begin);
            if (pending.size() > 256 * 1024) pending.clear();
        }
        for (int i = 0; i < 5 && !g_bridge.stop.load(std::memory_order_relaxed); ++i) Sleep(10);
    }
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
}

}  // namespace

bool StartCaptionBridge(const std::filesystem::path& plugin_root,
                        const std::filesystem::path& asi_dir,
                        SubtitleAddFn original,
                        SubtitleManagerGetter manager_getter,
                        uint64_t* manager_slot,
                        std::atomic<uint64_t>* last_manager,
                        std::atomic<bool>* enabled,
                        const Live* live,
                        void (*log)(const char* format, ...)) {
    StopCaptionBridge();
    g_bridge.log = log;
    g_bridge.original = original;
    g_bridge.manager_getter = manager_getter;
    g_bridge.manager_slot = manager_slot;
    g_bridge.last_manager = last_manager;
    g_bridge.enabled = enabled;
    g_bridge.live = live;
    g_bridge.overlay_pushed.store(0, std::memory_order_relaxed);
    g_bridge.pushed.store(0, std::memory_order_relaxed);
    g_bridge.failed.store(0, std::memory_order_relaxed);
    g_bridge.hidden.store(0, std::memory_order_relaxed);
    Logf("caption manager: getter=%p slot=%p initial=0x%llx",
         reinterpret_cast<void*>(manager_getter), manager_slot,
         static_cast<unsigned long long>(ResolveSubtitleManager()));

    const std::filesystem::path root = ResolveToolingRoot(plugin_root);
    const auto python = root / L"runtime" / L"python.exe";
    const auto worker_script = root / L"tools" / L"native_subtitles_worker.py";
    const auto probe_speech = root / L"gamesub" / L"probe_speech.py";
    const auto assets = root / L"worker_assets";
    const auto pack = assets / L"gtasub_subs.pack.sqlite";
    const auto catalog = assets / L"catalog.vsc";
    const auto bundle_txt = assets / L"worker_bundle.txt";
    const auto bundle_zip = assets / L"worker_bundle.zip";
    if (!FileExists(python)) {
        Logf("caption bridge not started: missing %s",
             WideToUtf8(python.wstring()).c_str());
        return false;
    }
    // Two worker layouts ship in the release:
    //   files  - tools\native_subtitles_worker.py + gamesub\*.py (installer copy)
    //   bundle - worker_assets\worker_bundle.txt, a Python zipapp that the
    //            bundled python.exe runs directly. Managers such as 6Mods /
    //            OpenSix only copy data files and skip every .py source, so the
    //            former layout is incomplete there and this one is used.
    // The plain layout wins whenever both of its files are present so existing
    // installs and manual edits keep working unchanged.
    std::filesystem::path worker;
    const char* worker_layout = nullptr;
    if (FileExists(worker_script) && FileExists(probe_speech)) {
        worker = worker_script;
        worker_layout = "files";
    } else if (FileExists(bundle_txt)) {
        worker = bundle_txt;
        worker_layout = "bundle";
    } else if (FileExists(bundle_zip)) {
        worker = bundle_zip;
        worker_layout = "bundle";
    }
    if (worker.empty()) {
        Logf("caption bridge not started: missing %s (or the worker bundle %s)",
             WideToUtf8(worker_script.wstring()).c_str(),
             WideToUtf8(bundle_txt.wstring()).c_str());
        if (FileExists(worker_script) && !FileExists(probe_speech)) {
            Logf("caption bridge: %s is present but %s is missing; install the full package or the worker bundle",
                 WideToUtf8(worker_script.wstring()).c_str(),
                 WideToUtf8(probe_speech.wstring()).c_str());
        }
        return false;
    }
    for (const auto& required : {pack, catalog}) {
        if (!FileExists(required)) {
            Logf("caption bridge not started: missing %s",
                 WideToUtf8(required.wstring()).c_str());
            return false;
        }
    }
    if (!original) {
        Logf("caption bridge not started: subtitle_add trampoline is unavailable");
        return false;
    }
    Logf("caption bridge: worker layout=%s path=%s", worker_layout,
         WideToUtf8(worker.wstring()).c_str());

    g_bridge.queue_path = plugin_root / L"caption_queue.jsonl";
    g_bridge.state_path = asi_dir / L"AudioProbe.state";
    g_bridge.worker_log_path = plugin_root / L"bridge_worker.log";
    DeleteFileW(g_bridge.queue_path.c_str());
    if (!FileExists(g_bridge.state_path)) {
        Logf("caption bridge: %s does not exist yet; install GtaSub.asi (AudioProbe) next to this ASI",
             WideToUtf8(g_bridge.state_path.wstring()).c_str());
    }

    std::wstring command = Quote(python) + L" -u -X utf8 " + Quote(worker) + L" --root " +
                           Quote(assets) + L" --state " + Quote(g_bridge.state_path) + L" --queue " +
                           Quote(g_bridge.queue_path) + L" --parent-pid " +
                           std::to_wstring(GetCurrentProcessId());
    std::vector<wchar_t> mutable_command(command.begin(), command.end());
    mutable_command.push_back(L'\0');

    // Worker stdout/stderr (heartbeat, tracebacks) are appended to
    // <plugin_root>\bridge_worker.log so a silent worker is diagnosable.
    HANDLE log_handle = INVALID_HANDLE_VALUE;
    {
        SECURITY_ATTRIBUTES inherit{};
        inherit.nLength = sizeof(inherit);
        inherit.bInheritHandle = TRUE;
        log_handle = CreateFileW(g_bridge.worker_log_path.c_str(), GENERIC_WRITE,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &inherit,
                                 CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    if (log_handle != INVALID_HANDLE_VALUE) {
        startup.dwFlags |= STARTF_USESTDHANDLES;
        startup.hStdOutput = log_handle;
        startup.hStdError = log_handle;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    }
    PROCESS_INFORMATION process{};
    const std::filesystem::path working_directory = DirectoryExists(root) ? root : plugin_root;
    const BOOL created = CreateProcessW(python.c_str(), mutable_command.data(), nullptr, nullptr,
                                        log_handle != INVALID_HANDLE_VALUE ? TRUE : FALSE,
                                        CREATE_NO_WINDOW, nullptr, working_directory.c_str(),
                                        &startup, &process);
    if (log_handle != INVALID_HANDLE_VALUE) CloseHandle(log_handle);
    if (!created) {
        Logf("caption bridge not started: CreateProcess failed (error=%lu)",
             GetLastError());
        return false;
    }

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) ||
            !AssignProcessToJobObject(job, process.hProcess)) {
            Logf("caption bridge: worker job object unavailable (error=%lu); relying on --parent-pid",
                 GetLastError());
            CloseHandle(job);
            job = nullptr;
        }
    }
    CloseHandle(process.hThread);
    g_bridge.process = process.hProcess;
    g_bridge.job = job;
    g_bridge.worker_pid = process.dwProcessId;

    g_bridge.stop.store(false, std::memory_order_relaxed);
    try {
        g_bridge.thread = std::thread(QueueThread);
    } catch (...) {
        Logf("caption bridge not started: cannot create queue thread");
        TerminateProcess(g_bridge.process, 0);
        CloseHandle(g_bridge.process);
        g_bridge.process = nullptr;
        if (g_bridge.job) {
            CloseHandle(g_bridge.job);
            g_bridge.job = nullptr;
        }
        g_bridge.worker_pid = 0;
        return false;
    }
    Logf("caption bridge started: pid=%lu state=%s queue=%s worker_log=%s layout=%s",
         g_bridge.worker_pid, WideToUtf8(g_bridge.state_path.wstring()).c_str(),
         WideToUtf8(g_bridge.queue_path.wstring()).c_str(),
         WideToUtf8(g_bridge.worker_log_path.wstring()).c_str(), worker_layout);
    return true;
}

void StopCaptionBridge() {
    g_bridge.stop.store(true, std::memory_order_relaxed);
    if (g_bridge.thread.joinable()) g_bridge.thread.join();
    if (g_bridge.process) {
        TerminateProcess(g_bridge.process, 0);
        CloseHandle(g_bridge.process);
        g_bridge.process = nullptr;
    }
    if (g_bridge.job) {
        CloseHandle(g_bridge.job);
        g_bridge.job = nullptr;
    }
    g_bridge.worker_pid = 0;
    g_bridge.original = nullptr;
    g_bridge.manager_getter = nullptr;
    g_bridge.manager_slot = nullptr;
    g_bridge.last_manager = nullptr;
    g_bridge.enabled = nullptr;
    g_bridge.live = nullptr;
}

std::string CaptionBridgeSummary() {
    if (!g_bridge.process && !g_bridge.worker_pid) return "音频字幕桥：未运行";
    const char* mode = (!g_bridge.live ||
                        g_bridge.live->caption_render.load(std::memory_order_relaxed) != kCaptionNative)
                           ? "叠加"
                           : "原生";
    char line[256]{};
    std::snprintf(line, sizeof(line), "音频字幕桥：worker %lu · 模式 %s · 叠加 %llu · 原生 %llu · 隐藏 %llu · 失败 %llu",
                  static_cast<unsigned long>(g_bridge.worker_pid), mode,
                  static_cast<unsigned long long>(g_bridge.overlay_pushed.load(std::memory_order_relaxed)),
                  static_cast<unsigned long long>(g_bridge.pushed.load(std::memory_order_relaxed)),
                  static_cast<unsigned long long>(g_bridge.hidden.load(std::memory_order_relaxed)),
                  static_cast<unsigned long long>(g_bridge.failed.load(std::memory_order_relaxed)));
    return line;
}

uint64_t CaptionBridgeOverlayCount() { return g_bridge.overlay_pushed.load(std::memory_order_relaxed); }
uint64_t CaptionBridgeNativeCount() { return g_bridge.pushed.load(std::memory_order_relaxed); }
uint64_t CaptionBridgeFailedCount() { return g_bridge.failed.load(std::memory_order_relaxed); }

}  // namespace nsr
