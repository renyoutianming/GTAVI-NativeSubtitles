#include "update.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>
#include <vector>

namespace nsr {
namespace update {
namespace {

std::mutex g_lock;
Result g_result;
std::atomic<bool> g_busy{false};

std::string Quote(const std::filesystem::path& path) {
    std::string text = path.string();
    if (text.find('"') == std::string::npos) return "\"" + text + "\"";
    return text;
}

// Finds the body between the braces of a JSON object field, respecting quoted
// strings so braces inside URLs/text do not break the scan.
std::string FindObject(const std::string& json, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find('{', pos + needle.size());
    if (pos == std::string::npos) return {};
    int depth = 0;
    bool quoted = false;
    bool escape = false;
    for (size_t i = pos; i < json.size(); ++i) {
        const char c = json[i];
        if (quoted) {
            if (escape) escape = false;
            else if (c == '\\') escape = true;
            else if (c == '"') quoted = false;
            continue;
        }
        if (c == '"') quoted = true;
        else if (c == '{') ++depth;
        else if (c == '}') {
            if (--depth == 0) return json.substr(pos + 1, i - pos - 1);
        }
    }
    return {};
}

std::string JsonString(const std::string& scope, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    const size_t found = scope.find(needle);
    if (found == std::string::npos) return {};
    const size_t colon = scope.find(':', found + needle.size());
    if (colon == std::string::npos) return {};
    size_t pos = colon + 1;
    while (pos < scope.size() && (scope[pos] == ' ' || scope[pos] == '\t' ||
                                  scope[pos] == '\r' || scope[pos] == '\n'))
        ++pos;
    if (pos >= scope.size() || scope[pos] != '"') return {};
    ++pos;
    std::string out;
    for (; pos < scope.size(); ++pos) {
        const char c = scope[pos];
        if (c == '\\' && pos + 1 < scope.size()) {
            const char next = scope[++pos];
            switch (next) {
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default: out.push_back(next); break;
            }
            continue;
        }
        if (c == '"') break;
        out.push_back(c);
    }
    return out;
}

bool JsonBool(const std::string& scope, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    const size_t found = scope.find(needle);
    if (found == std::string::npos) return false;
    const size_t colon = scope.find(':', found + needle.size());
    if (colon == std::string::npos) return false;
    const size_t pos = scope.find_first_not_of(" \t\r\n", colon + 1);
    return pos != std::string::npos && scope.compare(pos, 4, "true") == 0;
}

std::string ReadUtf8File(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

void Publish(Result next) {
    std::lock_guard<std::mutex> guard(g_lock);
    next.version = g_result.version + 1;
    g_result = std::move(next);
}

// Optional HTTP(S) proxy for GitHub requests, read fresh on every run so an
// edit to config.ini's [update] proxy= line applies without restarting the
// game. Empty means "use Windows / environment proxy settings" (Python's
// default). Only http:// and https:// URLs are forwarded; anything else is
// ignored and logged instead of being passed to the updater.
std::string ReadUpdateProxy(const std::filesystem::path& root) {
    const auto path = root / "config.ini";
    std::wstring buffer(1024, L'\0');
    const DWORD size = GetPrivateProfileStringW(L"update", L"proxy", L"", buffer.data(),
                                                static_cast<DWORD>(buffer.size()),
                                                path.c_str());
    std::wstring value(buffer.data(), size);
    while (!value.empty() && iswspace(value.front())) value.erase(value.begin());
    while (!value.empty() && iswspace(value.back())) value.pop_back();
    if (value.empty()) return {};
    // ASCII only: proxy URLs never need non-ASCII characters.
    std::string text(value.begin(), value.end());
    std::string lowered = text;
    std::transform(lowered.begin(), lowered.end(), lowered.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (lowered.rfind("http://", 0) != 0 && lowered.rfind("https://", 0) != 0) return {};
    return text;
}

bool RunUpdater(const std::filesystem::path& root, const std::string& locale,
                const std::vector<std::string>& extra, const std::filesystem::path& out_path,
                uint32_t timeout_ms, std::string* output_json) {
    const auto python = root / "runtime" / "python.exe";
    const auto script = root / "tools" / "update_checker.py";
    std::error_code ec;
    if (!std::filesystem::is_regular_file(python, ec) ||
        !std::filesystem::is_regular_file(script, ec)) {
        if (output_json) output_json->clear();
        return false;
    }
    const auto updates = root / "updates";
    std::filesystem::create_directories(updates, ec);

    std::string command = Quote(python) + " -u -X utf8 " + Quote(script);
    for (const auto& argument : extra) command += " " + argument;
    command += " --root " + Quote(root) + " --locale " + locale + " --out " + Quote(out_path);
    std::vector<wchar_t> mutable_command(command.begin(), command.end());
    mutable_command.push_back(L'\0');

    SECURITY_ATTRIBUTES inherit{};
    inherit.nLength = sizeof(inherit);
    inherit.bInheritHandle = TRUE;
    HANDLE log = CreateFileW((updates / "checker.log").c_str(), GENERIC_WRITE,
                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &inherit,
                             OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    if (log != INVALID_HANDLE_VALUE) {
        SetFilePointer(log, 0, nullptr, FILE_END);
        startup.dwFlags |= STARTF_USESTDHANDLES;
        startup.hStdOutput = log;
        startup.hStdError = log;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    }
    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessW(python.c_str(), mutable_command.data(), nullptr, nullptr,
                                        log != INVALID_HANDLE_VALUE ? TRUE : FALSE,
                                        CREATE_NO_WINDOW, nullptr, root.c_str(), &startup,
                                        &process);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    if (!created) return false;
    const DWORD wait = WaitForSingleObject(process.hProcess, timeout_ms);
    if (wait == WAIT_TIMEOUT) TerminateProcess(process.hProcess, 1);
    DWORD exit_code = 1;
    GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    std::filesystem::remove(out_path, ec);
    if (output_json) *output_json = ReadUtf8File(out_path);
    return wait != WAIT_TIMEOUT && exit_code == 0;
}

void Worker(const std::filesystem::path& root, const std::string& locale,
            Kind kind, bool prepare) {
    const auto out_path = root / "updates" / "last_result.json";
    std::vector<std::string> extra;
    if (prepare) {
        extra.push_back("--prepare");
        extra.push_back(kind == Kind::kMod ? "mod" : "translation");
        extra.push_back("--game-pid");
        extra.push_back(std::to_string(GetCurrentProcessId()));
    } else {
        extra.push_back("--check");
    }
    if (const std::string proxy = ReadUpdateProxy(root); !proxy.empty()) {
        extra.push_back("--proxy");
        extra.push_back(proxy);
    }
    // The updater script spawns its own detached post-exit waiter so the
    // replacement runs only after the game process has released its files.
    std::string json;
    const bool ran = RunUpdater(root, locale, extra, out_path,
                                prepare ? 600000u : 60000u, &json);
    Result result;
    result.busy = false;
    if (!ran || json.empty()) {
        result.error = "updater unavailable (missing runtime/python.exe or tools/update_checker.py)";
        Publish(std::move(result));
        g_busy.store(false, std::memory_order_release);
        return;
    }
    const std::string mod = FindObject(json, "mod");
    const std::string translation = FindObject(json, "translation");
    result.mod_local = JsonString(mod, "local");
    result.mod_remote = JsonString(mod, "remote");
    result.mod_available = JsonBool(mod, "update_available");
    result.translation_local = JsonString(translation, "local");
    result.translation_remote = JsonString(translation, "remote");
    result.translation_available = JsonBool(translation, "update_available");
    result.checked_at = JsonString(json, "checked_at");
    result.error = JsonString(json, "error");
    result.message = JsonString(json, "message");
    if (prepare && JsonBool(json, "ok")) {
        // Keep the latest check result's version fields but surface the staged
        // download message in the status line.
        {
            std::lock_guard<std::mutex> guard(g_lock);
            result.mod_local = g_result.mod_local;
            result.mod_remote = g_result.mod_remote;
            result.mod_available = g_result.mod_available;
            result.translation_local = g_result.translation_local;
            result.translation_remote = g_result.translation_remote;
            result.translation_available = g_result.translation_available;
        }
        if (result.message.empty()) result.message = "downloaded; will install after the game exits";
    }
    Publish(std::move(result));
    g_busy.store(false, std::memory_order_release);
}

}  // namespace

void StartCheck(const std::filesystem::path& root, const std::string& locale) {
    if (g_busy.exchange(true, std::memory_order_acq_rel)) return;
    Result busy;
    busy.busy = true;
    Publish(std::move(busy));
    try {
        std::thread(&Worker, root, locale, Kind::kMod, false).detach();
    } catch (...) {
        g_busy.store(false, std::memory_order_release);
        Result failed;
        failed.error = "cannot start update checker thread";
        Publish(std::move(failed));
    }
}

void StartPrepare(Kind kind, const std::filesystem::path& root, const std::string& locale,
                  uint32_t game_pid) {
    (void)game_pid;  // passed to the Python script from GetCurrentProcessId()
    if (g_busy.exchange(true, std::memory_order_acq_rel)) return;
    Result busy;
    busy.busy = true;
    Publish(std::move(busy));
    try {
        std::thread(&Worker, root, locale, kind, true).detach();
    } catch (...) {
        g_busy.store(false, std::memory_order_release);
        Result failed;
        failed.error = "cannot start update downloader thread";
        Publish(std::move(failed));
    }
}

Result Status() {
    std::lock_guard<std::mutex> guard(g_lock);
    return g_result;
}

bool ConsumeChange(uint64_t* seen) {
    std::lock_guard<std::mutex> guard(g_lock);
    if (*seen == g_result.version) return false;
    *seen = g_result.version;
    return true;
}

void SetTestResult(const Result& result) {
    Publish(result);
}

std::string DebugText() {
    std::lock_guard<std::mutex> guard(g_lock);
    char buffer[512]{};
    std::snprintf(buffer, sizeof(buffer),
                  "busy=%d mod=%s/%s mod_available=%d translation=%s/%s translation_available=%d "
                  "message=%s error=%d version=%llu",
                  g_result.busy ? 1 : 0, g_result.mod_local.c_str(), g_result.mod_remote.c_str(),
                  g_result.mod_available ? 1 : 0, g_result.translation_local.c_str(),
                  g_result.translation_remote.c_str(), g_result.translation_available ? 1 : 0,
                  g_result.message.c_str(), g_result.error.empty() ? 0 : 1,
                  static_cast<unsigned long long>(g_result.version));
    return buffer;
}

}  // namespace update
}  // namespace nsr
