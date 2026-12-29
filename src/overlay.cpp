#include "overlay.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef min
#undef max

#include <objidl.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
}  // namespace Gdiplus
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace nsr {
namespace overlay {
namespace {

constexpr UINT kMsgInvalidate = WM_APP + 41;
constexpr UINT kMsgCaption = WM_APP + 42;
constexpr UINT kMsgQuit = WM_APP + 43;
constexpr UINT kMsgInputCapture = WM_APP + 44;
constexpr UINT_PTR kTimerId = 1;
constexpr UINT kTimerMs = 150;

// Modifier bits of KeyRouteFn; identical to VISE_KEY_MOD_* so the router can
// pass them straight into Menu::OnKey.
constexpr uint32_t kKeyModShift = 1u << 0u;
constexpr uint32_t kKeyModCtrl = 1u << 1u;
constexpr uint32_t kKeyModAlt = 1u << 2u;
constexpr uint32_t kKeyModRepeat = 1u << 3u;

const wchar_t kWindowClass[] = L"GtaNativeSubOverlayWnd";
const wchar_t kGameWindowClass[] = L"sgaWindowClass";

// ---- logical layout (multiplied by the DPI scale at paint time) -------------
constexpr float kShadowMargin = 18.0f;
constexpr float kPanelWidth = 610.0f;
constexpr float kPanelPadX = 22.0f;
constexpr float kPanelTop = 18.0f;
constexpr float kRowHeight = 38.0f;
constexpr float kSectionHeight = 26.0f;
constexpr float kTabBarHeight = 40.0f;
constexpr float kFooterHeight = 42.0f;
constexpr float kPanelRadius = 16.0f;

struct Metric {
    float k = 1.0f;
    float px(float value) const { return value * k; }
};

// Gdiplus::FontFamily is not copyable, so pick an installed family name first
// and construct the FontFamily in place at each paint site.
const wchar_t* PickFamilyName() {
    static const wchar_t* const names[] = {L"Microsoft YaHei UI", L"Microsoft YaHei", L"Segoe UI",
                                           L"Microsoft JhengHei UI", L"SimSun"};
    for (const wchar_t* name : names) {
        Gdiplus::FontFamily candidate(name);
        if (candidate.GetLastStatus() == Gdiplus::Ok && candidate.IsAvailable()) return name;
    }
    return L"Arial";
}

// ---- GDI+ helpers ------------------------------------------------------------
Gdiplus::Color C(int a, int r, int g, int b) {
    return Gdiplus::Color(static_cast<Gdiplus::ARGB>((static_cast<unsigned>(a) << 24) |
                                                    (static_cast<unsigned>(r) << 16) |
                                                    (static_cast<unsigned>(g) << 8) |
                                                    static_cast<unsigned>(b)));
}

Gdiplus::Color Rgb(uint32_t rgb, int alpha = 255) {
    return Gdiplus::Color(static_cast<Gdiplus::ARGB>((static_cast<unsigned>(alpha) << 24) |
                                                    (rgb & 0xFFFFFFu)));
}

std::wstring Wide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (length <= 0) return {};
    std::wstring out(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), length);
    return out;
}

void AddRoundRect(Gdiplus::GraphicsPath* path, float x, float y, float w, float h, float r) {
    if (w <= 0.0f || h <= 0.0f) return;
    const float radius = std::min({r, w * 0.5f, h * 0.5f});
    const float d = radius * 2.0f;
    path->StartFigure();
    if (radius <= 0.25f) {
        path->AddLine(x, y, x + w, y);
        path->AddLine(x + w, y, x + w, y + h);
        path->AddLine(x + w, y + h, x, y + h);
        path->AddLine(x, y + h, x, y);
        path->CloseFigure();
        return;
    }
    path->AddArc(x, y, d, d, 180.0f, 90.0f);
    path->AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path->AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path->AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path->CloseFigure();
}

void FillRoundRect(Gdiplus::Graphics& g, float x, float y, float w, float h, float r,
                   const Gdiplus::Color& color) {
    Gdiplus::GraphicsPath path;
    AddRoundRect(&path, x, y, w, h, r);
    Gdiplus::SolidBrush brush(color);
    g.FillPath(&brush, &path);
}

void StrokeRoundRect(Gdiplus::Graphics& g, float x, float y, float w, float h, float r,
                     const Gdiplus::Color& color, float width) {
    Gdiplus::GraphicsPath path;
    AddRoundRect(&path, x, y, w, h, r);
    Gdiplus::Pen pen(color, width);
    g.DrawPath(&pen, &path);
}

// Gdiplus::StringFormat is not copyable either; configure a local instance.
void ApplyFormat(Gdiplus::StringFormat* format, int align, bool center_v, bool wrap, bool ellipsis) {
    format->SetAlignment(align == 1 ? Gdiplus::StringAlignmentCenter
                                    : (align == 2 ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear));
    format->SetLineAlignment(center_v ? Gdiplus::StringAlignmentCenter : Gdiplus::StringAlignmentNear);
    if (wrap) {
        format->SetFormatFlags(Gdiplus::StringFormatFlagsLineLimit);
        format->SetTrimming(ellipsis ? Gdiplus::StringTrimmingEllipsisWord : Gdiplus::StringTrimmingNone);
    } else {
        format->SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap |
                               Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        format->SetTrimming(ellipsis ? Gdiplus::StringTrimmingEllipsisCharacter : Gdiplus::StringTrimmingNone);
    }
}

Gdiplus::SizeF MeasureText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font& font,
                           float max_width, bool wrap) {
    if (text.empty()) return Gdiplus::SizeF(0.0f, 0.0f);
    Gdiplus::StringFormat format;
    ApplyFormat(&format, 0, true, wrap, false);
    Gdiplus::RectF box(0.0f, 0.0f, wrap ? max_width : 100000.0f, 100000.0f);
    Gdiplus::RectF measured;
    g.MeasureString(text.c_str(), static_cast<INT>(text.size()), &font, box, &format, &measured);
    return Gdiplus::SizeF(measured.Width, measured.Height);
}

void DrawText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font& font,
              float x, float y, float w, float h, const Gdiplus::Color& color, int align = 0,
              bool wrap = false, bool ellipsis = true) {
    if (text.empty() || w <= 0.0f) return;
    Gdiplus::StringFormat format;
    ApplyFormat(&format, align, true, wrap, ellipsis);
    Gdiplus::SolidBrush brush(color);
    Gdiplus::RectF rect(x, y, w, h);
    g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, rect, &format, &brush);
}

// ---- shared GDI+ <-> layered window plumbing --------------------------------
struct Canvas {
    int width = 0;
    int height = 0;
    HDC mem_dc = nullptr;
    HBITMAP bitmap = nullptr;
    HBITMAP old_bitmap = nullptr;
    void* bits = nullptr;
    Gdiplus::Bitmap* surface = nullptr;
    Gdiplus::Graphics* graphics = nullptr;

    bool Create(int w, int h) {
        width = std::max(1, w);
        height = std::max(1, h);
        HDC screen = GetDC(nullptr);
        mem_dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        if (!mem_dc) return false;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;  // top-down
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        bitmap = CreateDIBSection(mem_dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bitmap || !bits) return false;
        old_bitmap = static_cast<HBITMAP>(SelectObject(mem_dc, bitmap));
        surface = new Gdiplus::Bitmap(width, height, width * 4, PixelFormat32bppPARGB,
                                      static_cast<BYTE*>(bits));
        if (!surface || surface->GetLastStatus() != Gdiplus::Ok) return false;
        graphics = new Gdiplus::Graphics(surface);
        if (!graphics) return false;
        graphics->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        graphics->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
        graphics->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics->SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
        graphics->Clear(Gdiplus::Color(0, 0, 0, 0));
        return true;
    }

    void Destroy() {
        delete graphics;
        graphics = nullptr;
        delete surface;
        surface = nullptr;
        if (mem_dc) {
            if (old_bitmap) SelectObject(mem_dc, old_bitmap);
            old_bitmap = nullptr;
            DeleteDC(mem_dc);
            mem_dc = nullptr;
        }
        if (bitmap) {
            DeleteObject(bitmap);
            bitmap = nullptr;
        }
        bits = nullptr;
    }
};

