#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "MinHook.h"
#include "vise.h"

namespace {

std::atomic<bool> g_hook_created{false};
vise_script_fn g_script = nullptr;
void* g_script_user = nullptr;
uintptr_t g_base = 0;

vise_hud_fn g_hud = nullptr;
void* g_hud_user = nullptr;
vise_key_fn g_key = nullptr;
void* g_key_user = nullptr;
vise_pause_select_fn g_pause_select = nullptr;
vise_pause_command_fn g_pause_command = nullptr;
void* g_pause_user = nullptr;
vise_handle_t g_pause_handle{7, 1};
std::atomic<int> g_page_active{0};
std::atomic<bool> g_page_returned{false};
std::atomic<int> g_hud_calls{0};

std::mutex g_drawn_lock;
std::string g_drawn;

void AddDrawnText(vise_str_view_t text) {
    if (!text.data || !text.len) return;
    std::lock_guard<std::mutex> guard(g_drawn_lock);
    g_drawn.append(text.data, text.len);
    g_drawn.push_back('\n');
}

std::string DrawnText() {
    std::lock_guard<std::mutex> guard(g_drawn_lock);
    return g_drawn;
}

void ClearDrawnText() {
    std::lock_guard<std::mutex> guard(g_drawn_lock);
    g_drawn.clear();
}

// Test exports of the plugin (see src/plugin.cpp): inspect the self-drawn
// overlay panel model and the last caption handed to the overlay.
using OverlayPanelFn = int (*)(char*, int);
using OverlayCaptionFn = int (*)(char*, int);
using CaptionStyleFn = int (*)(char*, int);
using InputStateFn = int (*)(char*, int);
using LibraryStateFn = int (*)(char*, int);
using SwallowFn = int (*)(int);
OverlayPanelFn g_overlay_panel = nullptr;
OverlayCaptionFn g_overlay_caption = nullptr;
CaptionStyleFn g_caption_style = nullptr;
InputStateFn g_input_state = nullptr;
LibraryStateFn g_library_state = nullptr;
SwallowFn g_swallow = nullptr;
HMODULE g_plugin = nullptr;

std::string OverlayPanelText() {
    if (!g_overlay_panel) return {};
    std::string buffer(8192, '\0');
    g_overlay_panel(buffer.data(), static_cast<int>(buffer.size()));
    buffer.resize(std::strlen(buffer.c_str()));
    return buffer;
}

std::string OverlayCaptionText() {
    if (!g_overlay_caption) return {};
    std::string buffer(8192, '\0');
    g_overlay_caption(buffer.data(), static_cast<int>(buffer.size()));
    buffer.resize(std::strlen(buffer.c_str()));
    return buffer;
}

std::string CaptionStyleText() {
    if (!g_caption_style) return {};
    std::string buffer(2048, '\0');
    g_caption_style(buffer.data(), static_cast<int>(buffer.size()));
    buffer.resize(std::strlen(buffer.c_str()));
    return buffer;
}

std::string InputStateText() {
    if (!g_input_state) return {};
    std::string buffer(512, '\0');
    g_input_state(buffer.data(), static_cast<int>(buffer.size()));
    buffer.resize(std::strlen(buffer.c_str()));
    return buffer;
}

std::string LibraryStateText() {
    if (!g_library_state) return {};
    std::string buffer(512, '\0');
    g_library_state(buffer.data(), static_cast<int>(buffer.size()));
    buffer.resize(std::strlen(buffer.c_str()));
    return buffer;
}

int SwallowKey(int vk) { return g_swallow ? g_swallow(vk) : -1; }

// Value column of the panel row with the given logical item index.
std::string PanelLineValue(const std::string& panel, int index) {
    std::istringstream input(panel);
    std::string line;
    const std::string needle = "index=" + std::to_string(index) + " ";
    while (std::getline(input, line)) {
        if (line.rfind("row ", 0) == 0 && line.find(needle) != std::string::npos) {
            const size_t pos = line.find(" value=");
            return pos == std::string::npos ? std::string() : line.substr(pos + 7);
        }
    }
    return {};
}

bool PanelHasLine(const std::string& panel, const std::string& expected) {
    std::istringstream input(panel);
    std::string line;
    while (std::getline(input, line)) {
        if (line == expected) return true;
    }
    return false;
}

const char kHello[] = "Hello there.";
const char kMenu[] = "Untouched native menu.";
const char* g_subtitle_text = nullptr;

struct SubtitleCall {
    uint64_t manager = 0;
    uint32_t duration = 0;
    std::string text;
};

std::mutex g_calls_lock;
std::vector<SubtitleCall> g_calls;

__declspec(noinline) int FakeSubtitleAdd(uint64_t manager, uint32_t duration, const char* text) {
    g_subtitle_text = text;
    std::lock_guard<std::mutex> guard(g_calls_lock);
    g_calls.push_back(SubtitleCall{manager, duration, text ? std::string(text) : std::string()});
    return 77;
}

// Stand-in for the game's subtitle manager getter (profile [subtitle]
// manager_getter_rva).  Mirrors `mov rax, [rip+disp]; ret` returning a pointer
// stored in a global slot.
uint64_t g_fake_manager = 0;
__declspec(noinline) uint64_t FakeManagerGetter() { return g_fake_manager; }

__declspec(noinline) const char* FakeTextLookup(uint64_t id, uint64_t) {
    if (id == 1) return kHello;
    if (id == 2) return kMenu;
    return "";
}

void VISE_CALL HostLog(void*, vise_log_level_t, vise_str_view_t) {}

vise_status_t VISE_CALL HostRegisterScript(void*, vise_script_fn fn, void* user,
                                            vise_handle_t* out) {
    if (!fn) return VISE_ERR_INVALID_ARG;
    g_script = fn;
    g_script_user = user;
    if (out) *out = vise_handle_t{1, 1};
    return VISE_OK;
}

vise_status_t VISE_CALL HostScriptWait(void*, double milliseconds) {
    Sleep(static_cast<DWORD>(milliseconds));
    return VISE_OK;
}

vise_status_t VISE_CALL HostTargetImage(void*, vise_target_image_info_v1* info) {
    if (!info) return VISE_ERR_INVALID_ARG;
    IMAGE_DOS_HEADER* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(g_base + dos->e_lfanew);
    static const char build[] = "fixture-build";
    info->coff_timestamp = nt->FileHeader.TimeDateStamp;
    info->base_address = g_base;
    info->image_size = nt->OptionalHeader.SizeOfImage;
    info->build = {build, sizeof(build) - 1};
    return VISE_OK;
}

vise_status_t VISE_CALL HostRegisterHook(void*, const vise_hook_desc_v1* desc,
                                          vise_handle_t* out) {
    if (!desc || !desc->detour || desc->expected_len < 8) return VISE_ERR_INVALID_ARG;
    void* target = reinterpret_cast<void*>(g_base + desc->target_rva);
    if (std::memcmp(target, desc->expected, desc->expected_len) != 0) return VISE_ERR_NOT_FOUND;
    MH_STATUS status = MH_Initialize();
    if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) return VISE_ERR_INTERNAL;
    status = MH_CreateHook(target, desc->detour, desc->original);
    if (status != MH_OK) return VISE_ERR_INTERNAL;
    status = MH_EnableHook(target);
    if (status != MH_OK) return VISE_ERR_UNAVAILABLE;
    if (out) *out = vise_handle_t{2, 1};
    g_hook_created.store(true, std::memory_order_release);
    return VISE_OK;
}

vise_status_t VISE_CALL HostQueryCapability(void*, vise_str_view_t, int32_t* out_present) {
    if (out_present) *out_present = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL HostRegisterHud(void*, vise_hud_fn fn, void* user, vise_handle_t* out) {
    if (!fn) return VISE_ERR_INVALID_ARG;
    g_hud = fn;
    g_hud_user = user;
    if (out) *out = vise_handle_t{3, 1};
    return VISE_OK;
}

vise_status_t VISE_CALL HostUnregisterHud(void*, vise_handle_t) {
    g_hud = nullptr;
    g_hud_user = nullptr;
    return VISE_OK;
}

vise_status_t VISE_CALL HostRegisterKey(void*, vise_key_fn fn, void* user, vise_handle_t* out) {
    if (!fn) return VISE_ERR_INVALID_ARG;
    g_key = fn;
    g_key_user = user;
    if (out) *out = vise_handle_t{4, 1};
    return VISE_OK;
}

vise_status_t VISE_CALL HostUnregisterKey(void*, vise_handle_t) {
    g_key = nullptr;
    g_key_user = nullptr;
    return VISE_OK;
}

vise_status_t VISE_CALL HostRegisterPauseEntry(void*, const vise_pause_entry_desc_v1* desc,
                                               vise_handle_t* out) {
    if (!desc || !desc->on_select || !desc->label.data || desc->label.len == 0)
        return VISE_ERR_INVALID_ARG;
    g_pause_select = desc->on_select;
    g_pause_command = desc->on_command;
    g_pause_user = desc->user;
    if (out) *out = g_pause_handle;
    return VISE_OK;
}

vise_status_t VISE_CALL HostUnregisterPauseEntry(void*, vise_handle_t) {
    g_pause_select = nullptr;
    g_pause_command = nullptr;
    g_pause_user = nullptr;
    return VISE_OK;
}

vise_status_t VISE_CALL HostSetPausePageActive(void*, vise_handle_t, int32_t active) {
    g_page_active.store(active, std::memory_order_release);
    return VISE_OK;
}

vise_status_t VISE_CALL HostReturnToPauseEntry(void*, vise_handle_t) {
    g_page_returned.store(true, std::memory_order_release);
    return VISE_OK;
}

vise_status_t VISE_CALL HostIsMenuOpen(void*, int32_t* out_open) {
    if (out_open) *out_open = 0;
    return VISE_OK;
}

void VISE_CALL RecorderRect(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL RecorderRectOutline(void*, float, float, float, float, float, float, float, float,
                                   float, float) {}
void VISE_CALL RecorderLine(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL RecorderText(void*, float, float, vise_str_view_t text, float, float, float,
                            float, float, int32_t) {
    AddDrawnText(text);
}
void VISE_CALL RecorderTextPx(void*, float, float, vise_str_view_t text, float, int32_t, float,
                              float, float, float, int32_t) {
    AddDrawnText(text);
}
void VISE_CALL RecorderMeasure(void*, vise_str_view_t, float, float* width, float* height) {
    if (width) *width = 0.0f;
    if (height) *height = 0.0f;
}
void VISE_CALL RecorderMeasurePx(void*, vise_str_view_t, float, int32_t, float* width,
                                 float* height) {
    if (width) *width = 0.0f;
    if (height) *height = 0.0f;
}

vise_draw_api_v1 MakeDrawApi() {
    vise_draw_api_v1 draw{};
    draw.size = sizeof(draw);
    draw.viewport_width = 1920.0f;
    draw.viewport_height = 1080.0f;
    draw.draw_rect = &RecorderRect;
    draw.draw_rect_outline = &RecorderRectOutline;
    draw.draw_line = &RecorderLine;
    draw.draw_text = &RecorderText;
    draw.measure_text = &RecorderMeasure;
    draw.draw_text_px = &RecorderTextPx;
    draw.measure_text_px = &RecorderMeasurePx;
    return draw;
}

void InvokeHud() {
    if (!g_hud) return;
    g_hud_calls.fetch_add(1, std::memory_order_relaxed);
    vise_draw_api_v1 draw = MakeDrawApi();
    g_hud(g_hud_user, &draw);
}

bool PressKeyDown(uint32_t vk_code, uint32_t modifiers = 0) {
    if (!g_key) return false;
    g_key(g_key_user, vk_code, 1, modifiers);
    return true;
}

bool PressKeyUp(uint32_t vk_code) {
    if (!g_key) return false;
    g_key(g_key_user, vk_code, 0, 0);
    return true;
}

bool PressKey(uint32_t vk_code) {
    if (!PressKeyDown(vk_code, 0)) return false;
    return PressKeyUp(vk_code);
}

bool PressKeyMod(uint32_t vk_code, uint32_t modifiers) {
    if (!PressKeyDown(vk_code, modifiers)) return false;
    return PressKeyUp(vk_code);
}

bool FileContains(const std::filesystem::path& path, const std::string& needle) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str().find(needle) != std::string::npos;
}

template <typename Predicate>
bool WaitFor(Predicate predicate, int timeout_ms) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < deadline) {
        if (predicate()) return true;
        Sleep(25);
    }
    return predicate();
}