bool Present(HWND hwnd, Canvas& canvas, int x, int y, bool show) {
    if (!hwnd || !canvas.mem_dc) return false;
    HDC screen = GetDC(nullptr);
    POINT dst{x, y};
    POINT src{0, 0};
    SIZE size{canvas.width, canvas.height};
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;
    const BOOL ok = UpdateLayeredWindow(hwnd, screen, &dst, &size, canvas.mem_dc, &src, 0, &blend,
                                        ULW_ALPHA);
    ReleaseDC(nullptr, screen);
    if (ok && show) {
        SetWindowPos(hwnd, HWND_TOPMOST, x, y, size.cx, size.cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    return ok != FALSE;
}

// ---- state -------------------------------------------------------------------
struct CaptionItem {
    std::string kind;
    int category = kCaptionCategoryNpc;
    std::string speaker;
    std::string text;
    uint32_t duration_ms = 2500;
    uint64_t queued_ms = 0;
};

// Per-category display options read from the live settings (see config.h).
struct CategoryStyle {
    bool show = true;
    int pos = kCaptionBottom;
    int scale = kDefaultCaptionScale;
    uint32_t speaker = kDefaultSpeakerColor;
    uint32_t text = kDefaultTextColor;
    uint32_t outline = kDefaultOutlineColor;
    bool operator==(const CategoryStyle& o) const {
        return show == o.show && pos == o.pos && scale == o.scale && speaker == o.speaker &&
               text == o.text && outline == o.outline;
    }
    bool operator!=(const CategoryStyle& o) const { return !(*this == o); }
};

// Global placement ranges of the four position presets (percent of the game
// window, see config.h).
struct PlacementRanges {
    int top_y = kDefaultTopY;
    int bottom_y = kDefaultBottomY;
    int side_y = kDefaultSideY;
    int side_width = kDefaultSideWidth;
    int side_inset = kDefaultSideInset;
    bool operator==(const PlacementRanges& o) const {
        return top_y == o.top_y && bottom_y == o.bottom_y && side_y == o.side_y &&
               side_width == o.side_width && side_inset == o.side_inset;
    }
    bool operator!=(const PlacementRanges& o) const { return !(*this == o); }
};

// Audio caption appearance read from the live settings (see config.h).
struct CaptionStyle {
    PlacementRanges ranges;
    std::array<CategoryStyle, kCaptionCategoryCount> categories;
    bool operator==(const CaptionStyle& o) const {
        return ranges == o.ranges && categories == o.categories;
    }
    bool operator!=(const CaptionStyle& o) const { return !(*this == o); }
};

// One display lane per position preset: captions of categories that share a
// position queue in the same lane (never overlapping), while different
// positions display concurrently.
struct CaptionLane {
    std::deque<CaptionItem> queue;  // guarded by UiState::lock
    bool active = false;
    CaptionItem current;
    uint64_t current_started_ms = 0;
    bool shown = false;
    HWND wnd = nullptr;
    Canvas canvas;
};

struct UiState {
    std::mutex lock;
    PanelProvider provider = nullptr;
    void* provider_user = nullptr;
    LogFn log = nullptr;
    std::atomic<const Live*> live{nullptr};

    std::atomic<bool> running{false};
    HANDLE thread = nullptr;
    DWORD thread_id = 0;

    // Caption queues (producer side, guarded by `lock`).
    std::array<CaptionLane, kCaptionPositionCount> lanes;
    uint64_t caption_serial = 0;
    std::string last_caption_text;
    std::deque<std::string> caption_history;

    // UI-thread-only fields (initialised by the thread).
    HWND panel_wnd = nullptr;
    HWND game_wnd = nullptr;
    Canvas panel_canvas;
    bool panel_shown = false;
    bool gdiplus = false;
    ULONG_PTR gdiplus_token = 0;

    bool has_painted_style = false;
    CaptionStyle painted_style;

    // Menu keyboard capture (key router may be set from any thread; the hook
    // itself is installed and called on the UI thread only).
    std::atomic<KeyRouteFn> key_router{nullptr};
    std::atomic<void*> key_router_user{nullptr};
    std::atomic<bool> key_capture_wanted{false};
    std::atomic<bool> key_hook_installed{false};
    HHOOK key_hook = nullptr;        // UI thread only
    bool key_swallowed[256]{};       // UI thread only: key-downs we blocked
    bool key_down[256]{};            // UI thread only: physical key held state
};

UiState& S() {
    static UiState* state = new UiState();  // intentionally leaked: UI thread outlives static teardown
    return *state;
}

CaptionStyle ReadStyle() {
    CaptionStyle style;
    const Live* live = S().live.load(std::memory_order_acquire);
    if (!live) return style;
    style.ranges.top_y = std::clamp(live->top_y.load(std::memory_order_relaxed), kTopYMin, kTopYMax);
    style.ranges.bottom_y =
        std::clamp(live->bottom_y.load(std::memory_order_relaxed), kBottomYMin, kBottomYMax);
    style.ranges.side_y = std::clamp(live->side_y.load(std::memory_order_relaxed), kSideYMin, kSideYMax);
    style.ranges.side_width =
        std::clamp(live->side_width.load(std::memory_order_relaxed), kSideWidthMin, kSideWidthMax);
    style.ranges.side_inset =
        std::clamp(live->side_inset.load(std::memory_order_relaxed), kSideInsetMin, kSideInsetMax);
    for (int i = 0; i < kCaptionCategoryCount; ++i) {
        CategoryStyle& category = style.categories[i];
        category.show = live->category_show[i].load(std::memory_order_relaxed);
        category.pos = std::clamp(live->category_pos[i].load(std::memory_order_relaxed), 0,
                                  kCaptionPositionCount - 1);
        category.scale = std::clamp(live->category_scale[i].load(std::memory_order_relaxed),
                                    kCaptionScaleMin, kCaptionScaleMax);
        category.speaker = live->category_speaker[i].load(std::memory_order_relaxed) & 0xFFFFFFu;
        category.text = live->category_text[i].load(std::memory_order_relaxed) & 0xFFFFFFu;
        category.outline = live->category_outline[i].load(std::memory_order_relaxed) & 0xFFFFFFu;
    }
    return style;
}

int LaneForCategory(int category, const CaptionStyle& style) {
    if (category < 0 || category >= kCaptionCategoryCount) return kCaptionBottom;
    return std::clamp(style.categories[category].pos, 0, kCaptionPositionCount - 1);
}

void LogLine(const char* format, ...) {
    LogFn log = S().log;
    if (!log) return;
    char buffer[512];
    va_list args;
    va_start(args, format);
    _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
    va_end(args);
    log("%s", buffer);
}

// ---- window discovery ----------------------------------------------------------
struct WindowSearch {
    HWND game_class = nullptr;
    HWND fallback = nullptr;
    long long fallback_area = 0;
};

BOOL CALLBACK EnumGameWindows(HWND hwnd, LPARAM param) {
    auto* search = reinterpret_cast<WindowSearch*>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t cls[128]{};
    GetClassNameW(hwnd, cls, 127);
    if (wcscmp(cls, kWindowClass) == 0) return TRUE;  // our own overlay
    if (wcscmp(cls, kGameWindowClass) == 0) {
        search->game_class = hwnd;
        return FALSE;
    }
    const LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_TOOLWINDOW) return TRUE;
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) return TRUE;
    const long long area = static_cast<long long>(rc.right - rc.left) * (rc.bottom - rc.top);
    if (area > search->fallback_area) {
        search->fallback_area = area;
        search->fallback = hwnd;
    }
    return TRUE;
}

HWND FindGameWindow() {
    WindowSearch search;
    EnumWindows(&EnumGameWindows, reinterpret_cast<LPARAM>(&search));
    return search.game_class ? search.game_class : search.fallback;
}