// Verifies the 5th (Update) tab: local/remote versions, explicit Yes/No
// confirmation, cancellation and opt-in download trigger. A synthetic check
// result is injected so the test never touches the network.
int CheckUpdateTab(bool english) {
    using SetStateFn = void (*)(int, int, int, const char*, const char*, const char*, const char*);
    using UpdateStateFn = int (*)(char*, int);
    auto set_state = reinterpret_cast<SetStateFn>(
        GetProcAddress(g_plugin, "nsr_test_set_update_state"));
    auto state_text = reinterpret_cast<UpdateStateFn>(
        GetProcAddress(g_plugin, "nsr_test_update_state"));
    if (!set_state || !state_text) {
        std::cerr << "missing update state test exports\n";
        return 1;
    }
    set_state(1, 1, 0, "0.4.8", "0.4.9", "2026.12.27-f2023929", "v1.5.0");
    if (!WaitFor([state_text] {
            std::string buffer(512, '\0');
            state_text(buffer.data(), static_cast<int>(buffer.size()));
            return std::string(buffer.c_str()).find("mod_available=1") != std::string::npos;
        }, 4000)) {
        std::cerr << "update state was not propagated to the panel:\n"
                  << OverlayPanelText() << '\n';
        return 1;
    }
    for (int i = 0; i < 5 &&
         OverlayPanelText().find("tab=4 count=5") == std::string::npos; ++i)
        PressKey(VK_TAB);
    const std::string panel = OverlayPanelText();
    const std::vector<std::string> needles = english
        ? std::vector<std::string>{
              "tab=4 count=5 tabs=General|Categories|Placement|Panel|Updates",
              "cursor=24",
              "row kind=2 index=24 on=0 label=Check for updates value=Enter",
              "row kind=2 index=25 on=0 label=Update this mod value=0.4.8 \xe2\x86\x92 0.4.9",
              "row kind=2 index=26 on=0 label=Update translation data "
              "value=f2023929 \xe2\x86\x92 v1.5.0",
              "footer=\xe2\x86\x91\xe2\x86\x93 Select  Enter Check/Update  Tab Page  Esc Close"}
        : std::vector<std::string>{
              "tab=4 count=5 tabs=通用|分类|位置|面板|更新",
              "cursor=24",
              "row kind=2 index=24 on=0 label=立即检查更新 value=Enter",
              "row kind=2 index=25 on=0 label=更新本 Mod value=0.4.8 \xe2\x86\x92 0.4.9",
              "row kind=2 index=26 on=0 label=更新翻译库 "
              "value=f2023929 \xe2\x86\x92 v1.5.0",
              "footer=\xe2\x86\x91\xe2\x86\x93 选择  Enter 检查/更新  Tab 切页  Esc 关闭"};
    for (const auto& needle : needles) {
        if (panel.find(needle) == std::string::npos) {
            std::cerr << "Update tab is missing '" << needle << "':\n" << panel << '\n';
            return 1;
        }
    }
    // Mod update -> Yes/No confirmation -> Esc cancels.
    PressKey(VK_DOWN);
    PressKey(VK_RETURN);
    {
        const std::string confirm = OverlayPanelText();
        const std::vector<std::string> expected = english
            ? std::vector<std::string>{
                  "cursor=300",
                  "row kind=2 index=300 on=0 label=Yes, download value=0.4.9",
                  "row kind=2 index=301 on=0 label=No, cancel value=Esc",
                  "footer=Enter Confirm  Esc Cancel"}
            : std::vector<std::string>{
                  "cursor=300",
                  "row kind=2 index=300 on=0 label=是，立即下载 value=0.4.9",
                  "row kind=2 index=301 on=0 label=否，取消 value=Esc",
                  "footer=Enter 确认  Esc 取消"};
        for (const auto& needle : expected) {
            if (confirm.find(needle) == std::string::npos) {
                std::cerr << "Mod confirmation is missing '" << needle << "':\n"
                          << confirm << '\n';
                return 1;
            }
        }
    }
    PressKey(VK_ESCAPE);
    if (OverlayPanelText().find("tab=4 count=5") == std::string::npos ||
        !PanelHasLine(OverlayPanelText(), "cursor=25") ||
        OverlayPanelText().find("index=300") != std::string::npos) {
        std::cerr << "Esc did not cancel the update confirmation:\n"
                  << OverlayPanelText() << '\n';
        return 1;
    }
    // Translation update -> Yes/No confirmation -> Yes triggers the downloader
    // (the offline integration fixture has no bundled Python runtime, so the
    // resulting status line reports that the updater is unavailable).
    PressKey(VK_DOWN);
    PressKey(VK_RETURN);
    if (PanelLineValue(OverlayPanelText(), 300) != "v1.5.0") {
        std::cerr << "Translation confirmation shows the wrong version:\n"
                  << OverlayPanelText() << '\n';
        return 1;
    }
    PressKey(VK_RETURN);
    if (!WaitFor([] {
            const std::string text = OverlayPanelText();
            return text.find("tab=4 count=5") != std::string::npos &&
                   text.find("index=300") == std::string::npos;
        }, 4000)) {
        std::cerr << "Confirming an update did not return to the Update tab:\n"
                  << OverlayPanelText() << '\n';
        return 1;
    }
    if (!WaitFor([state_text] {
            std::string buffer(512, '\0');
            state_text(buffer.data(), static_cast<int>(buffer.size()));
            return std::string(buffer.c_str()).find("busy=0") != std::string::npos &&
                   std::string(buffer.c_str()).find("error=1") != std::string::npos;
        }, 5000)) {
        std::cerr << "Confirmed update did not reach the updater bridge:\n"
                  << OverlayPanelText() << '\n';
        return 1;
    }
    const std::string status = OverlayPanelText();
    const char* expected_status = english ? "Cannot reach update server" : "无法连接更新服务器";
    if (status.find(expected_status) == std::string::npos) {
        std::cerr << "Update status did not report the offline updater:\n" << status << '\n';
        return 1;
    }
    return 0;
}

void ClearSubtitleCalls() {
    std::lock_guard<std::mutex> guard(g_calls_lock);
    g_calls.clear();
}

bool WaitForSubtitleContaining(const std::string& needle, int timeout_ms, SubtitleCall* result) {
    return WaitFor([&] {
        std::lock_guard<std::mutex> guard(g_calls_lock);
        for (const auto& call : g_calls) {
            if (call.text.find(needle) != std::string::npos) {
                if (result) *result = call;
                return true;
            }
        }
        return false;
    }, timeout_ms);
}

bool WriteFileText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

bool AppendFileText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary | std::ios::app);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