bool IsGameActive(HWND game) {
    if (!game || !IsWindow(game) || !IsWindowVisible(game) || IsIconic(game)) return false;
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    if (fg == game) return true;
    if (IsChild(game, fg)) return true;
    HWND root = GetAncestor(fg, GA_ROOT);
    if (root == game) return true;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

// ---- menu keyboard capture ---------------------------------------------------
// WH_KEYBOARD_LL hook owned by the overlay UI thread. While the settings panel
// is open every key-down addressed to the game is offered to the menu router;
// the router returns true for keys that belong to the menu (navigation keys,
// the panel hotkey, or any key while the hotkey is being rebound) and only
// those are swallowed. Other keys still reach the game. Keys go back to the
// system when another application is in the foreground, when it is a modifier /
// Windows key, or when Ctrl or Alt is held (Alt+F4, Alt+Tab, Ctrl+... shortcuts
// keep working).
bool IsSystemModifierKey(uint32_t vk) {
    switch (vk) {
        case VK_LWIN: case VK_RWIN:
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
        case VK_MENU: case VK_LMENU: case VK_RMENU:
        case VK_CAPITAL: case VK_NUMLOCK: case VK_SCROLL:
            return true;
        default:
            return false;
    }
}

LRESULT CALLBACK LowLevelKeyboardProc(int code, WPARAM wparam, LPARAM lparam) {
    UiState& s = S();
    if (code != HC_ACTION) return CallNextHookEx(nullptr, code, wparam, lparam);
    const bool down = wparam == WM_KEYDOWN || wparam == WM_SYSKEYDOWN;
    const bool up = wparam == WM_KEYUP || wparam == WM_SYSKEYUP;
    if (!down && !up) return CallNextHookEx(nullptr, code, wparam, lparam);
    const auto* info = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lparam);
    const uint32_t vk = info ? (info->vkCode & 0xFFu) : 0u;
    if (!vk) return CallNextHookEx(nullptr, code, wparam, lparam);

    const auto route = [&s](uint32_t routed_vk, int32_t routed_down,
                            uint32_t modifiers) -> bool {
        KeyRouteFn router = s.key_router.load(std::memory_order_acquire);
        void* user = s.key_router_user.load(std::memory_order_acquire);
        return router ? router(user, routed_vk, routed_down, modifiers) : false;
    };
    if (up) {
        s.key_down[vk] = false;
        // A release is swallowed only when its press was swallowed, so the
        // game never sees half a key press. The pair stays together even when
        // the menu already released capture while handling the press (e.g. the
        // panel hotkey or Esc closing the panel).
        if (!s.key_swallowed[vk]) return CallNextHookEx(nullptr, code, wparam, lparam);
        s.key_swallowed[vk] = false;
        route(vk, 0, 0);
        return 1;
    }
    if (!s.key_capture_wanted.load(std::memory_order_acquire)) {
        s.key_down[vk] = true;
        s.key_swallowed[vk] = false;
        return CallNextHookEx(nullptr, code, wparam, lparam);
    }

    // KBDLLHOOKSTRUCT carries no repeat flag: a press of a key that is already
    // held is an auto-repeat. (In this hook lparam is a pointer, never the
    // message repeat bit.)
    const bool repeat = s.key_down[vk];
    s.key_down[vk] = true;
    const bool ctrl_or_alt = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 ||
                             (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    if (IsSystemModifierKey(vk) || ctrl_or_alt) {
        s.key_swallowed[vk] = false;
        return CallNextHookEx(nullptr, code, wparam, lparam);
    }
    if (!s.game_wnd || !IsWindow(s.game_wnd)) s.game_wnd = FindGameWindow();
    if (!IsGameActive(s.game_wnd)) {
        s.key_swallowed[vk] = false;
        return CallNextHookEx(nullptr, code, wparam, lparam);
    }
    uint32_t modifiers = 0;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) modifiers |= kKeyModShift;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) modifiers |= kKeyModCtrl;
    if (GetAsyncKeyState(VK_MENU) & 0x8000) modifiers |= kKeyModAlt;
    if (repeat) modifiers |= kKeyModRepeat;
    const bool swallow = route(vk, 1, modifiers);
    s.key_swallowed[vk] = swallow;
    return swallow ? 1 : CallNextHookEx(nullptr, code, wparam, lparam);
}

void UpdateKeyHook(UiState& s) {
    const bool want = s.key_capture_wanted.load(std::memory_order_acquire);
    if (want && !s.key_hook) {
        s.key_hook = SetWindowsHookExW(WH_KEYBOARD_LL, &LowLevelKeyboardProc,
                                       GetModuleHandleW(nullptr), 0);
        std::memset(s.key_swallowed, 0, sizeof(s.key_swallowed));
        std::memset(s.key_down, 0, sizeof(s.key_down));
        // Keys already held when the panel opens (e.g. a long F8 press) must
        // count as held so their auto-repeat is treated as a repeat, not as a
        // fresh press that would immediately close the panel again.
        for (int vk = 1; vk < 256; ++vk)
            s.key_down[vk] = (GetAsyncKeyState(vk) & 0x8000) != 0;
        if (s.key_hook)
            LogLine("overlay: keyboard capture hook installed");
        else
            LogLine("overlay: keyboard capture hook failed (error=%lu)", GetLastError());
    } else if (!want && s.key_hook) {
        UnhookWindowsHookEx(s.key_hook);
        s.key_hook = nullptr;
        std::memset(s.key_swallowed, 0, sizeof(s.key_swallowed));
        std::memset(s.key_down, 0, sizeof(s.key_down));
        LogLine("overlay: keyboard capture hook removed");
    }
    s.key_hook_installed.store(s.key_hook != nullptr, std::memory_order_release);
}

float DpiScale(HWND window) {
    using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
    static GetDpiForWindowFn fn = []() -> GetDpiForWindowFn {
        HMODULE user = GetModuleHandleW(L"user32.dll");
        return user ? reinterpret_cast<GetDpiForWindowFn>(GetProcAddress(user, "GetDpiForWindow"))
                    : nullptr;
    }();
    UINT dpi = 96;
    if (fn && window) {
        const UINT value = fn(window);
        if (value >= 48 && value <= 480) dpi = value;
    }
    return static_cast<float>(dpi) / 96.0f;
}

// ---- panel painting -------------------------------------------------------------
struct PanelMetrics {
    float width = 0.0f;
    float height = 0.0f;
    float header_bottom = 0.0f;
    float list_top = 0.0f;
    float footer_top = 0.0f;
    float row_height = 0.0f;
    float section_height = 0.0f;
};

PanelMetrics ComputeMetrics(const PanelModel& model, const Metric& m) {
    PanelMetrics pm;
    pm.row_height = m.px(kRowHeight);
    pm.section_height = m.px(kSectionHeight);
    pm.width = m.px(kPanelWidth);
    const bool has_caption = !model.caption_line.empty();
    const bool has_tabs = !model.tabs.empty();
    const float header = m.px(kPanelTop) + m.px(32.0f) + m.px(4.0f) + m.px(19.0f) + m.px(7.0f) +
                         m.px(19.0f) + (has_caption ? m.px(20.0f) : 0.0f) +
                         (has_tabs ? m.px(kTabBarHeight) : 0.0f) + m.px(10.0f);
    pm.header_bottom = header;
    pm.list_top = header - m.px(2.0f);
    float list = 0.0f;
    for (const auto& row : model.rows) list += row.kind == kRowSection ? pm.section_height : pm.row_height;
    pm.footer_top = pm.list_top + list + m.px(4.0f);
    pm.height = pm.footer_top + m.px(kFooterHeight);
    return pm;
}