std::string ReadFileText(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

void U32(std::ofstream& out, uint32_t value) {
    const char bytes[4] = {static_cast<char>(value), static_cast<char>(value >> 8),
                           static_cast<char>(value >> 16), static_cast<char>(value >> 24)};
    out.write(bytes, 4);
}

void I64(std::ofstream& out, int64_t value) {
    for (unsigned i = 0; i < 8; ++i) {
        const char byte = static_cast<char>(static_cast<uint64_t>(value) >> (i * 8));
        out.write(&byte, 1);
    }
}

bool WriteFixtureMap(const std::filesystem::path& path, const char* locale = "zh-Hans") {
    const std::string metadata = std::string("{\"locale\":\"") + locale + "\"}";
    const std::string source = kHello;
    // Each library translates hello to a different sentence so tests can tell
    // which map is active after switching the translation language.
    const std::string target =
        std::strcmp(locale, "en-US") == 0
            ? "Hello, native subtitles replaced."
            : "\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x8c\xe5\x8e\x9f\xe7\x94\x9f"
              "\xe5\xad\x97\xe5\xb9\x95\xe5\xb7\xb2\xe6\x9b\xbf\xe6\x8d\xa2\xe3\x80\x82";
    std::ofstream out(path, std::ios::binary);
    out.write("NSRMAP1", 8);
    U32(out, 1); U32(out, 1); U32(out, static_cast<uint32_t>(metadata.size()));
    U32(out, 1); I64(out, 0);
    out.write(metadata.data(), metadata.size());
    U32(out, static_cast<uint32_t>(source.size()));
    U32(out, static_cast<uint32_t>(target.size()));
    U32(out, 0); U32(out, 0); I64(out, 0); I64(out, 1000);
    const char resource[8] = {1};
    out.write(resource, 8);
    out.write(source.data(), source.size());
    out.write(target.data(), target.size());
    return static_cast<bool>(out);
}

bool WriteConfiguration(const std::filesystem::path& plugin_root, bool wrong_timestamp,
                        bool subtitle_add, const char* extra_settings,
                        const char* locale = "zh-Hans") {
    std::error_code ec;
    std::filesystem::create_directories(plugin_root / L"profiles", ec);
    std::filesystem::create_directories(plugin_root / L"data", ec);
    if (ec) return false;
    const std::string database = std::string("data\\") + locale + ".nsr";
    {
        std::ofstream config(plugin_root / L"config.ini", std::ios::binary);
        config << "; fixture configuration\n[settings]\nenabled=1\nlocale=" << locale << "\n"
               << "database=" << database << "\n"
                  "fuzzy=0\nlog_matches=0\ncustom_reference=7\n"
               << "allow_any_caller=" << (subtitle_add ? 0 : 1) << '\n';
        if (extra_settings && *extra_settings) config << extra_settings;
    }
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(g_base + dos->e_lfanew);
    const uintptr_t function = subtitle_add ? reinterpret_cast<uintptr_t>(&FakeSubtitleAdd)
                                            : reinterpret_cast<uintptr_t>(&FakeTextLookup);
    const uint64_t rva = function - g_base;
    std::ostringstream expected;
    expected << std::hex << std::setfill('0');
    const auto* bytes = reinterpret_cast<const uint8_t*>(function);
    for (size_t i = 0; i < 16; ++i) {
        if (i) expected << ' ';
        expected << std::setw(2) << static_cast<unsigned>(bytes[i]);
    }
    std::ofstream profile(plugin_root / L"profiles" / L"fixture.ini", std::ios::binary);
    profile << "[identity]\nbuild=fixture-build\ncoff_timestamp=0x" << std::hex
            << (nt->FileHeader.TimeDateStamp + (wrong_timestamp ? 1u : 0u))
            << "\nimage_size=0x" << nt->OptionalHeader.SizeOfImage
            << "\n\n[hook]\nkind=" << (subtitle_add ? "subtitle_add" : "text_lookup")
            << "\nrva=0x" << rva << "\nexpected=" << expected.str()
            << "\narguments=" << (subtitle_add ? 3 : 2) << "\nencoding=utf8_ptr\n\n[callers]\nrvas=\n";
    if (subtitle_add) {
        const uint64_t getter_rva = reinterpret_cast<uintptr_t>(&FakeManagerGetter) - g_base;
        profile << "\n[subtitle]\nmanager_getter_rva=0x" << getter_rva
                << "\nmanager_slot_rva=0x" << (reinterpret_cast<uintptr_t>(&g_fake_manager) - g_base)
                << '\n';
    }
    // The fixture ships two translation libraries so the panel's translation
    // language row can switch between them (choices sorted: en-US, zh-Hans).
    const auto data_dir = plugin_root / L"data";
    bool maps_ok = WriteFixtureMap(data_dir / (std::string(locale) + ".nsr"), locale);
    if (std::strcmp(locale, "zh-Hans") != 0)
        maps_ok = maps_ok && WriteFixtureMap(data_dir / L"zh-Hans.nsr", "zh-Hans");
    if (std::strcmp(locale, "en-US") != 0)
        maps_ok = maps_ok && WriteFixtureMap(data_dir / L"en-US.nsr", "en-US");
    return maps_ok && static_cast<bool>(profile);
}

// Fixtures for the audio caption bridge test. They mirror tests/test_bridge.py:
// the bundled worker reads AudioProbe.state/.speech/.lookups from the ASI
// directory and appends captions to <plugin_root>/caption_queue.jsonl.
const char kIdleState[] =
    R"({"ns":0,"track":0,"clock":-1,"length":-1,"station":0,"tuned":0,"on":0,"started":0,)"
    R"("retune":0,"tick":1,"posok":0,"camok":0,"playing":[]})";
const char kRadioMusicState[] =
    R"({"ns":4086899508,"track":27125812,"clock":15.0,"length":183.14004,"station":4086899508,)"
    R"("tuned":4086899508,"on":1,"started":1,"retune":0,"tick":1,"posok":0,"camok":0,"playing":[]})";
const char kNpcState[] =
    R"({"ns":4086899508,"track":0,"clock":-1,"length":-1,"station":4086899508,"tuned":4086899508,)"
    R"("on":1,"started":1,"retune":0,"tick":1,"posok":0,"camok":0,"playing":[]})";

const char kRadioMusicEvents[] =
    R"({"seq":1083,"voice":629037996,"partial":236788879,"take":1,"query":2287123414,"serial":0,)"
    R"("dist":0.7,"sx":-2352.0,"sy":-5534.0,"sz":7.0})"
    "\n"
    R"({"seq":1084,"voice":803581780,"partial":236787868,"take":1,"query":8286088,"serial":0,)"
    R"("dist":-1.0,"sx":0.0,"sy":0.0,"sz":0.0})"
    "\n";

const char kNpcEvents[] =
    R"({"seq":3001,"voice":2006035318,"partial":1046023135,"take":1,"query":0,"serial":0,)"
    R"("dist":0.7,"sx":-2352.0,"sy":-5534.0,"sz":7.0})"
    "\n";

const char kPoliceLookupEvents[] =
    R"({"ev":"lookup","tick":211,"h":[1413563457,4278321153,740,44416,3758384707,3759516690,)"
    R"(4007317940,4294636344,2147555744,905969666],"hash":1204992047,"idx":201,"act":0,"rva":70977293})"
    "\n"
    R"({"ev":"play","tick":214,"h":[1413563457,4278321153,740,44416,3758384707,3759516690,)"
    R"(4007317940,4294636344,2147555744,905969666],"hash":1204992047,"idx":201,"ch":233,"cbank":423,)"
    R"("cidx":201,"pos":916,"rate":48000,"chn":1,"age":3,"st":65792})"
    "\n";

// Police-radio dispatch line captured from a live AudioProbe session: the
// lookup only carries act=0, the speech event reports partial=0 with the
// stream in "query".  The caption must be resolved from the lookup stream.
const char kDispatchLookupEvents[] =
    R"({"ev":"lookup","tick":35,"h":[1413563457,4278321153,1856,66832,2147623083,2147897892,)"
    R"(2424972267,2684311186,3221296400,905969666],"hash":1954592805,"idx":1166,"act":0,"rva":70977293})"
    "\n";

const char kDispatchEvents[] =
    R"({"seq":9001,"voice":2061474576,"partial":0,"take":1,"query":1954592805,"serial":0,)"
    R"("dist":-1.0,"sx":0.0,"sy":0.0,"sz":0.0})"
    "\n";

// UTF-8 fragments of the expected zh-Hans captions.
const char kMusicNeedle[] = "\xe6\x88\x91\xe4\xb9\x8b\xe5\x89\x8d\xe5\xa5\xbd\xe8\xb5\xb7\xe6\x9d\xa5";
const char kRadioNeedle[] = "\xe5\x8f\xaa\xe6\x94\xbe\xe5\x8a\xb2\xe6\xad\x8c";
const char kNpcNeedle[] = "\xe5\x90\xac\xe6\x88\x91\xe8\xaf\xb4";
const char kPoliceNeedle[] = "\xe6\x8a\x8a\xe6\x89\x8b\xe4\xb8\xbe\xe8\xb5\xb7\xe6\x9d\xa5";
const char kDispatchNeedle[] = "\xe5\xab\x8c\xe7\x8a\xaf\xe4\xbd\x93\xe5\x9e\x8b\xe9\xad\x81\xe6\xa2\xa7";

// Mirrors the tooling tree left by 6Mods / OpenSix: runtime and worker_assets
// (including worker_bundle.txt) are present, while tools/ and gamesub/ were
// skipped because they only contain .py sources. Files are hard-linked when
// possible so the fixture does not copy the ~300 MB caption pack.
bool LinkOrCopyTree(const std::filesystem::path& source, const std::filesystem::path& destination) {
    std::error_code ec;
    std::filesystem::create_directories(destination, ec);
    if (ec) return false;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             source, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) return false;
        const auto relative = entry.path().lexically_relative(source);
        if (relative.empty()) continue;
        const auto target = destination / relative;
        if (entry.is_directory(ec)) {
            std::filesystem::create_directories(target, ec);
            if (ec) return false;
            continue;
        }
        if (!entry.is_regular_file(ec)) continue;
        std::filesystem::create_directories(target.parent_path(), ec);
        if (ec) return false;
        std::error_code ignored;
        std::filesystem::remove(target, ignored);
        if (!CreateHardLinkW(target.c_str(), entry.path().c_str(), nullptr) &&
            !CopyFileW(entry.path().c_str(), target.c_str(), FALSE)) {
            return false;
        }
    }
    return !ec;
}