void PaintPanel(Gdiplus::Graphics& g, const PanelModel& model, const Metric& m, float ox, float oy) {
    const PanelMetrics pm = ComputeMetrics(model, m);
    const float x = ox;
    const float y = oy;
    const float w = pm.width;
    const float h = pm.height;
    const float pad = m.px(kPanelPadX);

    // Soft drop shadow (three expanding translucent outlines).
    for (int i = 0; i < 3; ++i) {
        const float grow = m.px(3.0f + 5.0f * static_cast<float>(i));
        const int alpha = 26 - i * 8;
        FillRoundRect(g, x - grow, y - grow + m.px(2.0f), w + grow * 2.0f, h + grow * 2.0f,
                      m.px(kPanelRadius) + grow, C(alpha, 0, 0, 0));
    }

    // Card background with a subtle vertical gradient.
    {
        Gdiplus::GraphicsPath path;
        AddRoundRect(&path, x, y, w, h, m.px(kPanelRadius));
        Gdiplus::RectF bounds(x, y, w, h);
        Gdiplus::LinearGradientBrush brush(bounds, C(246, 27, 33, 47), C(248, 12, 15, 23),
                                           Gdiplus::LinearGradientModeVertical);
        g.FillPath(&brush, &path);
    }
    StrokeRoundRect(g, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, m.px(kPanelRadius),
                    C(40, 255, 255, 255), 1.0f);

    // Header -------------------------------------------------------------------
    const float content_x = x + pad;
    const float content_w = w - pad * 2.0f;
    const float title_top = y + m.px(kPanelTop);
    const float title_h = m.px(32.0f);

    // Accent bar.
    FillRoundRect(g, content_x, title_top + m.px(6.0f), m.px(4.0f), m.px(20.0f), m.px(2.0f),
                  C(255, 96, 150, 255));
    Gdiplus::FontFamily family(PickFamilyName());
    Gdiplus::Font title_font(&family, m.px(21.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font body_font(&family, m.px(16.0f), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font body_bold(&family, m.px(16.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font small_font(&family, m.px(12.5f), Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font small_bold(&family, m.px(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    DrawText(g, Wide(model.title), title_font, content_x + m.px(14.0f), title_top, content_w - m.px(110.0f),
             title_h, C(255, 244, 247, 255), 0);
    if (!model.badge.empty()) {
        DrawText(g, Wide(model.badge), small_font, content_x + content_w - m.px(90.0f),
                 title_top + m.px(4.0f), m.px(90.0f), title_h - m.px(4.0f), C(255, 112, 126, 150), 2);
    }

    float cursor_y = title_top + title_h + m.px(4.0f);
    if (!model.subtitle.empty()) {
        DrawText(g, Wide(model.subtitle), small_font, content_x + m.px(14.0f), cursor_y, content_w - m.px(14.0f),
                 m.px(19.0f), C(255, 128, 143, 168), 0);
    }
    cursor_y += m.px(19.0f) + m.px(7.0f);
    if (!model.state_line.empty()) {
        Gdiplus::SolidBrush dot(C(255, 72, 204, 148));
        g.FillEllipse(&dot, content_x + m.px(16.0f), cursor_y + m.px(6.5f), m.px(6.0f), m.px(6.0f));
        DrawText(g, Wide(model.state_line), small_font, content_x + m.px(28.0f), cursor_y, content_w - m.px(28.0f),
                 m.px(19.0f), C(255, 160, 175, 198), 0);
    }
    cursor_y += m.px(19.0f);
    if (!model.caption_line.empty()) {
        cursor_y += m.px(2.0f);
        DrawText(g, Wide(model.caption_line), small_font, content_x + m.px(14.0f), cursor_y, content_w - m.px(14.0f),
                 m.px(19.0f), C(255, 132, 184, 255), 0);
        cursor_y += m.px(18.0f);
    }

    // Page tabs: one pill per page, the active one filled with the accent
    // gradient. "Tab" switches pages (Shift+Tab goes back).
    if (!model.tabs.empty()) {
        const float tab_top = cursor_y + m.px(4.0f);
        const float tab_h = m.px(26.0f);
        float tab_x = content_x + m.px(4.0f);
        for (size_t i = 0; i < model.tabs.size(); ++i) {
            const bool active = static_cast<int>(i) == model.active_tab;
            const std::wstring label = Wide(model.tabs[i]);
            const Gdiplus::SizeF text =
                MeasureText(g, label, active ? body_bold : body_font, 100000.0f, false);
            const float pill_w = text.Width + m.px(24.0f);
            if (active) {
                Gdiplus::LinearGradientBrush fill(
                    Gdiplus::RectF(tab_x, tab_top, pill_w, tab_h), C(255, 96, 156, 255),
                    C(255, 52, 112, 232), Gdiplus::LinearGradientModeHorizontal);
                Gdiplus::GraphicsPath path;
                AddRoundRect(&path, tab_x, tab_top, pill_w, tab_h, tab_h * 0.5f);
                g.FillPath(&fill, &path);
                DrawText(g, label, body_bold, tab_x, tab_top, pill_w, tab_h,
                         C(255, 255, 255, 255), 1);
            } else {
                FillRoundRect(g, tab_x, tab_top, pill_w, tab_h, tab_h * 0.5f,
                              C(26, 255, 255, 255));
                StrokeRoundRect(g, tab_x + 0.5f, tab_top + 0.5f, pill_w - 1.0f, tab_h - 1.0f,
                                tab_h * 0.5f, C(44, 255, 255, 255), 1.0f);
                DrawText(g, label, body_font, tab_x, tab_top, pill_w, tab_h,
                         C(255, 150, 166, 190), 1);
            }
            tab_x += pill_w + m.px(8.0f);
        }
        DrawText(g, L"Tab", small_bold, content_x + content_w - m.px(48.0f), tab_top, m.px(48.0f),
                 tab_h, C(255, 112, 126, 150), 2);
        cursor_y += m.px(kTabBarHeight);
    }

    // Divider between header and list.
    {
        Gdiplus::Pen pen(C(26, 255, 255, 255), 1.0f);
        g.DrawLine(&pen, content_x, pm.header_bottom - m.px(4.0f), content_x + content_w,
                   pm.header_bottom - m.px(4.0f));
    }

    // Rows ---------------------------------------------------------------------
    float row_y = y + pm.list_top;
    const float row_x = content_x - m.px(8.0f);
    const float row_w = content_w + m.px(16.0f);
    float toggle_track_w = m.px(46.0f);
    float toggle_track_h = m.px(24.0f);
    float toggle_knob = m.px(18.0f);
    const auto paint_switch = [&](float track_x, float track_y, bool on) {
        if (on) {
            Gdiplus::LinearGradientBrush on_brush(
                Gdiplus::RectF(track_x, track_y, toggle_track_w, toggle_track_h),
                C(255, 96, 156, 255), C(255, 52, 112, 232), Gdiplus::LinearGradientModeHorizontal);
            Gdiplus::GraphicsPath path;
            AddRoundRect(&path, track_x, track_y, toggle_track_w, toggle_track_h, toggle_track_h * 0.5f);
            g.FillPath(&on_brush, &path);
            const float knob_x = track_x + toggle_track_w - toggle_track_h * 0.5f - toggle_knob * 0.5f;
            Gdiplus::SolidBrush knob(C(255, 255, 255, 255));
            g.FillEllipse(&knob, knob_x, track_y + (toggle_track_h - toggle_knob) * 0.5f, toggle_knob,
                          toggle_knob);
        } else {
            FillRoundRect(g, track_x, track_y, toggle_track_w, toggle_track_h, toggle_track_h * 0.5f,
                          C(46, 255, 255, 255));
            StrokeRoundRect(g, track_x + 0.5f, track_y + 0.5f, toggle_track_w - 1.0f,
                            toggle_track_h - 1.0f, toggle_track_h * 0.5f, C(58, 255, 255, 255), 1.0f);
            const float knob_x = track_x + toggle_track_h * 0.5f - toggle_knob * 0.5f;
            Gdiplus::SolidBrush knob(C(255, 172, 184, 202));
            g.FillEllipse(&knob, knob_x, track_y + (toggle_track_h - toggle_knob) * 0.5f, toggle_knob,
                          toggle_knob);
        }
    };

    for (const auto& row : model.rows) {
        if (row.kind == kRowSection) {
            DrawText(g, Wide(row.label), small_bold, content_x + m.px(6.0f), row_y + m.px(4.0f),
                     content_w - m.px(6.0f), pm.section_height - m.px(4.0f), C(255, 118, 134, 160), 0,
                     false, false);
            row_y += pm.section_height;
            continue;
        }
        const bool selected = row.index >= 0 && row.index == model.cursor;
        const float rh = pm.row_height;
        if (selected) {
            FillRoundRect(g, row_x, row_y + m.px(2.0f), row_w, rh - m.px(4.0f), m.px(10.0f),
                          C(58, 72, 132, 240));
            StrokeRoundRect(g, row_x + 0.5f, row_y + m.px(2.0f) + 0.5f, row_w - 1.0f, rh - m.px(4.0f) - 1.0f,
                            m.px(10.0f), C(120, 130, 172, 255), 1.2f);
            FillRoundRect(g, row_x + m.px(5.0f), row_y + (rh - m.px(18.0f)) * 0.5f, m.px(3.0f), m.px(18.0f),
                          m.px(1.5f), C(255, 130, 178, 255));
        }

        const float text_x = content_x + m.px(10.0f);
        const float right_edge = x + w - pad - m.px(4.0f);
        const bool is_action = row.kind == kRowAction;

        if (row.kind == kRowToggle) {
            DrawText(g, Wide(row.label), selected ? body_bold : body_font, text_x, row_y, row_w - m.px(120.0f), rh,
                     selected ? C(255, 246, 250, 255) : C(255, 205, 214, 228), 0);
            const float track_x = right_edge - toggle_track_w - m.px(8.0f);
            const float track_y = row_y + (rh - toggle_track_h) * 0.5f;
            paint_switch(track_x, track_y, row.on);
        } else if (row.kind == kRowCategory) {
            DrawText(g, Wide(row.label), selected ? body_bold : body_font, text_x, row_y,
                     row_w - m.px(284.0f), rh,
                     selected ? C(255, 246, 250, 255)
                              : (row.on ? C(255, 205, 214, 228) : C(150, 150, 164, 182)),
                     0);
            const float track_x = right_edge - toggle_track_w - m.px(8.0f);
            const float track_y = row_y + (rh - toggle_track_h) * 0.5f;
            DrawText(g, Wide(row.value), body_bold, track_x - m.px(196.0f), row_y, m.px(188.0f), rh,
                     row.on ? C(255, 138, 190, 255) : C(150, 150, 164, 182), 2);
            paint_switch(track_x, track_y, row.on);
        } else if (is_action) {
            DrawText(g, Wide(row.label), selected ? body_bold : body_font, text_x, row_y, row_w - m.px(130.0f), rh,
                     selected ? C(255, 246, 250, 255) : C(255, 196, 206, 222), 0);
            const std::wstring chip = Wide(row.value);
            const Gdiplus::SizeF chip_text = MeasureText(g, chip, small_font, 100000.0f, false);
            const float chip_w = std::min(chip_text.Width + m.px(18.0f), m.px(120.0f));
            const float chip_h = m.px(24.0f);
            const float chip_x = right_edge - m.px(10.0f) - chip_w;
            const float chip_y = row_y + (rh - chip_h) * 0.5f;
            FillRoundRect(g, chip_x, chip_y, chip_w, chip_h, m.px(7.0f), C(26, 255, 255, 255));
            StrokeRoundRect(g, chip_x + 0.5f, chip_y + 0.5f, chip_w - 1.0f, chip_h - 1.0f, m.px(7.0f),
                            C(44, 255, 255, 255), 1.0f);
            DrawText(g, chip, small_font, chip_x, chip_y, chip_w, chip_h, C(255, 168, 182, 206), 1);
        } else {
            DrawText(g, Wide(row.label), selected ? body_bold : body_font, text_x, row_y, row_w - m.px(212.0f), rh,
                     selected ? C(255, 246, 250, 255) : C(255, 205, 214, 228), 0);
            DrawText(g, Wide(row.value), body_bold, right_edge - m.px(194.0f), row_y, m.px(188.0f), rh,
                     C(255, 138, 190, 255), 2);
            if (row.has_swatch) {
                const float sw = m.px(13.0f);
                const float sx = right_edge - m.px(194.0f) - m.px(22.0f);
                const float sy = row_y + (rh - sw) * 0.5f;
                const Gdiplus::Color swatch = Rgb(row.swatch);
                FillRoundRect(g, sx, sy, sw, sw, m.px(3.5f), swatch);
                StrokeRoundRect(g, sx + 0.5f, sy + 0.5f, sw - 1.0f, sw - 1.0f, m.px(3.5f),
                                C(140, 255, 255, 255), 1.0f);
            }
        }
        row_y += rh;
    }

    // Footer ---------------------------------------------------------------------
    {
        const float fy = y + pm.footer_top;
        Gdiplus::Pen pen(C(22, 255, 255, 255), 1.0f);
        g.DrawLine(&pen, content_x, fy, content_x + content_w, fy);
        DrawText(g, Wide(model.footer), small_font, content_x, fy, content_w, m.px(kFooterHeight),
                 C(255, 142, 156, 178), 1, false, false);
    }
}

// ---- audio caption block painting (native subtitle style) --------------------------
// Audio captions are drawn like the game's own dialogue subtitles: bold text
// with a dark outline and a soft drop shadow (no background bar), the speaker
// name tinted with the configured speaker colour. Position (x/y percent of the
// game window), font scale and colours come from Live so the settings panel
// applies them immediately.

struct CaptionRun {
    std::wstring text;
    uint32_t color = 0;
    float width = 0.0f;
    float x = 0.0f;
};

struct CaptionLine {
    std::vector<CaptionRun> runs;
    float width = 0.0f;
};

struct CaptionBox {
    int font_px = 32;
    int line_height = 40;
    float outline = 3.0f;
    float pad = 8.0f;
    int width = 0;
    int height = 0;
    int align = 1;  // 0 = left, 1 = centre, 2 = right
    uint32_t outline_color = 0;
    std::vector<CaptionLine> lines;
};

struct CaptionGlyph {
    wchar_t ch = 0;
    uint32_t color = 0;
};

bool IsAsciiWordChar(wchar_t c) {
    return (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
           c == L'\'' || c == L'-';
}

bool IsClosingPunct(wchar_t c) {
    switch (c) {
        case L'。': case L'，': case L'、': case L'；': case L'：': case L'！': case L'？':
        case L'」': case L'』': case L'）': case L'》': case L'】': case L'〉':
        case L'.': case L',': case L';': case L':': case L'!': case L'?': case L')': case L']':
            return true;
        default:
            return false;
    }
}

float MeasureTypo(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font& font,
                  Gdiplus::StringFormat& format) {
    if (text.empty()) return 0.0f;
    Gdiplus::RectF box(0.0f, 0.0f, 200000.0f, 200000.0f);
    Gdiplus::RectF measured;
    g.MeasureString(text.c_str(), static_cast<INT>(text.size()), &font, box, &format, &measured);
    return measured.Width;
}

CaptionBox LayoutCaption(Gdiplus::Graphics& g, const std::wstring& speaker, const std::wstring& text,
                         const CategoryStyle& style, const PlacementRanges& ranges, int screen_w,
                         int screen_h, int position) {
    CaptionBox box;
    box.outline_color = style.outline;
    box.align = position == kCaptionLeft ? 0 : (position == kCaptionRight ? 2 : 1);
    box.font_px = static_cast<int>(std::lround(
        std::clamp(static_cast<double>(screen_h) * 0.037, 14.0, 120.0) * style.scale / 100.0));
    box.font_px = std::clamp(box.font_px, 12, 160);
    box.line_height = static_cast<int>(std::lround(static_cast<float>(box.font_px) * 1.2f));
    box.outline = std::max(1.6f, static_cast<float>(box.font_px) * 0.095f);
    box.pad = std::ceil(box.outline) + 5.0f;

    Gdiplus::FontFamily family(PickFamilyName());
    Gdiplus::Font font(&family, static_cast<Gdiplus::REAL>(box.font_px), Gdiplus::FontStyleBold,
                       Gdiplus::UnitPixel);
    Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap |
                          Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    format.SetAlignment(Gdiplus::StringAlignmentNear);
    format.SetLineAlignment(Gdiplus::StringAlignmentNear);

    std::vector<CaptionGlyph> glyphs;
    if (!speaker.empty()) {
        for (wchar_t ch : speaker) {
            if (iswspace(ch)) ch = L' ';
            glyphs.push_back({ch, style.speaker});
        }
        glyphs.push_back({L':', style.speaker});
        glyphs.push_back({L' ', style.text});
    }
    for (wchar_t ch : text) {
        if (ch == L'\r' || ch == L'\n' || ch == L'\t') ch = L' ';
        glyphs.push_back({ch, style.text});
    }
    while (!glyphs.empty() && glyphs.back().ch == L' ') glyphs.pop_back();
    size_t first = 0;
    while (first < glyphs.size() && glyphs[first].ch == L' ') ++first;

    // Narrow columns hug the left/right screen edge (width from the placement
    // ranges) so side placements never cover the centre of the game view;
    // top/bottom use a wide centred line.
    const bool side = position == kCaptionLeft || position == kCaptionRight;
    const float max_width =
        std::max(150.0f, static_cast<float>(screen_w) *
                             (side ? static_cast<float>(ranges.side_width) / 100.0f : 0.78f));
    const auto width_of = [&](const std::vector<CaptionGlyph>& chars) {
        std::wstring line;
        line.reserve(chars.size());
        for (const auto& glyph : chars) line.push_back(glyph.ch);
        return MeasureTypo(g, line, font, format);
    };

    std::vector<std::vector<CaptionGlyph>> lines;
    std::vector<CaptionGlyph> line;
    for (size_t i = first; i < glyphs.size(); ++i) {
        const CaptionGlyph glyph = glyphs[i];
        if (line.empty() && glyph.ch == L' ') continue;
        line.push_back(glyph);
        if (glyph.ch == L' ' || width_of(line) <= max_width) continue;
        if (line.size() == 1) continue;  // single glyph wider than the box: keep it
        // Let closing punctuation hang at the end of the line instead of
        // starting the next line with an orphan "。" or "，".
        if (IsClosingPunct(glyph.ch)) continue;
        size_t break_at = line.size() - 1;
        if (IsAsciiWordChar(glyph.ch) && IsAsciiWordChar(line[break_at - 1].ch)) {
            size_t back = break_at;
            while (back > 0 && IsAsciiWordChar(line[back - 1].ch)) --back;
            if (back > 0) break_at = back;
        }
        std::vector<CaptionGlyph> carry(line.begin() + static_cast<std::ptrdiff_t>(break_at), line.end());
        line.resize(break_at);
        while (!line.empty() && line.back().ch == L' ') line.pop_back();
        if (!line.empty()) lines.push_back(line);
        line.clear();
        for (const auto& carry_glyph : carry) {
            if (line.empty() && carry_glyph.ch == L' ') continue;
            line.push_back(carry_glyph);
        }
    }
    if (!line.empty()) lines.push_back(line);
    if (lines.empty()) {
        box.width = 1;
        box.height = 1;
        return box;
    }

    float widest = 0.0f;
    for (const auto& glyph_line : lines) {
        CaptionLine out;
        for (const auto& glyph : glyph_line) {
            if (!out.runs.empty() && out.runs.back().color == glyph.color) {
                out.runs.back().text.push_back(glyph.ch);
            } else {
                CaptionRun run;
                run.text.push_back(glyph.ch);
                run.color = glyph.color;
                out.runs.push_back(std::move(run));
            }
        }
        float cursor = 0.0f;
        for (auto& run : out.runs) {
            run.width = MeasureTypo(g, run.text, font, format);
            run.x = cursor;
            cursor += run.width;
        }
        out.width = cursor;
        widest = std::max(widest, out.width);
        box.lines.push_back(std::move(out));
    }
    box.width = std::max(1, static_cast<int>(std::ceil(widest + box.pad * 2.0f)));
    box.height = std::max(
        1, static_cast<int>(std::ceil(static_cast<float>(box.lines.size()) * box.line_height +
                                      box.pad * 2.0f)));
    return box;
}

void PaintCaption(Gdiplus::Graphics& g, const CaptionBox& box, int w, int h) {
    (void)w;
    (void)h;
    if (box.lines.empty()) return;
    Gdiplus::FontFamily family(PickFamilyName());
    Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
    format.SetAlignment(Gdiplus::StringAlignmentNear);
    format.SetLineAlignment(Gdiplus::StringAlignmentNear);

    const float content_w = static_cast<float>(w) - box.pad * 2.0f;
    const float shadow_dy = std::max(1.0f, box.outline * 0.6f);
    Gdiplus::SolidBrush shadow(Gdiplus::Color(170, 0, 0, 0));
    Gdiplus::Pen outline(Rgb(box.outline_color), box.outline + 1.0f);
    outline.SetLineJoin(Gdiplus::LineJoinRound);
    outline.SetStartCap(Gdiplus::LineCapRound);
    outline.SetEndCap(Gdiplus::LineCapRound);

    struct PaintedRun {
        Gdiplus::GraphicsPath path;
        uint32_t color = 0;
    };
    std::deque<PaintedRun> runs;
    for (size_t li = 0; li < box.lines.size(); ++li) {
        const CaptionLine& line = box.lines[li];
        float line_x;
        if (box.align == 0)
            line_x = box.pad;
        else if (box.align == 2)
            line_x = static_cast<float>(w) - box.pad - line.width;
        else
            line_x = box.pad + std::max(0.0f, (content_w - line.width) * 0.5f);
        const float line_y = box.pad + static_cast<float>(li) * static_cast<float>(box.line_height);
        for (const auto& run : line.runs) {
            if (run.text.empty()) continue;
            const float x = line_x + run.x;
            Gdiplus::GraphicsPath shadow_path;
            shadow_path.AddString(run.text.c_str(), static_cast<INT>(run.text.size()), &family,
                                  Gdiplus::FontStyleBold, static_cast<Gdiplus::REAL>(box.font_px),
                                  Gdiplus::PointF(x, line_y + shadow_dy), &format);
            g.FillPath(&shadow, &shadow_path);
            runs.emplace_back();
            PaintedRun& painted = runs.back();
            painted.color = run.color;
            painted.path.AddString(run.text.c_str(), static_cast<INT>(run.text.size()), &family,
                                   Gdiplus::FontStyleBold, static_cast<Gdiplus::REAL>(box.font_px),
                                   Gdiplus::PointF(x, line_y), &format);
        }
    }
    for (const auto& run : runs) g.DrawPath(&outline, &run.path);
    for (const auto& run : runs) {
        Gdiplus::SolidBrush fill(Rgb(run.color));
        g.FillPath(&fill, &run.path);
    }
}

// ---- UI thread ---------------------------------------------------------------------
void HideWindow(HWND hwnd, bool* shown) {
    if (hwnd && *shown) ShowWindow(hwnd, SW_HIDE);
    *shown = false;
}

void RenderPanel() {
    UiState& s = S();
    if (!s.panel_wnd) return;
    HWND game = s.game_wnd;
    if (!game || !IsWindow(game)) {
        game = FindGameWindow();
        s.game_wnd = game;
    }
    PanelModel model;
    PanelProvider provider = nullptr;
    void* user = nullptr;
    {
        std::lock_guard<std::mutex> guard(s.lock);
        provider = s.provider;
        user = s.provider_user;
    }
    if (provider) model = provider(user);
    if (!model.visible || !IsGameActive(game)) {
        HideWindow(s.panel_wnd, &s.panel_shown);
        return;
    }
    RECT client{};
    if (!GetClientRect(game, &client)) return;
    POINT origin{0, 0};
    ClientToScreen(game, &origin);
    const int client_h = client.bottom - client.top;
    // Shrink the whole panel proportionally when the window is too short for
    // all rows (e.g. 720p with the audio caption section expanded).
    float panel_scale = DpiScale(game);
    const PanelMetrics unscaled = ComputeMetrics(model, Metric{1.0f});
    const float available_height = std::max(240.0f, static_cast<float>(client_h) - 16.0f);
    if (unscaled.height > 1.0f && unscaled.height * panel_scale > available_height)
        panel_scale = std::max(0.55f, available_height / unscaled.height);
    const Metric m{panel_scale};
    const PanelMetrics pm = ComputeMetrics(model, m);
    const int margin = static_cast<int>(std::ceil(m.px(kShadowMargin) + m.px(8.0f)));
    const int width = static_cast<int>(std::ceil(pm.width)) + margin * 2;
    const int height = static_cast<int>(std::ceil(pm.height)) + margin * 2;
    if (s.panel_canvas.width != width || s.panel_canvas.height != height) {
        s.panel_canvas.Destroy();
        if (!s.panel_canvas.Create(width, height)) return;
    }
    s.panel_canvas.graphics->Clear(Gdiplus::Color(0, 0, 0, 0));
    PaintPanel(*s.panel_canvas.graphics, model, m, static_cast<float>(margin), static_cast<float>(margin));
    int x = origin.x + static_cast<int>(m.px(52.0f)) - margin;
    int y = origin.y + static_cast<int>((client_h - height) * 0.46f);
    const int min_y = origin.y + static_cast<int>(m.px(16.0f)) - margin;
    const int max_y = origin.y + client_h - height - static_cast<int>(m.px(12.0f)) + margin;
    if (y < min_y) y = min_y;
    if (max_y > min_y && y > max_y) y = max_y;
    if (Present(s.panel_wnd, s.panel_canvas, x, y, true)) s.panel_shown = true;
}

void RenderCaption(int lane_index, const CaptionItem& item, const CaptionStyle& style) {
    UiState& s = S();
    if (lane_index < 0 || lane_index >= kCaptionPositionCount) return;
    CaptionLane& lane = s.lanes[lane_index];
    if (!lane.wnd) return;
    HWND game = s.game_wnd;
    if (!game || !IsWindow(game)) {
        game = FindGameWindow();
        s.game_wnd = game;
    }
    if (!game) return;
    RECT client{};
    if (!GetClientRect(game, &client)) return;
    POINT origin{0, 0};
    ClientToScreen(game, &origin);
    const int client_w = client.right - client.left;
    const int client_h = client.bottom - client.top;
    if (client_w <= 0 || client_h <= 0) return;
    const std::wstring speaker = Wide(item.speaker);
    const std::wstring text = Wide(item.text);
    if (speaker.empty() && text.empty()) return;
    const int position = std::clamp(lane_index, 0, kCaptionPositionCount - 1);
    const int category = std::clamp(item.category, 0, kCaptionCategoryCount - 1);
    const CategoryStyle& category_style = style.categories[category];
    const PlacementRanges& ranges = style.ranges;
    CaptionBox box;
    {
        Canvas scratch;
        if (!scratch.Create(8, 8)) return;
        box = LayoutCaption(*scratch.graphics, speaker, text, category_style, ranges, client_w,
                            client_h, position);
    }
    const int width = std::min(box.width, client_w);
    const int height = std::min(box.height, client_h);
    if (width <= 0 || height <= 0) return;
    if (lane.canvas.width != width || lane.canvas.height != height) {
        lane.canvas.Destroy();
        if (!lane.canvas.Create(width, height)) return;
    }
    lane.canvas.graphics->Clear(Gdiplus::Color(0, 0, 0, 0));
    PaintCaption(*lane.canvas.graphics, box, width, height);

    // Position presets, with ranges adjustable from the settings panel (percent
    // of the game window). Side placements hug a narrow strip at the screen
    // edge (and the text wraps inside that strip) so they never cover the
    // centre of the game view; top/bottom use a centred line like the native
    // subtitles.
    const float fw = static_cast<float>(client_w);
    const float fh = static_cast<float>(client_h);
    float left = 0.0f;
    float top = 0.0f;
    switch (position) {
        case kCaptionBottom:
            left = fw * 0.5f - static_cast<float>(width) * 0.5f;
            top = fh * static_cast<float>(ranges.bottom_y) / 100.0f - static_cast<float>(height);
            break;
        case kCaptionTop:
            left = fw * 0.5f - static_cast<float>(width) * 0.5f;
            top = fh * static_cast<float>(ranges.top_y) / 100.0f;
            break;
        case kCaptionLeft:
            left = fw * static_cast<float>(ranges.side_inset) / 100.0f;
            top = fh * static_cast<float>(ranges.side_y) / 100.0f - static_cast<float>(height) * 0.5f;
            break;
        case kCaptionRight:
            left = fw * (1.0f - static_cast<float>(ranges.side_inset) / 100.0f) -
                   static_cast<float>(width);
            top = fh * static_cast<float>(ranges.side_y) / 100.0f - static_cast<float>(height) * 0.5f;
            break;
        default:
            break;
    }
    const int margin = 4;
    const int min_x = static_cast<int>(origin.x) + margin;
    const int min_y = static_cast<int>(origin.y) + margin;
    const int max_x = std::max(min_x, static_cast<int>(origin.x) + client_w - width - margin);
    const int max_y = std::max(min_y, static_cast<int>(origin.y) + client_h - height - margin);
    int x = std::clamp(static_cast<int>(origin.x) + static_cast<int>(std::lround(left)), min_x, max_x);
    int y = std::clamp(static_cast<int>(origin.y) + static_cast<int>(std::lround(top)), min_y, max_y);
    if (Present(lane.wnd, lane.canvas, x, y, true)) lane.shown = true;
}

// Re-routes active and queued captions when the live category settings change
// (a category moved to another position or was hide/shown). Captions already
// on screen keep their remaining display time.
void RebuildLanesForStyle(UiState& s, const CaptionStyle& style, uint64_t now) {
    std::vector<CaptionItem> carry;
    {
        std::lock_guard<std::mutex> guard(s.lock);
        for (auto& lane : s.lanes) {
            if (lane.active) {
                CaptionItem item = lane.current;
                const uint64_t elapsed = now > lane.current_started_ms ? now - lane.current_started_ms : 0;
                if (item.duration_ms > elapsed) {
                    item.duration_ms -= static_cast<uint32_t>(elapsed);
                    item.queued_ms = now;
                    carry.push_back(item);
                }
            }
            for (const auto& queued : lane.queue) carry.push_back(queued);
            lane.queue.clear();
        }
    }
    for (auto& lane : s.lanes) {
        lane.active = false;
        HideWindow(lane.wnd, &lane.shown);
    }
    for (auto& item : carry) {
        item.category = std::clamp(item.category, 0, kCaptionCategoryCount - 1);
        if (!style.categories[item.category].show) continue;
        const int lane_index = LaneForCategory(item.category, style);
        std::lock_guard<std::mutex> guard(s.lock);
        auto& queue = s.lanes[lane_index].queue;
        queue.push_back(std::move(item));
        while (queue.size() > 8) queue.pop_front();
    }
}

void Tick() {
    UiState& s = S();
    RenderPanel();

    const uint64_t now = GetTickCount64();
    const CaptionStyle style = ReadStyle();
    if (!s.has_painted_style || style != s.painted_style) {
        RebuildLanesForStyle(s, style, now);
        s.painted_style = style;
        s.has_painted_style = true;
    }

    // Captions: every position lane expires its own caption and picks the next
    // entry from its queue, so categories placed at different positions show
    // concurrently while categories sharing a position never overlap.
    for (int lane_index = 0; lane_index < kCaptionPositionCount; ++lane_index) {
        CaptionLane& lane = s.lanes[lane_index];
        const int category = std::clamp(lane.current.category, 0, kCaptionCategoryCount - 1);
        if (lane.active && !style.categories[category].show) lane.active = false;
        if (lane.active && now - lane.current_started_ms >= lane.current.duration_ms) lane.active = false;
        if (!lane.active) {
            // Drop stale queued captions (older than 12 s) so a paused game does
            // not replay a backlog when it resumes, then show the next fresh entry.
            CaptionItem next;
            {
                std::lock_guard<std::mutex> guard(s.lock);
                auto& queue = s.lanes[lane_index].queue;
                while (!queue.empty()) {
                    CaptionItem candidate = queue.front();
                    queue.pop_front();
                    if (candidate.queued_ms && now - candidate.queued_ms > 12000) continue;
                    next = std::move(candidate);
                    break;
                }
            }
            if (!next.text.empty() || !next.speaker.empty()) {
                lane.current = std::move(next);
                lane.active = true;
                lane.current_started_ms = now;
            }
        }
        if (lane.shown && !lane.active) HideWindow(lane.wnd, &lane.shown);
        if (lane.shown && !IsGameActive(s.game_wnd)) HideWindow(lane.wnd, &lane.shown);
        if (lane.active && !lane.shown && IsGameActive(s.game_wnd))
            RenderCaption(lane_index, lane.current, style);
    }
}

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    UiState& s = S();
    switch (message) {
        case kMsgInvalidate:
            RenderPanel();
            return 0;
        case kMsgCaption:
            Tick();
            return 0;
        case WM_TIMER:
            if (static_cast<UINT_PTR>(wparam) == kTimerId) Tick();
            return 0;
        case kMsgQuit:
            DestroyWindow(hwnd);
            return 0;
        case kMsgInputCapture:
            UpdateKeyHook(s);
            return 0;
        case WM_DESTROY:
            if (hwnd == s.panel_wnd) {
                s.panel_wnd = nullptr;
                for (auto& lane : s.lanes) {
                    if (lane.wnd) {
                        HWND caption = lane.wnd;
                        lane.wnd = nullptr;
                        DestroyWindow(caption);
                    }
                }
                PostQuitMessage(0);
            }
            return 0;
        default:
            return DefWindowProcW(hwnd, message, wparam, lparam);
    }
}

HWND CreateOverlayWindow() {
    return CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                           kWindowClass, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr,
                           GetModuleHandleW(nullptr), nullptr);
}

DWORD WINAPI UiThread(LPVOID) {
    UiState& s = S();
    Gdiplus::GdiplusStartupInput input;
    input.GdiplusVersion = 1;
    s.gdiplus = Gdiplus::GdiplusStartup(&s.gdiplus_token, &input, nullptr) == Gdiplus::Ok;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &OverlayWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kWindowClass;
    wc.hCursor = nullptr;
    wc.hbrBackground = nullptr;
    RegisterClassExW(&wc);

    s.panel_wnd = CreateOverlayWindow();
    bool windows_ok = s.panel_wnd != nullptr;
    for (auto& lane : s.lanes) {
        lane.wnd = CreateOverlayWindow();
        windows_ok = windows_ok && lane.wnd != nullptr;
    }
    s.game_wnd = FindGameWindow();
    if (!windows_ok) {
        LogLine("overlay: cannot create layered windows (error=%lu)", GetLastError());
        if (s.panel_wnd) {
            HWND panel = s.panel_wnd;
            s.panel_wnd = nullptr;
            DestroyWindow(panel);
        }
        for (auto& lane : s.lanes) {
            if (lane.wnd) {
                HWND wnd = lane.wnd;
                lane.wnd = nullptr;
                DestroyWindow(wnd);
            }
        }
        s.running.store(false);
        return 0;
    }
    SetTimer(s.panel_wnd, kTimerId, kTimerMs, nullptr);
    UpdateKeyHook(s);
    LogLine("overlay: layered windows ready (game hwnd=%p)", reinterpret_cast<void*>(s.game_wnd));

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    s.key_capture_wanted.store(false, std::memory_order_release);
    if (s.key_hook) {
        UnhookWindowsHookEx(s.key_hook);
        s.key_hook = nullptr;
    }
    std::memset(s.key_swallowed, 0, sizeof(s.key_swallowed));
    std::memset(s.key_down, 0, sizeof(s.key_down));
    s.key_hook_installed.store(false, std::memory_order_release);
    s.panel_canvas.Destroy();
    for (auto& lane : s.lanes) lane.canvas.Destroy();
    if (s.gdiplus) Gdiplus::GdiplusShutdown(s.gdiplus_token);
    s.gdiplus = false;
    return 0;
}

}  // namespace

// ---- public API -------------------------------------------------------------------
void SetLog(LogFn log) { S().log = log; }

void SetPanelProvider(PanelProvider provider, void* user) {
    UiState& s = S();
    std::lock_guard<std::mutex> guard(s.lock);
    s.provider = provider;
    s.provider_user = user;
}

bool Start() {
    UiState& s = S();
    if (s.running.load(std::memory_order_acquire)) return true;
    if (s.thread) {
        WaitForSingleObject(s.thread, 500);
        CloseHandle(s.thread);
        s.thread = nullptr;
    }
    s.running.store(true, std::memory_order_release);
    s.thread = CreateThread(nullptr, 0, &UiThread, nullptr, 0, &s.thread_id);
    if (!s.thread) {
        s.running.store(false, std::memory_order_release);
        LogLine("overlay: cannot create UI thread (error=%lu)", GetLastError());
        return false;
    }
    return true;
}

void Stop() {
    UiState& s = S();
    s.key_capture_wanted.store(false, std::memory_order_release);
    if (s.panel_wnd) PostMessageW(s.panel_wnd, kMsgQuit, 0, 0);
    if (s.thread) {
        WaitForSingleObject(s.thread, 2000);
        CloseHandle(s.thread);
        s.thread = nullptr;
    }
    s.running.store(false, std::memory_order_release);
    s.panel_wnd = nullptr;
    s.panel_shown = false;
    for (auto& lane : s.lanes) {
        lane.wnd = nullptr;
        lane.shown = false;
        lane.active = false;
        lane.canvas.Destroy();
    }
    s.has_painted_style = false;
    std::lock_guard<std::mutex> guard(s.lock);
    for (auto& lane : s.lanes) lane.queue.clear();
}

bool Running() { return S().running.load(std::memory_order_acquire); }

void InvalidatePanel() {
    UiState& s = S();
    if (s.running.load(std::memory_order_acquire) && s.panel_wnd) PostMessageW(s.panel_wnd, kMsgInvalidate, 0, 0);
}

void SetLive(const Live* live) { S().live.store(live, std::memory_order_release); }

void SetKeyRouter(KeyRouteFn router, void* user) {
    UiState& s = S();
    s.key_router_user.store(user, std::memory_order_release);
    s.key_router.store(router, std::memory_order_release);
}

void SetMenuInputCapture(bool active) {
    UiState& s = S();
    s.key_capture_wanted.store(active, std::memory_order_release);
    if (s.running.load(std::memory_order_acquire) && s.panel_wnd)
        PostMessageW(s.panel_wnd, kMsgInputCapture, 0, 0);
}

void DebugInputCaptureState(bool* requested, bool* hooked) {
    UiState& s = S();
    if (requested) *requested = s.key_capture_wanted.load(std::memory_order_acquire);
    if (hooked) *hooked = s.key_hook_installed.load(std::memory_order_acquire);
}

void PushCaption(const char* kind, const std::string& speaker, const std::string& text,
                 uint32_t duration_ms) {
    UiState& s = S();
    if (!s.running.load(std::memory_order_acquire) || (text.empty() && speaker.empty())) return;
    const CaptionStyle style = ReadStyle();
    const int category = CaptionCategoryForKind(kind ? kind : "");
    if (category < 0 || category >= kCaptionCategoryCount) return;
    if (!style.categories[category].show) return;  // hidden category: drop
    const int lane_index = LaneForCategory(category, style);
    {
        std::lock_guard<std::mutex> guard(s.lock);
        CaptionItem item;
        item.kind = kind ? kind : "";
        item.category = category;
        item.speaker = speaker;
        item.text = text;
        item.duration_ms = duration_ms;
        item.queued_ms = GetTickCount64();
        const std::string line = speaker.empty() ? text : speaker + ": " + text;
        s.last_caption_text = line;
        s.caption_history.push_back(line);
        while (s.caption_history.size() > 64) s.caption_history.pop_front();
        auto& queue = s.lanes[lane_index].queue;
        queue.push_back(std::move(item));
        while (queue.size() > 8) queue.pop_front();
        ++s.caption_serial;
    }
    if (s.panel_wnd) PostMessageW(s.panel_wnd, kMsgCaption, 0, 0);
}

void ClearCaptions() {
    UiState& s = S();
    std::lock_guard<std::mutex> guard(s.lock);
    for (auto& lane : s.lanes) lane.queue.clear();
}

std::string DebugPanelText() {
    UiState& s = S();
    PanelProvider provider = nullptr;
    void* user = nullptr;
    {
        std::lock_guard<std::mutex> guard(s.lock);
        provider = s.provider;
        user = s.provider_user;
    }
    if (!provider) return {};
    const PanelModel model = provider(user);
    std::string out;
    out += model.visible ? "visible=1\n" : "visible=0\n";
    if (!model.visible) return out;
    out += "title=" + model.title + "\n";
    if (!model.badge.empty()) out += "badge=" + model.badge + "\n";
    if (!model.subtitle.empty()) out += "subtitle=" + model.subtitle + "\n";
    if (!model.state_line.empty()) out += "state=" + model.state_line + "\n";
    if (!model.caption_line.empty()) out += "caption=" + model.caption_line + "\n";
    if (!model.tabs.empty()) {
        std::string tabs;
        for (const auto& tab : model.tabs) {
            if (!tabs.empty()) tabs.push_back('|');
            tabs += tab;
        }
        out += "tab=" + std::to_string(model.active_tab) + " count=" +
               std::to_string(model.tabs.size()) + " tabs=" + tabs + "\n";
    }
    out += "cursor=" + std::to_string(model.cursor) + "\n";
    for (const auto& row : model.rows) {
        out += "row kind=" + std::to_string(row.kind) + " index=" + std::to_string(row.index) +
               " on=" + (row.on ? "1" : "0") + " label=" + row.label + " value=" + row.value;
        if (row.has_swatch) out += " swatch=" + FormatColorHex(row.swatch);
        out += "\n";
    }
    out += "footer=" + model.footer + "\n";
    return out;
}

std::string DebugLastCaption() {
    UiState& s = S();
    std::lock_guard<std::mutex> guard(s.lock);
    return s.last_caption_text;
}

std::string DebugCaptionLog() {
    UiState& s = S();
    std::lock_guard<std::mutex> guard(s.lock);
    std::string out;
    for (const auto& text : s.caption_history) {
        out += text;
        out.push_back('\n');
    }
    return out;
}

}  // namespace overlay
}  // namespace nsr