std::filesystem::path PrepareBundleToolingRoot(const std::filesystem::path& shadow,
                                               const std::filesystem::path& project_root) {
    std::error_code ec;
    std::filesystem::remove_all(shadow, ec);
    ec.clear();
    std::filesystem::create_directories(shadow, ec);
    if (ec) return {};
    const auto runtime = project_root / L"runtime";
    const auto assets = project_root / L"worker_assets";
    if (!std::filesystem::is_directory(runtime, ec) || !std::filesystem::is_directory(assets, ec))
        return {};
    if (!std::filesystem::is_regular_file(assets / L"worker_bundle.txt", ec)) return {};
    if (!LinkOrCopyTree(runtime, shadow / L"runtime")) return {};
    if (!LinkOrCopyTree(assets, shadow / L"worker_assets")) return {};
    return shadow;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4 && argc != 5) {
        std::cerr << "usage: test_integration.exe <GtaNativeSub.asi> <work-directory> "
                     "[--bad-profile|--subtitle-add|--menu|--menu-en|--bridge <project-root>|"
                     "--bridge-bundle <project-root>|"
                     "--no-manager <project-root>|--overlay-caption <project-root>]\n";
        return 2;
    }
    const bool bad_profile = argc == 4 && std::strcmp(argv[3], "--bad-profile") == 0;
    const bool subtitle_add = argc == 4 && std::strcmp(argv[3], "--subtitle-add") == 0;
    const bool menu_mode = argc == 4 && std::strcmp(argv[3], "--menu") == 0;
    const bool menu_en_mode = argc == 4 && std::strcmp(argv[3], "--menu-en") == 0;
    const bool bridge_mode = argc == 5 && std::strcmp(argv[3], "--bridge") == 0;
    const bool bridge_bundle_mode = argc == 5 && std::strcmp(argv[3], "--bridge-bundle") == 0;
    const bool no_manager_mode = argc == 5 && std::strcmp(argv[3], "--no-manager") == 0;
    const bool overlay_caption_mode = argc == 5 && std::strcmp(argv[3], "--overlay-caption") == 0;
    const bool tooling_mode = bridge_mode || bridge_bundle_mode || no_manager_mode || overlay_caption_mode;
    if (argc == 4 && !bad_profile && !subtitle_add && !menu_mode && !menu_en_mode) return 2;
    if (argc == 5 && !tooling_mode) return 2;
    g_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const std::filesystem::path work = argv[2];
    const auto plugins = work / L"integration" / L"plugins";
    const auto plugin_root = plugins / L"GtaNativeSub";
    std::error_code ec;
    std::filesystem::create_directories(plugins, ec);
    // The overlay-caption fixture exercises per-category style, the four
    // placement ranges and the legacy global style fallback: radio and police
    // override their own colours/scale, the other categories inherit the legacy
    // caption_scale / speaker_color / text_color / outline_color values.
    const char* caption_settings =
        overlay_caption_mode
            ? "caption_render=overlay\n"
              "caption_scale=120\n"
              "speaker_color=#FFAA00\n"
              "text_color=#00FF88\n"
              "outline_color=#102030\n"
              "top_y=9\nbottom_y=86\nside_y=48\nside_width=30\nside_inset=4\n"
              "show_radio=1\npos_radio=left\nscale_radio=140\n"
              "speaker_color_radio=#FF00AA\ntext_color_radio=#AAFF00\noutline_color_radio=#001122\n"
              "show_music=0\npos_music=top\n"
              "show_npc=1\npos_npc=right\n"
              "show_police=1\npos_police=right\nscale_police=90\n"
              "speaker_color_police=#123456\ntext_color_police=#654321\n"
              "outline_color_police=#ABCDEF\n"
              "show_military=0\npos_military=top\n"
              "show_police_report=1\npos_police_report=bottom\n"
              "menu_hotkey=F4\n"
            : (tooling_mode ? "caption_render=native\n" : "");
    if (ec || !WriteConfiguration(plugin_root, bad_profile, subtitle_add || tooling_mode,
                                  caption_settings, menu_en_mode ? "en-US" : "zh-Hans")) {
        std::cerr << "cannot prepare integration fixture\n";
        return 1;
    }
    if (tooling_mode) {
        std::filesystem::path tooling_root(argv[4]);
        if (bridge_bundle_mode) {
            tooling_root = PrepareBundleToolingRoot(work / L"integration" / L"bundle-tooling", tooling_root);
            if (tooling_root.empty()) {
                std::cerr << "cannot prepare the bundle tooling fixture (needs runtime/python.exe, "
                             "worker_assets/worker_bundle.txt and the caption pack)\n";
                return 1;
            }
        }
        SetEnvironmentVariableW(L"GTANATIVESUB_BRIDGE_ROOT", tooling_root.wstring().c_str());
        DeleteFileW((plugins / L"GtaNativeSub.log").c_str());
        DeleteFileW((plugin_root / L"caption_queue.jsonl").c_str());
        DeleteFileW((plugin_root / L"bridge_worker.log").c_str());
        if (!WriteFileText(plugins / L"AudioProbe.state", kIdleState) ||
            !WriteFileText(plugins / L"AudioProbe.speech", "") ||
            !WriteFileText(plugins / L"AudioProbe.lookups", "")) {
            std::cerr << "cannot write AudioProbe fixtures\n";
            return 1;
        }
    }
    const auto asi = plugins / L"GtaNativeSub.asi";
    if (!CopyFileW(std::filesystem::path(argv[1]).c_str(), asi.c_str(), FALSE)) {
        std::cerr << "CopyFileW failed: " << GetLastError() << '\n';
        return 1;
    }
    if (!subtitle_add && std::strcmp(FakeTextLookup(1, 0), kHello) != 0) {
        std::cerr << "fixture lookup is not functional before hooking\n";
        return 1;
    }

    HMODULE plugin = LoadLibraryW(asi.c_str());
    g_plugin = plugin;
    if (!plugin) {
        std::cerr << "LoadLibrary failed: " << GetLastError() << '\n';
        return 1;
    }
    auto entry = reinterpret_cast<vise_plugin_entry_fn>(GetProcAddress(plugin, "vise_plugin_init"));
    if (!entry) {
        std::cerr << "vise_plugin_init export is missing\n";
        return 1;
    }
    g_overlay_panel = reinterpret_cast<OverlayPanelFn>(GetProcAddress(plugin, "nsr_test_overlay_panel"));
    g_overlay_caption = reinterpret_cast<OverlayCaptionFn>(GetProcAddress(plugin, "nsr_test_overlay_caption"));
    g_caption_style = reinterpret_cast<CaptionStyleFn>(GetProcAddress(plugin, "nsr_test_caption_style"));
    g_input_state = reinterpret_cast<InputStateFn>(GetProcAddress(plugin, "nsr_test_input_state"));
    g_library_state = reinterpret_cast<LibraryStateFn>(GetProcAddress(plugin, "nsr_test_library_state"));
    g_swallow = reinterpret_cast<SwallowFn>(GetProcAddress(plugin, "nsr_test_swallow"));
    vise_host_api_v1 host{};
    host.size = sizeof(host);
    host.abi_major = VISE_ABI_MAJOR;
    host.abi_minor = VISE_ABI_MINOR;
    host.log = &HostLog;
    host.invoke_native = nullptr;
    host.target_image = &HostTargetImage;
    host.register_script = &HostRegisterScript;
    host.script_wait = &HostScriptWait;
    host.register_hook = &HostRegisterHook;
    host.query_capability = &HostQueryCapability;
    host.is_menu_open = &HostIsMenuOpen;
    host.register_hud = &HostRegisterHud;
    host.unregister_hud = &HostUnregisterHud;
    host.register_key = &HostRegisterKey;
    host.unregister_key = &HostUnregisterKey;
    host.register_pause_entry = &HostRegisterPauseEntry;
    host.unregister_pause_entry = &HostUnregisterPauseEntry;
    host.set_pause_page_active = &HostSetPausePageActive;
    host.return_to_pause_entry = &HostReturnToPauseEntry;
    vise_plugin_info_v1 info{};
    const vise_status_t status = entry(&host, &info);
    if (status != VISE_OK || !g_script) {
        std::cerr << "plugin init failed: " << static_cast<int>(status) << '\n';
        return 1;
    }
    g_script(g_script_user);
    if (bad_profile) {
        Sleep(1800);
        if (g_hook_created.load(std::memory_order_acquire)) {
            std::cerr << "hook was installed for a mismatched PE timestamp\n";
            return 1;
        }
        using BadLookupFn = const char* (*)(uint64_t, uint64_t);
        volatile BadLookupFn lookup = &FakeTextLookup;
        if (lookup(1, 0) != kHello) {
            std::cerr << "mismatched profile did not preserve original lookup\n";
            return 1;
        }
        std::cout << "Mismatched-build safety fallback passed.\n";
        return 0;
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while (!g_hook_created.load(std::memory_order_acquire) && std::chrono::steady_clock::now() < deadline)
        Sleep(25);
    if (!g_hook_created.load(std::memory_order_acquire)) {
        std::cerr << "native hook installation timed out\n";
        return 1;
    }
    Sleep(100);
    using LookupFn = const char* (*)(uint64_t, uint64_t);
    volatile LookupFn volatile_lookup = &FakeTextLookup;
    const auto* hooked_bytes = reinterpret_cast<const unsigned char*>(
        subtitle_add ? reinterpret_cast<const void*>(&FakeSubtitleAdd)
                     : reinterpret_cast<const void*>(&FakeTextLookup));
    std::cout << "Hooked entry byte=0x" << std::hex << std::setw(2) << std::setfill('0')
              << static_cast<unsigned>(hooked_bytes[0]) << std::dec << '\n';
    if (tooling_mode) {
        const auto log_path = plugins / L"GtaNativeSub.log";
        const auto queue_path = plugin_root / L"caption_queue.jsonl";
        const auto state_path = plugins / L"AudioProbe.state";
        const auto speech_path = plugins / L"AudioProbe.speech";
        const auto lookups_path = plugins / L"AudioProbe.lookups";
        const auto dump = [&](const char* title) {
            std::cerr << title << "\n--- GtaNativeSub.log ---\n"
                      << ReadFileText(log_path) << "\n--- caption_queue.jsonl ---\n"
                      << ReadFileText(queue_path) << "\n--- bridge_worker.log ---\n"
                      << ReadFileText(plugin_root / L"bridge_worker.log") << '\n';
        };
        if (!WaitFor([&] { return FileContains(log_path, "caption bridge started"); }, 15000)) {
            dump("caption bridge did not start");
            return 1;
        }
        if (bridge_bundle_mode &&
            (!FileContains(log_path, "caption bridge: worker layout=bundle") ||
             !FileContains(log_path, "caption bridge started:") ||
             FileContains(log_path, "worker layout=files"))) {
            dump("worker bundle layout was not used when tools/gamesub were absent");
            return 1;
        }
        // The bundled Python runtime needs a moment to import the probe modules;
        // both probe files start reading at their current end.
        Sleep(2500);
        if (overlay_caption_mode) {
            // Self-drawn native-style captions: the style is loaded from
            // config.ini, captions are delivered to the overlay renderer with
            // separate speaker/text, subtitle_add is never called and no
            // subtitle manager is needed (g_fake_manager stays 0).
            if (!g_overlay_caption || !g_overlay_panel || !g_caption_style) {
                std::cerr << "overlay diagnostic exports are missing\n";
                return 1;
            }
            const std::string style = CaptionStyleText();
            const std::string expected_style =
                "render=overlay top=9 bottom=86 side=48 side_width=30 side_inset=4 "
                "menu_language=auto "
                "show_radio=1 pos_radio=left scale_radio=140 speaker_radio=#FF00AA "
                "text_radio=#AAFF00 outline_radio=#001122 "
                "show_music=0 pos_music=top scale_music=120 speaker_music=#FFAA00 "
                "text_music=#00FF88 outline_music=#102030 "
                "show_npc=1 pos_npc=right scale_npc=120 speaker_npc=#FFAA00 "
                "text_npc=#00FF88 outline_npc=#102030 "
                "show_police=1 pos_police=right scale_police=90 speaker_police=#123456 "
                "text_police=#654321 outline_police=#ABCDEF "
                "show_military=0 pos_military=top scale_military=120 speaker_military=#FFAA00 "
                "text_military=#00FF88 outline_military=#102030 "
                "show_police_report=1 pos_police_report=bottom scale_police_report=120 "
                "speaker_police_report=#FFAA00 text_police_report=#00FF88 "
                "outline_police_report=#102030 hotkey=F4";
            if (style.find(expected_style) == std::string::npos) {
                std::cerr << "caption style was not loaded from config.ini:\n" << style << '\n';
                return 1;
            }
            if (!WriteFileText(state_path, kRadioMusicState) ||
                !AppendFileText(speech_path, kRadioMusicEvents)) {
                std::cerr << "cannot append radio/music probe events\n";
                return 1;
            }
            if (!AppendFileText(lookups_path, kPoliceLookupEvents)) {
                std::cerr << "cannot append dispatch probe events\n";
                return 1;
            }
            const auto wait_overlay = [&](const char* label, const std::string& needle) {
                if (WaitFor([&] { return OverlayCaptionText().find(needle) != std::string::npos; },
                            15000))
                    return true;
                dump((std::string("overlay caption is missing ") + label).c_str());
                std::cerr << "--- overlay captions ---\n" << OverlayCaptionText() << '\n';
                return false;
            };
            if (!wait_overlay("radio speaker", "Afrobank FM: ") ||
                !wait_overlay("radio", kRadioNeedle) ||
                !wait_overlay("police speaker", "\xe8\xad\xa6\xe5\x91\x98: ") ||
                !wait_overlay("police", kPoliceNeedle)) {
                return 1;
            }
            // Music is disabled in this fixture: its caption must be skipped
            // (logged as a disabled category) and never handed to the overlay.
            if (OverlayCaptionText().find(kMusicNeedle) != std::string::npos) {
                std::cerr << "a caption of a hidden category was painted:\n"
                          << OverlayCaptionText() << '\n';
                return 1;
            }
            if (!WaitFor([&] { return FileContains(log_path, "category music disabled"); },
                         4000)) {
                dump("hidden category caption was not logged as skipped");
                return 1;
            }
            {
                std::lock_guard<std::mutex> guard(g_calls_lock);
                if (!g_calls.empty()) {
                    std::cerr << "subtitle_add was called in overlay caption mode\n";
                    return 1;
                }
            }
            if (!WaitFor([&] { return FileContains(log_path, "source=overlay"); }, 4000) ||
                FileContains(log_path, "source=native")) {
                dump("bridge log did not record overlay caption delivery");
                return 1;
            }
            std::cout << "Overlay audio captions (native style, configurable position/colours, "
                         "no subtitle manager needed) integration passed.\n";
            return 0;
        }
        if (no_manager_mode) {
            // No subtitle manager is available (getter and slot both return 0
            // and subtitle_add was never called): captions must be dropped with
            // a log line, never painted by a separate overlay HUD and never
            // pushed to subtitle_add with a null manager.
            if (!g_overlay_caption || !g_overlay_panel) {
                std::cerr << "overlay diagnostic exports are missing\n";
                return 1;
            }
            if (!WriteFileText(state_path, kRadioMusicState) ||
                !AppendFileText(speech_path, kRadioMusicEvents)) {
                std::cerr << "cannot append radio/music probe events\n";
                return 1;
            }
            if (!AppendFileText(lookups_path, kDispatchLookupEvents) ||
                !AppendFileText(speech_path, kDispatchEvents)) {
                std::cerr << "cannot append dispatch probe events\n";
                return 1;
            }
            if (!WaitFor([&] { return FileContains(log_path, "no native subtitle manager"); }, 15000)) {
                dump("log has no dropped-caption entry without a subtitle manager");
                return 1;
            }
            {
                std::lock_guard<std::mutex> guard(g_calls_lock);
                if (!g_calls.empty()) {
                    std::cerr << "subtitle_add was called without a subtitle manager\n";
                    return 1;
                }
            }
            if (!OverlayCaptionText().empty()) {
                std::cerr << "captions were painted by the overlay HUD:\n"
                          << OverlayCaptionText() << '\n';
                return 1;
            }
            if (!WaitFor([&] { return FileContains(plugin_root / L"bridge_worker.log", "[worker"); },
                         3000)) {
                dump("bridge_worker.log was not written");
                return 1;
            }
            std::cout << "Missing subtitle manager handling (drop, no overlay HUD) integration passed.\n";
            return 0;
        }
        // The game never called subtitle_add in this fixture: the bridge must
        // resolve the subtitle manager from the profile getter / global slot.
        g_fake_manager = 0x00007FF6A0001000ULL;
        ClearSubtitleCalls();
        const auto expect_caption = [&](const char* label, const std::string& needle,
                                        int timeout_ms, const std::string& expected_prefix) {
            SubtitleCall found;
            if (!WaitForSubtitleContaining(needle, timeout_ms, &found)) {
                dump((std::string("missing ") + label + " caption").c_str());
                return false;
            }
            if (found.manager != 0x00007FF6A0001000ULL || found.duration < 1200 || found.duration > 12000) {
                std::cerr << label << " caption had unexpected manager/duration: manager=0x"
                          << std::hex << found.manager << std::dec
                          << " duration=" << found.duration << '\n';
                return false;
            }
            if (!expected_prefix.empty() &&
                found.text.compare(0, expected_prefix.size(), expected_prefix) != 0) {
                std::cerr << label << " caption is missing speaker prefix \"" << expected_prefix
                          << "\": " << found.text << '\n';
                return false;
            }
            std::cout << label << " caption ok: duration_ms=" << found.duration << '\n';
            return true;
        };

        // Music lyrics + radio host line. The fixture getter resolves the
        // subtitle manager from the fake global, mirroring the game slot.
        // The radio host line carries its station as the speaker prefix.
        if (!WriteFileText(state_path, kRadioMusicState) ||
            !AppendFileText(speech_path, kRadioMusicEvents)) {
            std::cerr << "cannot append radio/music probe events\n";
            return 1;
        }
        if (!expect_caption("radio", kRadioNeedle, 15000, "Afrobank FM: ") ||
            !expect_caption("music", kMusicNeedle, 15000, "")) {
            return 1;
        }

        // Nearby pedestrian chatter (first short cue is held back, next one shows).
        if (!WriteFileText(state_path, kNpcState)) {
            std::cerr << "cannot write NPC probe state\n";
            return 1;
        }
        Sleep(300);
        if (!AppendFileText(speech_path, kNpcEvents)) {
            std::cerr << "cannot append NPC probe event\n";
            return 1;
        }
        if (!expect_caption("npc", kNpcNeedle, 15000, "")) return 1;

        // Police dispatch lookup/play pair (officer voice -> 警员 speaker label).
        if (!AppendFileText(lookups_path, kPoliceLookupEvents)) {
            std::cerr << "cannot append police probe events\n";
            return 1;
        }
        if (!expect_caption("police", kPoliceNeedle, 15000,
                            "\xe8\xad\xa6\xe5\x91\x98: ")) {
            return 1;
        }

        const std::string queue = ReadFileText(queue_path);
        for (const char* kind : {"\"kind\":\"music\"", "\"kind\":\"radio\"", "\"kind\":\"npc\"",
                                 "\"kind\":\"police\""}) {
            if (queue.find(kind) == std::string::npos) {
                dump((std::string("queue is missing ") + kind).c_str());
                return 1;
            }
        }
        for (const char* speaker : {"\"speaker\":\"Afrobank FM\"", "\"speaker\":\"\xe8\xad\xa6\xe5\x91\x98\"",
                                    "\"speaker\":\"\""}) {
            if (queue.find(speaker) == std::string::npos) {
                dump((std::string("queue is missing ") + speaker).c_str());
                return 1;
            }
        }
        std::cout << (bridge_bundle_mode
                          ? "Audio caption bridge via worker bundle (music, radio, NPC, police) integration passed.\n"
                          : "Audio caption bridge (music, radio, NPC, police) integration passed.\n");
        return 0;
    }
    if (tooling_mode) return 2;
    if (menu_mode || menu_en_mode) {
        if (!g_key || !g_pause_select || !g_pause_command) {
            std::cerr << "hotkey or pause entry was not registered\n";
            return 1;
        }
        if (!g_overlay_panel) {
            std::cerr << "overlay panel diagnostic export is missing\n";
            return 1;
        }
        if (!g_caption_style) {
            std::cerr << "caption style diagnostic export is missing\n";
            return 1;
        }
        if (!g_input_state || !g_library_state) {
            std::cerr << "input state or translation library diagnostic export is missing\n";
            return 1;
        }
        const auto config = plugin_root / L"config.ini";
        const auto wait_style = [&](const std::string& expected, const char* what) {
            if (WaitFor([&] { return CaptionStyleText().find(expected) != std::string::npos; },
                        4000))
                return true;
            std::cerr << "caption style did not update (" << what << "): " << CaptionStyleText()
                      << '\n';
            return false;
        };
        const auto wait_config = [&](const std::string& expected, const char* what) {
            if (WaitFor([&] { return FileContains(config, expected); }, 4000)) return true;
            std::cerr << "caption setting was not written back to config.ini (" << what << ")\n";
            return false;
        };
        const std::string default_style =
            "render=overlay top=7 bottom=88 side=52 side_width=26 side_inset=3 "
            "menu_language=auto "
            "show_radio=1 pos_radio=top scale_radio=100 speaker_radio=#D9A6FF "
            "text_radio=#FFFFFF outline_radio=#000000 "
            "show_music=1 pos_music=top scale_music=100 speaker_music=#D9A6FF "
            "text_music=#FFFFFF outline_music=#000000 "
            "show_npc=1 pos_npc=bottom scale_npc=100 speaker_npc=#D9A6FF "
            "text_npc=#FFFFFF outline_npc=#000000 "
            "show_police=1 pos_police=bottom scale_police=100 speaker_police=#D9A6FF "
            "text_police=#FFFFFF outline_police=#000000 "
            "show_military=1 pos_military=bottom scale_military=100 speaker_military=#D9A6FF "
            "text_military=#FFFFFF outline_military=#000000 "
            "show_police_report=1 pos_police_report=bottom scale_police_report=100 "
            "speaker_police_report=#D9A6FF text_police_report=#FFFFFF "
            "outline_police_report=#000000";
        if (CaptionStyleText().find(default_style) == std::string::npos) {
            std::cerr << "unexpected default caption style: " << CaptionStyleText() << '\n';
            return 1;
        }
        if (menu_en_mode) {
            // The panel follows the subtitle library locale (en-US here): all
            // labels, tab names and the footer are English by default, the
            // hotkey defaults to F8, and the display language is independent
            // from the translation language.
            const char kZhHello[] =
                "\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x8c\xe5\x8e\x9f\xe7\x94\x9f"
                "\xe5\xad\x97\xe5\xb9\x95\xe5\xb7\xb2\xe6\x9b\xbf\xe6\x8d\xa2\xe3\x80\x82";
            const char kEnHello[] = "Hello, native subtitles replaced.";
            if (InputStateText().find("hotkey=F8") == std::string::npos ||
                InputStateText().find("menu_open=0") == std::string::npos ||
                InputStateText().find("held=0") == std::string::npos) {
                std::cerr << "unexpected initial input state: " << InputStateText() << '\n';
                return 1;
            }
            if (LibraryStateText().find("locale=en-US") == std::string::npos ||
                LibraryStateText().find("index=0 choices=en-US,zh-Hans") == std::string::npos) {
                std::cerr << "unexpected initial translation library: " << LibraryStateText()
                          << '\n';
                return 1;
            }
            PressKey(VK_F9);  // F9 must not open the panel any more
            if (OverlayPanelText().find("visible=1") != std::string::npos) {
                std::cerr << "F9 still opens the panel\n";
                return 1;
            }
            PressKey(VK_F8);
            {
                const std::string panel = OverlayPanelText();
                for (const char* needle :
                     {"visible=1", "badge=0.5.2", "title=GtaNativeSub Settings",
                      "tab=0 count=5 tabs=General|Categories|Placement|Panel|Updates",
                      "row kind=0 index=0 on=1 label=Enabled value=ON",
                      "row kind=0 index=1 on=0 label=Fuzzy match value=OFF",
                      "row kind=1 index=2 on=0 label=Threshold value=0.92",
                      "row kind=1 index=3 on=0 label=Margin value=0.03",
                      "row kind=0 index=4 on=1 label=Any caller value=ON",
                      "row kind=0 index=5 on=0 label=Log matches value=OFF",
                      "row kind=0 index=6 on=1 label=Caption render value=Custom overlay",
                      "Tab Page"}) {
                    if (panel.find(needle) == std::string::npos) {
                        std::cerr << "English panel is missing '" << needle << "':\n"
                                  << panel << '\n';
                        return 1;
                    }
                }
            }
            if (SwallowKey(0x57) != 0 || SwallowKey(VK_UP) != 1) {
                std::cerr << "swallow policy is wrong on the English panel\n";
                return 1;
            }
            // Categories tab: each row summarises state, placement and size.
            PressKey(VK_TAB);
            {
                const std::string panel = OverlayPanelText();
                for (const char* needle :
                     {"tab=1 count=5", "cursor=15",
                      "row kind=4 index=15 on=1 label=Radio & podcasts value=Top \xC2\xB7 100%",
                      "row kind=4 index=16 on=1 label=Music & lyrics value=Top \xC2\xB7 100%",
                      "row kind=4 index=17 on=1 label=NPC dialogue "
                      "value=Bottom (native) \xC2\xB7 100%",
                      "row kind=4 index=18 on=1 label=Police radio "
                      "value=Bottom (native) \xC2\xB7 100%",
                      "row kind=4 index=19 on=1 label=Mile Zero: base & military radio "
                      "value=Bottom (native) \xC2\xB7 100%",
                      "row kind=4 index=20 on=1 label=Police report extras "
                      "value=Bottom (native) \xC2\xB7 100%"}) {
                    if (panel.find(needle) == std::string::npos) {
                        std::cerr << "English categories page is missing '" << needle << "':\n"
                                  << panel << '\n';
                        return 1;
                    }
                }
            }
            PressKey(VK_RETURN);  // radio style page: show, position, size, 3 colours
            {
                const std::string detail = OverlayPanelText();
                for (const char* needle :
                     {"tab=1 count=5", "cursor=100",
                      "row kind=0 index=100 on=1 label=Show this category value=ON",
                      "row kind=1 index=101 on=0 label=Position value=Top",
                      "row kind=1 index=102 on=0 label=Font size value=100%",
                      "label=Speaker color value=#D9A6FF swatch=#D9A6FF",
                      "label=Text color value=#FFFFFF swatch=#FFFFFF",
                      "label=Outline color value=#000000 swatch=#000000",
                      "row kind=2 index=106 on=0 label=Back to categories value=Esc",
                      "Esc Back"}) {
                    if (detail.find(needle) == std::string::npos) {
                        std::cerr << "English category style page is missing '" << needle
                                  << "':\n" << detail << '\n';
                        return 1;
                    }
                }
            }
            PressKey(VK_ESCAPE);  // back to the category list
            if (!WaitFor([] {
                    return OverlayPanelText().find("tab=1 count=5") != std::string::npos &&
                           PanelHasLine(OverlayPanelText(), "cursor=15") &&
                           OverlayPanelText().find("index=100") == std::string::npos &&
                           OverlayPanelText().find("visible=1") != std::string::npos;
                }, 4000)) {
                std::cerr << "Esc did not return from the style page to the categories:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            PressKey(VK_TAB);  // Placement tab
            {
                const std::string panel = OverlayPanelText();
                for (const char* needle :
                     {"tab=2 count=5", "cursor=10",
                      "row kind=1 index=10 on=0 label=Top position value=7%",
                      "row kind=1 index=11 on=0 label=Bottom position value=88%",
                      "row kind=1 index=12 on=0 label=Side vertical position value=52%",
                      "row kind=1 index=13 on=0 label=Side max width value=26%",
                      "row kind=1 index=14 on=0 label=Side edge inset value=3%"}) {
                    if (panel.find(needle) == std::string::npos) {
                        std::cerr << "English placement page is missing '" << needle << "':\n"
                                  << panel << '\n';
                        return 1;
                    }
                }
            }
            PressKey(VK_TAB);  // Panel & language tab
            {
                const std::string panel = OverlayPanelText();
                for (const char* needle :
                     {"tab=3 count=5", "cursor=7",
                      "row kind=1 index=7 on=0 label=Display language value=Auto (English)",
                      "row kind=1 index=8 on=0 label=Translation language "
                      "value=English (en-US)",
                      "row kind=2 index=9 on=0 label=Menu hotkey value=F8",
                      "row kind=2 index=21 on=0 label=Reload map value=Enter",
                      "row kind=2 index=22 on=0 label=Restore defaults value=Enter",
                      "row kind=2 index=23 on=0 label=Close value=Esc"}) {
                    if (panel.find(needle) == std::string::npos) {
                        std::cerr << "English panel page is missing '" << needle << "':\n"
                                  << panel << '\n';
                        return 1;
                    }
                }
            }
            PressKey(VK_RIGHT);  // auto -> zh-Hans
            if (!wait_style("menu_language=zh-Hans", "menu_language") ||
                !wait_config("menu_language=zh-Hans", "menu_language"))
                return 1;
            if (OverlayPanelText().find("title=GtaNativeSub 设置") == std::string::npos ||
                OverlayPanelText().find("value=简体中文") == std::string::npos) {
                std::cerr << "panel did not switch to Simplified Chinese:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            PressKey(VK_RIGHT);  // zh-Hans -> zh-Hant
            if (!wait_config("menu_language=zh-Hant", "menu_language")) return 1;
            if (OverlayPanelText().find("title=GtaNativeSub 設定") == std::string::npos ||
                OverlayPanelText().find("面板與語言") == std::string::npos) {
                std::cerr << "panel did not switch to Traditional Chinese:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            PressKey(VK_RIGHT);  // zh-Hant -> en
            if (!wait_style("menu_language=en", "menu_language") ||
                !wait_config("menu_language=en", "menu_language"))
                return 1;
            if (OverlayPanelText().find("title=GtaNativeSub Settings") == std::string::npos ||
                OverlayPanelText().find("label=Display language") == std::string::npos) {
                std::cerr << "panel did not switch back to English:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            for (int i = 0; i < 3; ++i) PressKey(VK_LEFT);  // en -> auto (follows en-US)
            if (!wait_style("menu_language=auto", "menu_language") ||
                !wait_config("menu_language=auto", "menu_language"))
                return 1;
            if (!WaitFor([] {
                    return OverlayPanelText().find("title=GtaNativeSub Settings") !=
                           std::string::npos;
                }, 4000)) {
                std::cerr << "panel did not return to the library language:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            // Translation language row (item 8): switches the active map. With
            // the display language on auto the panel follows the new library.
            PressKey(VK_DOWN);  // -> Translation language (item 8)
            PressKey(VK_RIGHT);  // en-US (index 0) -> zh-Hans (index 1)
            if (!WaitFor([&] {
                    return LibraryStateText().find("locale=zh-Hans") != std::string::npos &&
                           LibraryStateText().find("index=1") != std::string::npos &&
                           FileContains(config, "locale=zh-Hans") &&
                           FileContains(config, "database=data\\zh-Hans.nsr");
                }, 4000)) {
                std::cerr << "translation language did not switch to zh-Hans: "
                          << LibraryStateText() << '\n'
                          << ReadFileText(config) << '\n';
                return 1;
            }
            {
                const char* const translated = volatile_lookup(1, 0);
                if (!translated || std::strcmp(translated, kZhHello) != 0) {
                    std::cerr << "zh-Hans map is not active after switching: "
                              << (translated ? translated : "<null>") << '\n';
                    return 1;
                }
            }
            if (!WaitFor([] {
                    return OverlayPanelText().find("title=GtaNativeSub 设置") !=
                               std::string::npos &&
                           OverlayPanelText().find("value=简体中文 (zh-Hans)") !=
                               std::string::npos;
                }, 4000)) {
                std::cerr << "panel did not follow the library to Simplified Chinese:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            PressKey(VK_LEFT);  // zh-Hans (index 1) -> en-US (index 0)
            if (!WaitFor([&] {
                    return LibraryStateText().find("locale=en-US") != std::string::npos &&
                           LibraryStateText().find("index=0") != std::string::npos &&
                           FileContains(config, "locale=en-US") &&
                           FileContains(config, "database=data\\en-US.nsr");
                }, 4000)) {
                std::cerr << "translation language did not switch back to en-US: "
                          << LibraryStateText() << '\n';
                return 1;
            }
            {
                const char* const translated = volatile_lookup(1, 0);
                if (!translated || std::strcmp(translated, kEnHello) != 0) {
                    std::cerr << "en-US map is not active after switching: "
                              << (translated ? translated : "<null>") << '\n';
                    return 1;
                }
            }
            if (!WaitFor([] {
                    return OverlayPanelText().find("title=GtaNativeSub Settings") !=
                               std::string::npos &&
                           OverlayPanelText().find("value=English (en-US)") !=
                               std::string::npos;
                }, 4000)) {
                std::cerr << "panel did not follow the library back to English:/n"
                          << OverlayPanelText() << '\n';
                return 1;
            }
            if (CheckUpdateTab(true)) return 1;
            PressKey(VK_ESCAPE);
            if (!WaitFor([] { return OverlayPanelText().find("visible=0") != std::string::npos; },
                         4000)) {
                std::cerr << "panel stayed visible after Esc:/n" << OverlayPanelText() << '\n';
                return 1;
            }
            if (InputStateText().find("menu_open=0") == std::string::npos ||
                InputStateText().find("capture=0") == std::string::npos ||
                InputStateText().find("held=0") == std::string::npos) {
                std::cerr << "closing the panel did not release input capture: "
                          << InputStateText() << '\n';
                return 1;
            }
            std::cout << "Localised settings panel (tabs, display language override, translation "
                         "library switch, F8 hotkey) integration passed.\n";
            return 0;
        }

        // ---- Simplified Chinese fixture: tabs, style pages, input state machine ----
        const char kEnHello[] = "Hello, native subtitles replaced.";
        const char kZhHello[] =
            "\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x8c\xe5\x8e\x9f\xe7\x94\x9f"
            "\xe5\xad\x97\xe5\xb9\x95\xe5\xb7\xb2\xe6\x9b\xbf\xe6\x8d\xa2\xe3\x80\x82";
        if (InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("capture=0") == std::string::npos ||
            InputStateText().find("menu_open=0") == std::string::npos ||
            InputStateText().find("held=0") == std::string::npos) {
            std::cerr << "unexpected initial input state: " << InputStateText() << '\n';
            return 1;
        }
        if (LibraryStateText().find("locale=zh-Hans") == std::string::npos ||
            LibraryStateText().find("index=1 choices=en-US,zh-Hans") == std::string::npos) {
            std::cerr << "unexpected initial translation library: " << LibraryStateText() << '\n';
            return 1;
        }
        PressKey(VK_F9);  // F9 no longer opens the panel
        if (OverlayPanelText().find("visible=1") != std::string::npos) {
            std::cerr << "F9 still opens the panel\n";
            return 1;
        }
        PressKey(VK_F8);
        const std::string panel = OverlayPanelText();
        for (const char* needle :
             {"visible=1", "badge=0.5.2", "title=GtaNativeSub 设置",
              "tab=0 count=5 tabs=通用|分类|位置|面板|更新", "cursor=0",
              "row kind=0 index=0 on=1 label=启用字幕替换 value=开",
              "row kind=0 index=1 on=0 label=模糊匹配 value=关",
              "row kind=1 index=2 on=0 label=模糊阈值 value=0.92",
              "row kind=1 index=3 on=0 label=模糊容差 value=0.03",
              "row kind=0 index=4 on=1 label=允许任意调用方 value=开",
              "row kind=0 index=5 on=0 label=匹配日志 value=关",
              "row kind=0 index=6 on=1 label=字幕显示方式 value=自定义叠加",
              "Tab 切页"}) {
            if (panel.find(needle) == std::string::npos) {
                std::cerr << "panel model is missing '" << needle << "':\n" << panel << '\n';
                return 1;
            }
        }
        if (InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("capture=1") == std::string::npos ||
            InputStateText().find("capturing=0") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos) {
            std::cerr << "opening the panel did not request keyboard capture: "
                      << InputStateText() << '\n';
            return 1;
        }
        // Swallow policy: only the keys the menu consumes are taken away from the
        // game; typing / movement keys still reach the game while the panel is open.
        for (int vk : {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_ESCAPE, VK_BACK, VK_TAB,
                       VK_F8}) {
            if (SwallowKey(vk) != 1) {
                std::cerr << "menu key vk=" << vk << " is not swallowed while the panel is open\n";
                return 1;
            }
        }
        for (int vk : {0x57, 0x41, 0x53, 0x44, 0x4B, VK_SPACE, VK_F1}) {
            if (SwallowKey(vk) != 0) {
                std::cerr << "non-menu key vk=" << vk << " would be swallowed while the panel is "
                             "open\n";
                return 1;
            }
        }
        PressKey(VK_RETURN);  // the cursor starts on "启用字幕替换" (item 0)
        if (volatile_lookup(1, 0) != kHello) {
            std::cerr << "disabling replacement from the menu had no effect\n";
            return 1;
        }
        if (!WaitFor([&] { return FileContains(config, "enabled=0"); }, 4000)) {
            std::cerr << "menu change was not written back to config.ini\n";
            return 1;
        }
        if (!FileContains(config, "; fixture configuration") ||
            !FileContains(config, "custom_reference=7")) {
            std::cerr << "config.ini comments or unknown keys were lost on save\n";
            return 1;
        }
        if (OverlayPanelText().find("row kind=0 index=0 on=0 label=启用字幕替换 value=关") ==
            std::string::npos) {
            std::cerr << "overlay panel did not reflect the disabled toggle\n";
            return 1;
        }
        PressKey(VK_RETURN);
        if (!WaitFor([&] {
                const char* text = volatile_lookup(1, 0);
                return text && std::strcmp(text, kZhHello) == 0;
            }, 4000)) {
            std::cerr << "re-enabling replacement from the menu had no effect\n";
            return 1;
        }
        if (!WaitFor([&] { return FileContains(config, "enabled=1"); }, 4000)) {
            std::cerr << "re-enabled state was not written back to config.ini\n";
            return 1;
        }
        // Slot navigation on the General tab: 0 Enabled -> 1 Fuzzy -> 2 Threshold.
        PressKey(VK_DOWN);
        PressKey(VK_DOWN);
        if (!PanelHasLine(OverlayPanelText(), "cursor=2")) {
            std::cerr << "cursor did not reach the threshold row:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        // Holding an arrow key repeats while held and stops the moment it is
        // released; stale repeat events after release must not change the value.
        PressKeyDown(VK_RIGHT, 0);  // 0.92 -> 0.93, key now held
        if (InputStateText().find("held=39") == std::string::npos) {
            std::cerr << "held key was not tracked: " << InputStateText() << '\n';
            return 1;
        }
        PressKeyDown(VK_RIGHT, VISE_KEY_MOD_REPEAT);  // throttled echo: ignored
        Sleep(60);
        PressKeyDown(VK_RIGHT, VISE_KEY_MOD_REPEAT);  // repeat while held: 0.93 -> 0.94
        PressKeyUp(VK_RIGHT);
        if (InputStateText().find("held=0") == std::string::npos) {
            std::cerr << "key release did not clear the held key: " << InputStateText() << '\n';
            return 1;
        }
        const std::string held_value = PanelLineValue(OverlayPanelText(), 2);
        if (held_value != "0.94") {
            std::cerr << "key repeat while held did not step twice (got '" << held_value << "')\n";
            return 1;
        }
        if (!wait_config("fuzzy_threshold=0.94", "fuzzy_threshold")) return 1;
        for (int i = 0; i < 4; ++i) {
            PressKeyDown(VK_RIGHT, VISE_KEY_MOD_REPEAT);  // stale repeats after key-up
            PressKeyUp(VK_RIGHT);
        }
        Sleep(80);
        if (PanelLineValue(OverlayPanelText(), 2) != "0.94") {
            std::cerr << "value kept changing after the key was released:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        // Tab switches pages; the cursor of every page is remembered.
        PressKey(VK_TAB);  // -> Categories (tab 1), item 15
        {
            const std::string page = OverlayPanelText();
            for (const char* needle :
                 {"tab=1 count=5", "cursor=15",
                  "row kind=4 index=15 on=1 label=广播和播客 value=顶部 \xC2\xB7 100%",
                  "row kind=4 index=16 on=1 label=音乐和歌词 value=顶部 \xC2\xB7 100%",
                  "row kind=4 index=17 on=1 label=NPC对话 value=底部原生 \xC2\xB7 100%",
                  "row kind=4 index=18 on=1 label=警用无线电 value=底部原生 \xC2\xB7 100%",
                  "row kind=4 index=19 on=1 label=零英里：基地和军用无线电 "
                  "value=底部原生 \xC2\xB7 100%",
                  "row kind=4 index=20 on=1 label=警务报道补充 value=底部原生 \xC2\xB7 100%"}) {
                if (page.find(needle) == std::string::npos) {
                    std::cerr << "categories page is missing '" << needle << "':\n"
                              << page << '\n';
                    return 1;
                }
            }
        }
        PressKey(VK_TAB);  // -> Placement (tab 2)
        {
            const std::string page = OverlayPanelText();
            for (const char* needle :
                 {"tab=2 count=5", "cursor=10",
                  "row kind=1 index=10 on=0 label=顶部位置 value=7%",
                  "row kind=1 index=11 on=0 label=底部位置 value=88%",
                  "row kind=1 index=12 on=0 label=侧面垂直位置 value=52%",
                  "row kind=1 index=13 on=0 label=侧面最大宽度 value=26%",
                  "row kind=1 index=14 on=0 label=侧面边距 value=3%"}) {
                if (page.find(needle) == std::string::npos) {
                    std::cerr << "placement page is missing '" << needle << "':\n"
                              << page << '\n';
                    return 1;
                }
            }
        }
        PressKey(VK_TAB);  // -> Panel & language (tab 3)
        {
            const std::string page = OverlayPanelText();
            for (const char* needle :
                 {"tab=3 count=5", "cursor=7",
                  "row kind=1 index=7 on=0 label=显示语言 value=自动 (简体中文)",
                  "row kind=1 index=8 on=0 label=翻译语言 value=简体中文 (zh-Hans)",
                  "row kind=2 index=9 on=0 label=菜单快捷键 value=F8",
                  "row kind=2 index=21 on=0 label=重新加载词库 value=Enter",
                  "row kind=2 index=22 on=0 label=恢复默认设置 value=Enter",
                  "row kind=2 index=23 on=0 label=关闭面板 value=Esc"}) {
                if (page.find(needle) == std::string::npos) {
                    std::cerr << "panel page is missing '" << needle << "':\n"
                              << page << '\n';
                    return 1;
                }
            }
        }
        PressKey(VK_TAB);  // -> Update tab (tab 4), cursor=24
        if (OverlayPanelText().find("tab=4 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=24")) {
            std::cerr << "Tab did not reach the Update page:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_TAB);  // wraps to General; the cursor remembers the threshold row (slot 2)
        if (OverlayPanelText().find("tab=0 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=2")) {
            std::cerr << "Tab wrap did not restore the General page cursor:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKeyMod(VK_TAB, VISE_KEY_MOD_SHIFT);  // Shift+Tab -> Update tab (tab 4)
        PressKeyMod(VK_TAB, VISE_KEY_MOD_SHIFT);  // Shift+Tab -> Panel & language (tab 3)
        if (OverlayPanelText().find("tab=3 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=7")) {
            std::cerr << "Shift+Tab did not return to the panel page:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        // Display language row (item 7): auto -> zh-Hans -> zh-Hant -> en -> auto.
        PressKey(VK_RIGHT);
        if (!wait_style("menu_language=zh-Hans", "menu_language") ||
            !wait_config("menu_language=zh-Hans", "menu_language"))
            return 1;
        if (OverlayPanelText().find("label=显示语言 value=简体中文") == std::string::npos) {
            std::cerr << "display language value did not update:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // zh-Hant
        if (!wait_config("menu_language=zh-Hant", "menu_language")) return 1;
        if (OverlayPanelText().find("title=GtaNativeSub 設定") == std::string::npos ||
            OverlayPanelText().find("面板與語言") == std::string::npos) {
            std::cerr << "panel did not switch to Traditional Chinese:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // en
        if (!wait_style("menu_language=en", "menu_language") ||
            !wait_config("menu_language=en", "menu_language"))
            return 1;
        if (OverlayPanelText().find("title=GtaNativeSub Settings") == std::string::npos ||
            OverlayPanelText().find("label=Display language") == std::string::npos) {
            std::cerr << "panel did not switch to English:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        for (int i = 0; i < 3; ++i) PressKey(VK_LEFT);  // -> auto (follows zh-Hans)
        if (!wait_style("menu_language=auto", "menu_language") ||
            !wait_config("menu_language=auto", "menu_language"))
            return 1;
        if (!WaitFor([] {
                return OverlayPanelText().find("title=GtaNativeSub 设置") != std::string::npos;
            }, 4000)) {
            std::cerr << "panel did not return to the library language:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        // Translation language row (item 8): cycles installed maps; the active
        // lookup, config.ini (locale/database) and (auto display) the panel
        // language follow the selected library.
        PressKey(VK_DOWN);  // -> Translation language (item 8)
        PressKey(VK_LEFT);  // zh-Hans (index 1) -> en-US (index 0)
        if (!WaitFor([&] {
                return LibraryStateText().find("locale=en-US") != std::string::npos &&
                       LibraryStateText().find("index=0") != std::string::npos &&
                       FileContains(config, "locale=en-US") &&
                       FileContains(config, "database=data\\en-US.nsr");
            }, 4000)) {
            std::cerr << "translation language did not switch to en-US: " << LibraryStateText()
                      << '\n'
                      << ReadFileText(config) << '\n';
            return 1;
        }
        {
            const char* const english = volatile_lookup(1, 0);
            if (!english || std::strcmp(english, kEnHello) != 0) {
                std::cerr << "switching the translation language did not change the active map: "
                          << (english ? english : "<null>") << '\n';
                return 1;
            }
        }
        if (!WaitFor([] {
                return OverlayPanelText().find("title=GtaNativeSub Settings") !=
                           std::string::npos &&
                       OverlayPanelText().find("value=English (en-US)") != std::string::npos;
            }, 4000)) {
            std::cerr << "auto display language did not follow the switched library:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // en-US (index 0) -> zh-Hans (index 1)
        if (!WaitFor([&] {
                return LibraryStateText().find("locale=zh-Hans") != std::string::npos &&
                       LibraryStateText().find("index=1") != std::string::npos &&
                       FileContains(config, "locale=zh-Hans") &&
                       FileContains(config, "database=data\\zh-Hans.nsr");
            }, 4000)) {
            std::cerr << "translation language did not switch back to zh-Hans: "
                      << LibraryStateText() << '\n';
            return 1;
        }
        {
            const char* const chinese = volatile_lookup(1, 0);
            if (!chinese || std::strcmp(chinese, kZhHello) != 0) {
                std::cerr << "switching back to zh-Hans did not restore the Chinese map: "
                          << (chinese ? chinese : "<null>") << '\n';
                return 1;
            }
        }
        if (!WaitFor([] {
                return OverlayPanelText().find("title=GtaNativeSub 设置") != std::string::npos &&
                       OverlayPanelText().find("value=简体中文 (zh-Hans)") != std::string::npos;
            }, 4000)) {
            std::cerr << "panel did not follow the library back to Simplified Chinese:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        // Menu hotkey row (item 9): Enter starts capture, reserved keys are
        // ignored, Esc cancels, a bindable key becomes the new panel hotkey and
        // is active immediately (no restart).
        PressKey(VK_DOWN);  // -> Menu hotkey (item 9)
        PressKey(VK_RETURN);  // start capture
        if (InputStateText().find("capturing=1") == std::string::npos ||
            OverlayPanelText().find("value=按新键…") == std::string::npos) {
            std::cerr << "hotkey capture did not start: " << InputStateText() << '\n'
                      << OverlayPanelText() << '\n';
            return 1;
        }
        // While capturing a new hotkey every key is swallowed so the candidate
        // key and the reserved keys never leak into the game.
        for (int vk : {0x57, VK_TAB, VK_ESCAPE, VK_UP}) {
            if (SwallowKey(vk) != 1) {
                std::cerr << "key vk=" << vk << " is not swallowed during hotkey capture\n";
                return 1;
            }
        }
        PressKey(VK_LEFT);    // reserved (navigation): ignored
        PressKey(VK_RETURN);  // reserved: ignored
        PressKey(VK_TAB);     // reserved (page switch): ignored
        PressKey(VK_SHIFT);   // pure modifier: ignored
        if (InputStateText().find("capturing=1") == std::string::npos ||
            InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos) {
            std::cerr << "a reserved key ended hotkey capture: " << InputStateText() << '\n';
            return 1;
        }
        PressKey(VK_ESCAPE);  // cancel capture; the panel stays open
        if (InputStateText().find("capturing=0") == std::string::npos ||
            InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos) {
            std::cerr << "Esc did not cancel hotkey capture: " << InputStateText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);  // start capture again
        PressKey('K');        // bind K
        if (InputStateText().find("hotkey=K") == std::string::npos ||
            InputStateText().find("capturing=0") == std::string::npos) {
            std::cerr << "binding K as the panel hotkey failed: " << InputStateText() << '\n';
            return 1;
        }
        if (!wait_style(" hotkey=K", "menu_hotkey") ||
            !wait_config("menu_hotkey=K", "menu_hotkey"))
            return 1;
        if (OverlayPanelText().find("row kind=2 index=9 on=0 label=菜单快捷键 value=K") ==
            std::string::npos) {
            std::cerr << "hotkey row did not show the new key:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        if (SwallowKey('K') != 1 || SwallowKey(VK_F8) != 0 || SwallowKey(0x57) != 0) {
            std::cerr << "swallow policy did not follow the new hotkey\n";
            return 1;
        }
        PressKey('K');  // the new hotkey closes the panel
        if (!WaitFor([] { return OverlayPanelText().find("visible=0") != std::string::npos; },
                     4000) ||
            InputStateText().find("capture=0") == std::string::npos ||
            InputStateText().find("menu_open=0") == std::string::npos ||
            InputStateText().find("held=0") == std::string::npos) {
            std::cerr << "the new hotkey did not close the panel: " << InputStateText() << '\n';
            return 1;
        }
        if (SwallowKey(VK_UP) != 0) {
            std::cerr << "keys are still swallowed after the panel closed\n";
            return 1;
        }
        PressKey(VK_F8);  // the previous hotkey no longer toggles the panel
        if (OverlayPanelText().find("visible=1") != std::string::npos ||
            InputStateText().find("menu_open=0") == std::string::npos) {
            std::cerr << "F8 still toggles the panel after rebinding: " << InputStateText()
                      << '\n';
            return 1;
        }
        PressKey('K');  // the new hotkey re-opens the panel; cursor stays on item 9
        if (OverlayPanelText().find("visible=1") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos ||
            InputStateText().find("capture=1") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=9")) {
            std::cerr << "the new hotkey did not re-open the panel: " << InputStateText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);  // start capture
        PressKey(VK_F8);      // bind F8 again
        if (InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("capturing=0") == std::string::npos ||
            !wait_style(" hotkey=F8", "menu_hotkey") ||
            !wait_config("menu_hotkey=F8", "menu_hotkey"))
            return 1;
        PressKey('K');  // K is no longer the hotkey: the panel stays open
        if (OverlayPanelText().find("visible=1") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos ||
            SwallowKey('K') != 0) {
            std::cerr << "K still toggles the panel after restoring F8: " << InputStateText()
                      << '\n';
            return 1;
        }
        PressKey(VK_F8);  // the restored hotkey closes ...
        if (!WaitFor([] { return OverlayPanelText().find("visible=0") != std::string::npos; },
                     4000))
            return 1;
        PressKey(VK_F8);  // ... and re-opens the panel
        if (OverlayPanelText().find("visible=1") == std::string::npos ||
            InputStateText().find("menu_open=1") == std::string::npos) {
            std::cerr << "F8 did not re-open the panel: " << InputStateText() << '\n';
            return 1;
        }
        // Placement ranges (tab 2, Shift+Tab from the panel page).
        PressKeyMod(VK_TAB, VISE_KEY_MOD_SHIFT);
        if (OverlayPanelText().find("tab=2 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=10")) {
            std::cerr << "Shift+Tab did not reach the placement page:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // top 7 -> 8
        if (!wait_style(" top=8 bottom=88", "top_y") || !wait_config("top_y=8", "top_y"))
            return 1;
        PressKey(VK_DOWN);
        PressKey(VK_RIGHT);  // bottom 88 -> 89
        if (!wait_style(" bottom=89", "bottom_y") || !wait_config("bottom_y=89", "bottom_y"))
            return 1;
        PressKey(VK_DOWN);
        PressKey(VK_RIGHT);  // side_y 52 -> 53
        if (!wait_style(" side=53", "side_y") || !wait_config("side_y=53", "side_y")) return 1;
        PressKey(VK_DOWN);
        PressKey(VK_RIGHT);  // side_width 26 -> 27
        if (!wait_style(" side_width=27", "side_width") ||
            !wait_config("side_width=27", "side_width"))
            return 1;
        PressKey(VK_DOWN);
        PressKey(VK_RIGHT);  // side_inset 3 -> 4
        if (!wait_style(" side_inset=4", "side_inset") ||
            !wait_config("side_inset=4", "side_inset"))
            return 1;
        // Category rows (tab 1, Shift+Tab): Left/Right cycles the placement
        // preset, Enter opens the full style page (show, position, size, three
        // colours) for that category.
        PressKeyMod(VK_TAB, VISE_KEY_MOD_SHIFT);
        if (OverlayPanelText().find("tab=1 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=15")) {
            std::cerr << "Shift+Tab did not return to the categories page:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // top -> left
        if (!wait_style("pos_radio=left", "pos_radio") ||
            !wait_config("pos_radio=left", "pos_radio"))
            return 1;
        if (OverlayPanelText().find("row kind=4 index=15 on=1 label=广播和播客 value=左侧 \xC2\xB7 "
                                    "100%") == std::string::npos) {
            std::cerr << "category row summary did not update:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);  // open the radio style page
        {
            const std::string detail = OverlayPanelText();
            for (const char* needle :
                 {"tab=1 count=5", "cursor=100",
                  "row kind=0 index=100 on=1 label=显示该分类 value=开",
                  "row kind=1 index=101 on=0 label=显示位置 value=左侧",
                  "row kind=1 index=102 on=0 label=字号大小 value=100%",
                  "label=说话人颜色 value=#D9A6FF swatch=#D9A6FF",
                  "label=正文颜色 value=#FFFFFF swatch=#FFFFFF",
                  "label=描边颜色 value=#000000 swatch=#000000",
                  "row kind=2 index=106 on=0 label=返回分类列表 value=Esc",
                  "Esc 返回"}) {
                if (detail.find(needle) == std::string::npos) {
                    std::cerr << "category style page is missing '" << needle << "':\n"
                              << detail << '\n';
                    return 1;
                }
            }
        }
        // Esc in the style page goes back to the category list, it does not
        // close the whole panel (and does not leave capture behind).
        PressKey(VK_ESCAPE);
        if (!WaitFor([] {
                return OverlayPanelText().find("tab=1 count=5") != std::string::npos &&
                       PanelHasLine(OverlayPanelText(), "cursor=15") &&
                       OverlayPanelText().find("index=100") == std::string::npos &&
                       OverlayPanelText().find("visible=1") != std::string::npos;
            }, 4000) ||
            InputStateText().find("menu_open=1") == std::string::npos ||
            InputStateText().find("capture=1") == std::string::npos) {
            std::cerr << "Esc did not return to the category list:/n" << OverlayPanelText() << '\n'
                      << InputStateText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);  // back into the radio style page
        PressKey(VK_RIGHT);  // show: on -> off
        if (!wait_style("show_radio=0", "show_radio") ||
            !wait_config("show_radio=0", "show_radio"))
            return 1;
        if (!WaitFor([] {
                return OverlayPanelText().find("row kind=0 index=100 on=0") != std::string::npos;
            }, 4000)) {
            std::cerr << "style page did not expose the hidden state:/n" << OverlayPanelText()
                      << '\n';
            return 1;
        }
        PressKey(VK_RIGHT);  // show: off -> on
        if (!wait_style("show_radio=1", "show_radio") ||
            !wait_config("show_radio=1", "show_radio"))
            return 1;
        PressKey(VK_DOWN);  // -> Position (left)
        PressKey(VK_RIGHT);  // left -> right
        if (!wait_style("pos_radio=right", "pos_radio") ||
            !wait_config("pos_radio=right", "pos_radio"))
            return 1;
        PressKey(VK_DOWN);  // -> Font size (100)
        PressKey(VK_RIGHT);  // 100 -> 105
        if (!wait_style("scale_radio=105", "scale_radio") ||
            !wait_config("scale_radio=105", "scale_radio"))
            return 1;
        if (!WaitFor([] {
                return OverlayPanelText().find("row kind=1 index=102 on=0 label=字号大小 "
                                               "value=105%") != std::string::npos;
            }, 4000)) {
            std::cerr << "font size row did not update:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_DOWN);  // -> Speaker color
        PressKey(VK_RIGHT);  // #D9A6FF -> #FFFFFF
        if (!wait_style("speaker_radio=#FFFFFF", "speaker_color_radio") ||
            !wait_config("speaker_color_radio=#FFFFFF", "speaker_color_radio"))
            return 1;
        if (!WaitFor([] {
                return OverlayPanelText().find("swatch=#FFFFFF") != std::string::npos;
            }, 4000)) {
            std::cerr << "colour swatch was not exposed in the style page:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_DOWN);  // -> Text color
        PressKey(VK_RIGHT);  // #FFFFFF -> #000000
        if (!wait_style("text_radio=#000000", "text_color_radio") ||
            !wait_config("text_color_radio=#000000", "text_color_radio"))
            return 1;
        PressKey(VK_DOWN);  // -> Outline color
        PressKey(VK_RIGHT);  // #000000 -> #7FD4FF (next preset after black)
        if (!wait_style("outline_radio=#7FD4FF", "outline_color_radio") ||
            !wait_config("outline_color_radio=#7FD4FF", "outline_color_radio"))
            return 1;
        // Other categories keep their own defaults: no cross-talk.
        if (CaptionStyleText().find("scale_police=100 speaker_police=#D9A6FF") ==
            std::string::npos) {
            std::cerr << "editing radio changed another category:/n" << CaptionStyleText() << '\n';
            return 1;
        }
        // The Back row and Esc both return to the category list.
        PressKey(VK_DOWN);  // outline color (105) -> back row (106)
        if (!PanelHasLine(OverlayPanelText(), "cursor=106")) {
            std::cerr << "cursor did not reach the Back row:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);
        if (!WaitFor([] {
                return OverlayPanelText().find("tab=1 count=5") != std::string::npos &&
                       PanelHasLine(OverlayPanelText(), "cursor=15") &&
                       OverlayPanelText().find("index=100") == std::string::npos;
            }, 4000)) {
            std::cerr << "Back row did not return to the category list:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        if (!FileContains(config, "; fixture configuration") ||
            !FileContains(config, "custom_reference=7")) {
            std::cerr << "config.ini comments or unknown keys were lost on caption save\n";
            return 1;
        }
        // Maintenance lives on the panel page (tab 3): Reload, Restore defaults, Close.
        PressKey(VK_TAB);  // tab 1 -> tab 2
        PressKey(VK_TAB);  // tab 2 -> tab 3 (cursor remembered: item 9)
        if (OverlayPanelText().find("tab=3 count=5") == std::string::npos ||
            !PanelHasLine(OverlayPanelText(), "cursor=9")) {
            std::cerr << "did not return to the panel page:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_DOWN);  // -> Reload map (item 21)
        if (!PanelHasLine(OverlayPanelText(), "cursor=21")) {
            std::cerr << "cursor did not reach Reload map:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);
        Sleep(350);
        if (OverlayPanelText().find("visible=1") == std::string::npos) {
            std::cerr << "Reload map closed the panel unexpectedly\n";
            return 1;
        }
        PressKey(VK_DOWN);  // -> Restore defaults (item 22)
        PressKey(VK_RETURN);
        if (!WaitFor([] {
                const std::string style = CaptionStyleText();
                return style.find("render=overlay top=7 bottom=88 side=52 side_width=26 "
                                  "side_inset=3 menu_language=auto") != std::string::npos &&
                       style.find("show_radio=1 pos_radio=top scale_radio=100 "
                                  "speaker_radio=#D9A6FF text_radio=#FFFFFF "
                                  "outline_radio=#000000") != std::string::npos &&
                       style.find(" hotkey=F8") != std::string::npos;
            }, 4000)) {
            std::cerr << "Restore defaults did not reset the style:/n"
                      << CaptionStyleText() << '\n';
            return 1;
        }
        if (!wait_config("menu_hotkey=F8", "menu_hotkey")) return 1;
        if (CheckUpdateTab(false)) return 1;
        // Return to the Panel tab (tab 3) to exercise the Close row.
        for (int i = 0; i < 5 &&
             OverlayPanelText().find("tab=3 count=5") == std::string::npos; ++i)
            PressKey(VK_TAB);
        for (int i = 0; i < 6 &&
             !PanelHasLine(OverlayPanelText(), "cursor=22"); ++i)
            PressKey(VK_DOWN);
        PressKey(VK_DOWN);  // -> Close (item 23)
        if (!PanelHasLine(OverlayPanelText(), "cursor=23")) {
            std::cerr << "cursor did not reach Close:/n" << OverlayPanelText() << '\n';
            return 1;
        }
        PressKey(VK_RETURN);
        if (!WaitFor([] { return OverlayPanelText().find("visible=0") != std::string::npos; },
                     4000) ||
            InputStateText().find("menu_open=0") == std::string::npos ||
            InputStateText().find("capture=0") == std::string::npos ||
            InputStateText().find("held=0") == std::string::npos) {
            std::cerr << "Close row did not close the panel: " << InputStateText() << '\n';
            return 1;
        }
        // Pause menu entry opens the same panel; Esc closes it and returns to
        // the pause menu entry.
        if (g_pause_select(g_pause_user, g_pause_handle) == 0 ||
            g_page_active.load(std::memory_order_acquire) != 1) {
            std::cerr << "pause menu entry did not open the settings page\n";
            return 1;
        }
        if (!WaitFor([] {
                return OverlayPanelText().find("visible=1") != std::string::npos;
            }, 4000)) {
            std::cerr << "overlay panel is not visible while the pause page is open\n";
            return 1;
        }
        PressKey(VK_ESCAPE);
        if (!WaitFor([] { return g_page_returned.load(std::memory_order_acquire); }, 4000)) {
            std::cerr << "closing the page did not return to the pause menu entry\n";
            return 1;
        }
        if (!WaitFor([] { return OverlayPanelText().find("visible=0") != std::string::npos; },
                     4000)) {
            std::cerr << "overlay panel stayed visible after it was closed:/n"
                      << OverlayPanelText() << '\n';
            return 1;
        }
        if (InputStateText().find("menu_open=0") == std::string::npos ||
            InputStateText().find("capture=0") == std::string::npos ||
            InputStateText().find("hotkey=F8") == std::string::npos ||
            InputStateText().find("held=0") == std::string::npos) {
            std::cerr << "closing the panel did not release keyboard capture: "
                      << InputStateText() << '\n';
            return 1;
        }
        std::cout << "In-game settings panel (tabbed pages, category style page, reliable key "
                     "release, scoped key swallowing, hotkey capture, pause entry, translation "
                     "library switch, config.ini round-trip) passed.\n";
        return 0;
    }

    if (subtitle_add) {
        using AddFn = int (*)(uint64_t, uint32_t, const char*);
        volatile AddFn add = &FakeSubtitleAdd;
        const std::string expected = "\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x8c\xe5\x8e\x9f\xe7\x94\x9f\xe5\xad\x97\xe5\xb9\x95\xe5\xb7\xb2\xe6\x9b\xbf\xe6\x8d\xa2\xe3\x80\x82";
        if (add(0, 2500, kHello) != 77 || !g_subtitle_text || expected != g_subtitle_text) {
            std::cerr << "subtitle_add did not receive translated third argument\n";
            return 1;
        }
        if (add(0, 2500, kMenu) != 77 || g_subtitle_text != kMenu) {
            std::cerr << "subtitle_add did not preserve unmatched text\n";
            return 1;
        }
        std::cout << "subtitle_add third-argument replacement and fallback passed.\n";
        return 0;
    }
    const char* translated = volatile_lookup(1, 0);
    const std::string expected = "\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x8c\xe5\x8e\x9f\xe7\x94\x9f\xe5\xad\x97\xe5\xb9\x95\xe5\xb7\xb2\xe6\x9b\xbf\xe6\x8d\xa2\xe3\x80\x82";
    if (!translated || expected != translated) {
        std::cerr << "translated subtitle was not returned; actual="
                  << (translated ? translated : "<null>")
                  << " original_pointer=" << (translated == kHello) << '\n';
        return 1;
    }
    const char* untouched = volatile_lookup(2, 0);
    if (untouched != kMenu || std::strcmp(untouched, kMenu) != 0) {
        std::cerr << "unmatched text did not preserve the original pointer\n";
        return 1;
    }
    std::cout << "VISE load, native hook, replacement, and original fallback passed.\n";
    // Do not FreeLibrary: the plugin owns a worker until process termination.
    return 0;
}
